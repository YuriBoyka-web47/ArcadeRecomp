/* LSPC model: line-based renderer for sprites (incl. zoom, sticky chains, auto animation) and the FIX layer,
 * plus VRAM port and raster timer. VRAM layout:
 *   $0000-$6FFF SCB1  tile numbers/attributes (64 words per sprite)
 *   $7000-$74FF FIX map (40 columns x 32 rows, column-wise)
 *   $8000       SCB2  zoom ($8000+n: bits 11-8 horizontal, 7-0 vertical)
 *   $8200       SCB3  Y/sticky/height
 *   $8400       SCB4  X */
#include "ngcd.h"
#include <string.h>
#include <stdlib.h>
static int watch_vram = -1;
/* diagnostics: NGL_LSPCLOG=prefix:F[:N] records frame F (and the next N-1) for the LSPC simulation (tools/lspc_sim): prefix.vram
   (VRAM at the start of the frame), prefix.lo (zoom table), prefix.wr (LSPC register writes with line and
   pixel) and prefix.spr (the sprites drawn per line) */
static FILE *lspclog_wr, *lspclog_spr, *lspclog_pix;
static long lspclog_frame = -1, lspclog_frames = 1;
static char lspclog_prefix[512];
static int lspclog_vpos(void) { return ng->vpos + 264 * (int)((long)ng->frame - lspclog_frame); }
static int vram_log(uint16_t a, int pos);
static void vram_retime(int idx, int pos);

#define MAX_SPRITES      381
#define MAX_PER_LINE     96

/* byte k of a tile row -> bit plane spr_plane[k]; can be overridden via NGL_SPR_PLANES (diagnostics) */
static int spr_plane[4] = { 1, 0, 3, 2 };  /* NGCD: words byte-swapped compared to the cartridge format */

static uint32_t color_lut[0x10000];
static uint8_t  hzoom_mask[16][16];  /* [zoom][source pixel] = visible? */

/* order in which pixels are added when zooming horizontally. */
static const uint8_t hzoom_order[16] = { 8, 4, 12, 2, 14, 6, 10, 0, 9, 3, 15, 7, 13, 1, 11, 5 };

uint32_t video_color(uint16_t c)
{
    return color_lut[c];
}

static void build_color_lut(void)
{
    for (int c = 0; c < 0x10000; c++) {
        int r = ((c >> 8) & 0xF) << 1 | ((c >> 14) & 1);
        int g = ((c >> 4) & 0xF) << 1 | ((c >> 13) & 1);
        int b = ((c >> 0) & 0xF) << 1 | ((c >> 12) & 1);
        int dark = (c >> 15) & 1;
        /* 5 bits + dark bit -> 6-bit intensity -> 8 bits */
        r = (r << 1 | !dark); g = (g << 1 | !dark); b = (b << 1 | !dark);
        r = r * 255 / 63; g = g * 255 / 63; b = b * 255 / 63;
        color_lut[c] = 0xFF000000u | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
    }
}

static void build_hzoom(void)
{
    memset(hzoom_mask, 0, sizeof hzoom_mask);
    for (int z = 0; z < 16; z++)
        for (int k = 0; k <= z; k++)
            hzoom_mask[z][hzoom_order[k]] = 1;
}

/* fallback if 000-lo.lo is missing: uniform line selection. */
static void build_zoomy_fallback(void)
{
    for (int z = 0; z < 256; z++)
        for (int l = 0; l < 256; l++) {
            int src = (l <= z) ? (l * 256) / (z + 1) : 255;
            ng->zoomy[z << 8 | l] = (uint8_t)src; /* high nibble = tile, low = line */
        }
}

void video_init(const char *lo_rom_path)
{
    build_color_lut();
    build_hzoom();
    if (getenv("NGL_WATCH_VRAM")) watch_vram = (int)strtol(getenv("NGL_WATCH_VRAM"), NULL, 16);
    const char *pl = getenv("NGL_SPR_PLANES");
    if (ng->sys == SYS_AES) {          /* C-ROM pairs byte-interleaved: planes 0,2,1,3 (Geolith geo_lspc.c) */
        static const int cart_planes[4] = { 0, 2, 1, 3 };
        memcpy(spr_plane, cart_planes, sizeof spr_plane);
    }
    if (pl && strlen(pl) == 4) for (int k = 0; k < 4; k++) spr_plane[k] = pl[k] - '0';
    extern bool cart_have_lo;
    bool ok = ng->sys == SYS_AES && cart_have_lo;   /* cartridge: table already from the set */
    if (!ok && lo_rom_path) {
        FILE *f = fopen(lo_rom_path, "rb");
        if (f) {
            ok = fread(ng->zoomy, 1, 0x10000, f) == 0x10000;
            fclose(f);
        }
    }
    if (!ok) {
        port_log("note: 000-lo.lo not found, using a generated zoom table\n");
        build_zoomy_fallback();
    }
}

/* ---------- LSPC-Register --------------------------------------------- */
uint16_t video_lspc_read(uint32_t a)
{
    switch (a & 0xE) {
    case 0x0: case 0x2: return ng->vram[ng->vram_addr];
    case 0x4: return ng->vram_mod;
    case 0x6: case 0xE: {
        /* line counter: $F8-$FF vertical sync, $100-$10F top border, $110-$1EF picture, $1F0-$1FF bottom
           border (VBlank starts at $1F0); vpos 0 is $100, the first picture line (vpos 16) $110 */
        unsigned line = ng->vpos < 0x100 ? (unsigned)ng->vpos + 0x100 : (unsigned)ng->vpos - 8;
        return (uint16_t)(line << 7 | (ng->anim_counter & 7));
    }
    }
    return 0xFFFF;
}

void video_lspc_write(uint32_t a, uint16_t v)
{
    /* a long write (move.l) reaches the LSPC as two words; both come with the end of the instruction, but the
       68000 puts the first word on the bus 4 cycles before the second: correct its timing once the second
       arrives (only VRAM data and the timer load depend on the write time) */
    static int last_reg = -1, last_pos, last_wlog = -1, last_line = -1;
    int pos = ngl_line_pos(), reg = (int)(a & 0xE);
    if (reg == last_reg + 2 && pos == last_pos && ng->vpos == last_line) {
        if (last_reg == 0x2 && last_wlog >= 0) vram_retime(last_wlog, pos - 4);
        if (last_reg == 0xA && (ng->lspc_mode & 0x20)) ng->timer_count -= 2;
    }
    last_reg = reg; last_pos = pos; last_wlog = -1; last_line = ng->vpos;
    if (lspclog_wr) fprintf(lspclog_wr, "%d %d %x %04x\n", lspclog_vpos(), pos / 2, (unsigned)reg, v);
    switch (reg) {
    case 0x0: ng->vram_addr = v; break;
    case 0x2:
        if (ng->vram_addr == watch_vram)
            port_log("VRAM[%04x]=%04x PC=%06x frame %llu line %d\n", ng->vram_addr, v, cpu_debug_pc(), (unsigned long long)ng->frame, ng->vpos);
        last_wlog = vram_log(ng->vram_addr, pos);
        ng->vram[ng->vram_addr] = v;
        ng->vram_addr = (uint16_t)((ng->vram_addr & 0x8000) | ((ng->vram_addr + ng->vram_mod) & 0x7FFF));
        break;
    case 0x4: ng->vram_mod = v; break;
    case 0x6: ng->lspc_mode = v; break;
    case 0x8: ng->timer_reload = (ng->timer_reload & 0xFFFF) | (uint32_t)v << 16; break;
    case 0xA:
        ng->timer_reload = (ng->timer_reload & 0xFFFF0000u) | v;
        if (ng->lspc_mode & 0x20) {     /* loaded 2 pixels after the write, see run_line_68k */
            ng->timer_count = pos / 2 + 2 + (int64_t)ng->timer_reload + 1;
            ngl_seg_request_break();
        }
        break;
    case 0xC: /* IRQ acknowledge: bit 1 = raster timer, bit 2 = VBlank */
        if (v & 2) ng->irq_pending &= ~(1 << IRQ_TIMER);
        if (v & 4) ng->irq_pending &= ~(1 << IRQ_VBLANK);
        cpu_update_irq();
        break;
    }
}

void video_end_frame(void)
{
    if (!(ng->lspc_mode & 0x08)) {
        if (ng->anim_timer == 0) {
            ng->anim_counter++;
            ng->anim_timer = (uint8_t)(ng->lspc_mode >> 8);
        } else {
            ng->anim_timer--;
        }
    }
}

/* ---------- pixel decoding -------------------------------------------- */
static inline int spr_pixel(const uint8_t *tile, int x, int y)
{
    int blk = (x < 8 ? 2 : 0) + (y >= 8 ? 1 : 0);
    const uint8_t *p = tile + blk * 32 + (y & 7) * 4;
    int s = x & 7;
    return ((p[0] >> s) & 1) << spr_plane[0] | ((p[1] >> s) & 1) << spr_plane[1] |
           ((p[2] >> s) & 1) << spr_plane[2] | ((p[3] >> s) & 1) << spr_plane[3];
}

static inline int fix_pixel(const uint8_t *tile, int x, int y)
{
    static const uint8_t col_off[4] = { 0x10, 0x18, 0x00, 0x08 };
    uint8_t v = tile[col_off[x >> 1] + y];
    return (x & 1) ? v >> 4 : v & 15;
}

/* ---------- line renderer -----------------------------------------------
 * The LSPC works on a sprite line in three steps (measured in a Verilator simulation of the MiSTer core's
 * LSPC2, transcribed from the chip by Furrtek; tools/lspc_sim):
 *   line D-2: parse - SCB3 (Y, size, sticky bit) of sprites 1, 2, ... in turn, from about pixel 1 of the line
 *             (lines start where the line counter steps), 0.8 pixels per sprite, 1.6 for a sprite that goes
 *             into the list of active sprites (up to 96);
 *   line D-1: render - list entry k reads SCB2/SCB3/SCB4 at pixel 4k and its SCB1 tile at pixel 4k+6, and
 *             draws into the line buffer (palette indexes);
 *   line D:   output - the line buffer through the palette, with the FIX layer.
 * The VRAM is read as it is at those moments: writes of the current line are logged with their pixel, and
 * vram_at() undoes the ones that come later. All three steps run at the end of a line, so a write in line L
 * reaches the parse of line L+2 or L+3 and the render of line L+1 or L+2, depending on its pixel. */
static uint16_t sprbuf[2][512];          /* palette index | $8000, 0 = empty; 512 wide because of overflow */
static uint16_t act_list[4][97];         /* active sprites per line (by vpos & 3), 0-terminated */

#define WLOG_MAX 1024
static struct { uint16_t addr, old; int px; } wlog[WLOG_MAX];
static int nwlog;
static uint32_t wstamp[0x8800], wline = 1;   /* written in the current line if wstamp == wline */

void video_log_irq(int px) { if (lspclog_wr) fprintf(lspclog_wr, "# irq %d %d\n", lspclog_vpos(), px); }

/* palette writes of the current line: the palette is read while the line is shown, pixel x of the picture at
   pixel 14 + x of the line (CHBL in the simulation: picture from pixel counter $10E to $0CD) */
#define PLOG_MAX 1024
static struct { uint16_t idx, old; uint8_t bank; int px; } plog[PLOG_MAX];
static int nplog;
static uint32_t pstamp[2][0x1000];

void video_pal_log(int bank, int idx)
{
    if (nplog >= PLOG_MAX) return;
    plog[nplog].idx = (uint16_t)idx; plog[nplog].bank = (uint8_t)bank; plog[nplog].old = ng->pal[bank][idx];
    plog[nplog].px = ngl_line_pos() / 2;
    nplog++;
    pstamp[bank][idx] = wline;
}

static inline uint16_t pal_at(int bank, int idx, int px)
{
    uint16_t v = ng->pal[bank][idx];
    if (pstamp[bank][idx] != wline) return v;
    for (int i = nplog - 1; i >= 0; i--)
        if (plog[i].idx == idx && plog[i].bank == bank && plog[i].px > px) v = plog[i].old;
    return v;
}

void video_line_begin(void)
{
    {   /* palette writes running over the end of the previous line belong to this line (stamped below) */
        int keep = 0;
        for (int i = 0; i < nplog; i++) if (plog[i].px >= 384) { plog[keep] = plog[i]; plog[keep].px -= 384; keep++; }
        nplog = keep;
    }
    /* writes that land after the end of the previous line (the last instruction ran over it) belong to
       this line */
    int keep = 0; wline++;
    for (int i = 0; i < nwlog; i++)
        if (wlog[i].px >= 384) { wlog[keep] = wlog[i]; wlog[keep].px -= 384; wstamp[wlog[keep].addr] = wline; keep++; }
    nwlog = keep;
    for (int i = 0; i < nplog; i++) pstamp[plog[i].bank][plog[i].idx] = wline;
    if (lspclog_frame < 0 && !lspclog_prefix[0]) {
        const char *e = getenv("NGL_LSPCLOG"); const char *c = e ? strrchr(e, ':') : NULL;
        const char *c2 = c; if (c) { while (c2 > e && c2[-1] != ':') c2--; }
        if (c && c2 > e && c2 - 1 > e && strchr(e, ':') != c) {   /* prefix:F:N */
            snprintf(lspclog_prefix, sizeof lspclog_prefix, "%.*s", (int)(c2 - 1 - e), e);
            lspclog_frame = atol(c2); lspclog_frames = atol(c + 1); if (lspclog_frames < 1) lspclog_frames = 1;
        } else if (c) { snprintf(lspclog_prefix, sizeof lspclog_prefix, "%.*s", (int)(c - e), e); lspclog_frame = atol(c + 1); }
        else lspclog_prefix[0] = 1;
    }
    if (ng->vpos == 0 && lspclog_frame >= 0 && (long)ng->frame == lspclog_frame && !lspclog_wr) {
        char p[600]; FILE *f;
        snprintf(p, sizeof p, "%s.vram", lspclog_prefix);
        if ((f = fopen(p, "wb"))) { fwrite(ng->vram, 2, 0x8800, f); fclose(f); }
        snprintf(p, sizeof p, "%s.lo", lspclog_prefix);
        if ((f = fopen(p, "wb"))) { fwrite(ng->zoomy, 1, 0x10000, f); fclose(f); }
        snprintf(p, sizeof p, "%s.wr", lspclog_prefix); lspclog_wr = fopen(p, "w");
        snprintf(p, sizeof p, "%s.spr", lspclog_prefix); lspclog_spr = fopen(p, "w");
        snprintf(p, sizeof p, "%s.pix", lspclog_prefix); lspclog_pix = fopen(p, "wb");
        {   /* graphics for the simulation: sprite tiles with their plane order, FIX tiles (unbanked part) */
            bool cart = ng->sys == SYS_AES && ng->crom;
            snprintf(p, sizeof p, "%s.gfx", lspclog_prefix);
            if ((f = fopen(p, "wb"))) {
                uint32_t n = cart ? ng->crom_size : (uint32_t)sizeof ng->spr;
                fwrite(spr_plane, sizeof spr_plane, 1, f); fwrite(&n, 4, 1, f);
                fwrite(cart ? ng->crom : ng->spr, 1, n, f); fclose(f);
            }
            snprintf(p, sizeof p, "%s.fix", lspclog_prefix);
            const uint8_t *bf = hle_board_fix();
            if ((f = fopen(p, "wb"))) {
                uint32_t n = bf ? 0x20000 : (ng->sys == SYS_AES && ng->fix_size > 0x20000 ? ng->fix_size : 0x20000);
                fwrite(bf ? bf : ng->fix, 1, n, f); fclose(f);
            }
        }
        if (lspclog_wr) fprintf(lspclog_wr, "regs %04x %04x %04x %04x %08x %02x\n", ng->vram_addr, ng->vram_mod, ng->lspc_mode, ng->anim_counter, ng->timer_reload, ng->anim_timer);
    }
    if (ng->vpos == 0 && lspclog_wr && (long)ng->frame == lspclog_frame + lspclog_frames) {
        fclose(lspclog_wr); lspclog_wr = NULL;
        if (lspclog_spr) fclose(lspclog_spr);
        lspclog_spr = NULL;
        if (lspclog_pix) fclose(lspclog_pix);
        lspclog_pix = NULL;
        lspclog_frame = -2;
    }
}

/* the LSPC carries a CPU write out in its next CPU slot: fast VRAM (SCB2-4) at pixels 1 mod 4, slow VRAM
   (SCB1, FIX) at pixels 0 mod 4 and at least one pixel later (measured in the simulation) */
static int vram_land(uint16_t a, int pos)
{
    int px = pos / 2;
    return a >= 0x8000 ? px + ((1 - px) & 3) : px + 1 + ((-(px + 1)) & 3);
}

static void vram_retime(int idx, int pos) { wlog[idx].px = vram_land(wlog[idx].addr, pos); }

static int vram_log(uint16_t a, int pos)
{
    if (a >= 0x8800 || nwlog >= WLOG_MAX) return -1;
    wlog[nwlog].addr = a; wlog[nwlog].old = ng->vram[a]; wlog[nwlog].px = vram_land(a, pos);
    wstamp[a] = wline;
    return nwlog++;
}

/* VRAM word as it was at pixel px of the current line */
static inline uint16_t vram_at(uint16_t a, int px)
{
    if (wstamp[a] != wline) return ng->vram[a];
    uint16_t v = ng->vram[a];
    for (int i = nwlog - 1; i >= 0; i--)
        if (wlog[i].addr == a && wlog[i].px > px) v = wlog[i].old;
    return v;
}

/* parse for line vpos (runs at the end of line vpos-2) */
static void parse_line(int vpos)
{
    uint16_t *list = act_list[vpos & 3];
    int nact = 0, y = 0, rows = 0, t5 = 5;          /* t5: time in 1/5 pixel */
    for (int n = 1; n < MAX_SPRITES && nact < MAX_PER_LINE; n++) {
        uint16_t scb3 = vram_at((uint16_t)(0x8200 + n), t5 / 5);
        if (!(scb3 & 0x40)) { y = 0x200 - (scb3 >> 7); rows = scb3 & 0x3F; }
        bool on = false;
        if (rows) {
            int sline = (vpos - y) & 0x1FF;
            on = rows > 0x20 || sline < rows * 16;
        }
        if (on) list[nact++] = (uint16_t)n;
        t5 += on ? 8 : 4;
    }
    list[nact] = 0;
}

/* ---------- ArcadeRecomp, the wider view ---------------------------------
 * More of the stage at the left and right of the picture, for a wide screen, without touching the game: the
 * picture of 320 columns, the game's memory, save states and online play stay exactly as they are.
 *
 * A game of The King of Fighters' kind builds each layer of a stage from 32 single sprite columns of 16 pixels,
 * a ring of 512 pixels that it scrolls as a whole. It switches the columns beside the screen off (height 0) and
 * loads a column's tiles only shortly before it comes into the picture, so the far side of the ring still shows
 * the stage from 512 pixels away. For the wider view:
 *   - every such ring is followed frame by frame: where it is (unwrapped), which column of the stage each of the
 *     32 sprites holds, and the tiles of every column the game has loaded so far (kept after the game loads
 *     another column into that sprite);
 *   - a column beside the screen is drawn with the height of the ring's columns, from the sprite if it holds the
 *     right column, else from the kept tiles; a column the game has not loaded yet (or the end of the stage) is
 *     not drawn, and the wider picture is moved sideways instead (wide_shift) so that it shows known stage only;
 *   - everything else (fighters, objects) is drawn where the game put it;
 *   - a layer need not use all 32 places of its ring: one of 24 to 32 columns is followed the same way (a far
 *     layer of 28 columns, say), the places without a sprite simply never hold a column.
 * The game's own display over the stage (the HUD: life bars, timer, names, portraits) is not part of the stage and
 * does not move with it: see "the HUD in the wider view" below.
 * Own lists and line buffers; nothing here writes to the game's memory. */
#define WIDE_PER_LINE 192
#define HUD_PER_LINE 96
#define RING_MAX 8
#define RING_MIN 24                      /* fewer single columns in a row are not taken for a layer of a stage */
#define RING_COLS 256                    /* columns of a stage that are kept: 4096 pixels */
#define RING_NONE (-0x40000000)
#define RING_KEEP 240
#define WIDE_HOLD 40
#define OWN_MAX 48
typedef struct {
    int base;                            /* first of the layer's sprites, 0 = unused */
    int was;                             /* the base its tiles[] are of, also when it is not used now */
    int lost;                            /* frames for which it is not to be found (kept for RING_KEEP) */
    uint16_t y;                          /* the shown columns' height on the screen, as in SCB3 */
    int n;                               /* how many sprites it has: RING_MIN to 32 */
    bool found, periodic;                /* periodic: the game lets the ring wrap in the picture (an endless layer) */
    int scroll;                          /* unwrapped: the stage column c is at screen x = c * 16 - scroll */
    int rows;                            /* height of the columns the game shows, 0 = none shown */
    int reach_l, reach_r;                /* this frame: pixels beside the screen that are known (ring_reach) */
    int own;                             /* and how far it is moved against the other layers: a layer of fewer than 32
                                            sprites is a far one that the game loads whole. It is hardly wider than the
                                            wider picture and would hold that at the stage's middle; it scrolls slower
                                            than the ground anyway, so some pixels more or less are not to be seen */
    int origin;                          /* the stage column kept in tiles[0] */
    int held[32];                        /* the stage column a sprite holds */
    bool doubt[32];                      /* held[] was a guess (a write beside the screen that looked like an animation) */
    uint16_t seen[32][64];               /* the sprite's tiles as last looked at */
    uint16_t tiles[RING_COLS][64];
    uint8_t known[RING_COLS];            /* 0 no, 1 seen, 2 assumed */
    uint8_t shown[RING_COLS];            /* the game had it in its own picture (ring_shown) */
} Ring;
static Ring rings[RING_MAX];
static uint16_t widebuf[2][512];
static uint16_t wide_y[MAX_SPRITES];      /* the height of a column that is shown in the wider picture only */
static uint16_t wide_list[4][WIDE_PER_LINE + 1];
static uint8_t wide_rows[MAX_SPRITES];            /* height for a column the game switched off, 0 = leave it off */
static const uint16_t *wide_src[MAX_SPRITES];     /* its tiles if not the sprite's own */
static int8_t wide_own[MAX_SPRITES];              /* moved by so much more (Ring.own) */
static int wide_shift, wide_m;                    /* this frame: sideways move, columns more at each side */
static bool wide_was_live;
int video_wide_w = SCREEN_W;
bool video_wide_live = false;

/* ---------- ArcadeRecomp, the HUD in the wider view -----------------------
 * The stage may be shown moved sideways (wide_shift) and reaches further than the picture of 320. What the game
 * shows OVER the stage belongs to the screen, not to the stage: it must not move with it, and on a wider screen it
 * belongs at that screen's edges. Two kinds, both found from how they behave, not from a game's addresses:
 *   - the FIX layer (life bars, timer, names, power bars, credits in The King of Fighters): all of it;
 *   - sprites that stay where they are on the screen while the stage scrolls by (portraits): a chain that kept
 *     its place while the stage moved HUD_TRAVEL pixels, and that lies above every layer of the stage. Once found
 *     it is remembered for HUD_KEEP frames with a stage, so the next round has it from its first frame;
 *   - of these at once, before the stage has moved: a flat chain (3 tiles high at most) at the edge beside a life
 *     bar, in the bar's lines, that keeps its place for HUD_STILL frames;
 *   - a chain HUD_BANNER pixels wide or more that lies about the very middle of the screen (what a game writes
 *     across the screen when a round ends), a strip of at most 3 tiles' height at full size: in the middle for
 *     as long as it lies there. A fighter is narrower or taller, a shadow is not at full size;
 *   - the same written in several pieces: see text_frame.
 * Each piece is of the left half, the right half or the middle of the screen. With video_wide_hud the left pieces
 * are drawn hud_e columns further left and the right ones further right (hud_e = the columns more at each side, so
 * they keep their distance to the edge whatever the window's shape); the middle stays in the middle. A bar that
 * runs through the middle (a life bar into the timer) is cut beside its middle piece, and the cut is filled with
 * the bar's own last column. Without video_wide_hud everything stays in the middle, at rest. */
#define HUD_KEYS 96
#define HUD_TRAVEL 24
#define HUD_KEEP 3600
#define HUD_BANNER 144
#define HUD_EDGE 32
#define HUD_STILL 4
typedef struct { uint32_t key, last, since; int cam0; bool used, hud; } HudKey;   /* a chain by place, height and length */
static HudKey hud_keys[HUD_KEYS];
static uint32_t hud_now;                          /* frames with a stage, counted */
static int hud_cam, hud_e;
static uint8_t wide_hud[MAX_SPRITES];             /* 0: of the stage. Of the HUD: 1 left, 2 middle, 3 right, 4 middle moved by
                                                     vs_move; figures of a screen without a stage: 5 left, 6 right by back_d;
                                                     what lies beside the pair of names: 7 left, 8 right by vs_edge;
                                                     9 a text across the screen (text_frame) */
static bool wide_of_ring[MAX_SPRITES];
static int hud_top_ring;                          /* the last sprite of the stage's layers */
static uint16_t hudbuf[2][512];
static uint16_t hud_list[4][HUD_PER_LINE + 1];
static uint16_t fixline[SCREEN_W];                /* the FIX layer's pixels of the line just made, 0 = none */
static uint8_t fix_grp[40];                       /* its columns in this row: 1 left, 2 middle, 3 right, 4 not shown */
static int8_t fix_off[40];                        /* and how many pixels further right than that (the pair of names) */
static int fix_cut_l, fix_cut_r;                  /* a bar cut at these screen x (-1: none): filled from the column beside */
static bool fix_full_l, fix_full_r;               /* the row is filled from edge to edge and ends in a plain tile there:
                                                     that tile goes on to the wider picture's edge (the game blanks the
                                                     screen with such rows between two scenes) */
int video_wide_hud = 1;

/* A screen without a stage (choosing fighters, their order): the screen's background goes on to the sides, and
 * what the game shows stays as it is, in the middle, but for two things (both only with video_wide_hud):
 *   - a FIX row with a piece at each edge (the credits of both players): the two go to the wider screen's edges,
 *     where they are in a fight. Any other text stays whole and in place: on such a screen it can be anything;
 *   - figures (chains 5 tiles high or more) that stand wholly in one half of the screen step BACK_APART tenths of
 *     the columns more at a side away from the middle, with what is drawn over or under them in that half (their
 *     numbers), so two teams facing each other get some of the room the wider screen has. What lies across the
 *     middle (a VS between them, a heading) stays; so does a grid of single columns (portraits to choose from).
 * The background: BACK_MIN sprite columns or more side by side
 * from the screen's left edge on, with all sprites under them; beside the screen each line gets one colour of
 * the background in that line: of its larger colours the one nearest to the line above's (a gradient changes
 * little from line to line, so it goes on to the screen's edges; what is written or drawn on it does not, and
 * nothing is shown twice or mirrored). Only for a plain background (a colour, a gradient, a pattern:
 * few colours in a line's outer columns, measured the frame before) - a drawn picture has no such colour, a
 * screen with one stays as the game made it. */
#define BACK_MIN 20
#define BACK_PER_LINE 96
#define BACK_APART 3
#define BACK_EDGE 64                      /* the colours beside the picture are those of its outer columns */
static int back_top;                              /* the background's last sprite, 0: none */
/* A layer of the stage that ends inside the wider picture (a far layer no wider than the game needs for its own
   screen, at one end of the stage; or a stage just begun, of which little is known yet): the picture is moved
   sideways as far as the other layers allow, and what is still left open is not left black: each line goes on in
   the colour the layer has where it ends. For each side ([0] left, [1] right) the layer that lacks most there:
   its sprites hole_n0..hole_n1 are drawn once more into holebuf; hole_x: the screen x of its last column on that
   side. hole_n0 = 0: none. */
static int hole_n0[2], hole_n1[2], hole_x[2];
static uint16_t holebuf[2][2][512];
static uint16_t hole_list[2][4][33];
static int back_d;                                /* how far the figures step apart */
static bool back_plain;
static int back_busy, back_lines;                 /* this frame: colours in the outer columns, summed over the lines */
static uint16_t backbuf[2][512];
static uint16_t back_list[4][BACK_PER_LINE + 1];

static inline int floor16(int a) { return a >= 0 ? a / 16 : -((15 - a) / 16); }
static inline int ring_x(int x, int from) { return ((x - from) & 0x1FF) + from; }   /* x mod 512 in [from, from + 512) */

/* single sprite columns of full width side by side from sprite n on, all at one height: how many. ring_at: as a
   layer of the stage (0: none). A column that is not shown may stand at another height: the game does not always
   move those along. */
static int cols_at(const uint16_t *v, int n)
{
    uint16_t s3 = v[0x8200 + n], s2 = v[0x8000 + n];
    int x = v[0x8400 + n] >> 7, len = 0; bool shown = s3 & 0x3F;
    if ((s3 & 0x40) || ((s2 >> 8) & 0xF) != 0xF) return 0;
    while (len < 32 && n + len < MAX_SPRITES) {
        uint16_t m3 = v[0x8200 + n + len];
        uint16_t m2 = v[0x8000 + n + len];
        if ((m3 & 0x40) || ((m2 >> 8) & 0xF) != 0xF) break;
        if (m3 & 0x3F) {
            if (!shown) { shown = true; s3 = m3; s2 = m2; }
            else if ((m3 >> 7) != (s3 >> 7) || (m2 & 0xFFF) != (s2 & 0xFFF)) break;
        }
        if ((v[0x8400 + n + len] >> 7) != ((x + 16 * len) & 0x1FF)) break;
        len++;
    }
    if (n + len < MAX_SPRITES && (v[0x8200 + n + len] & 0x40)) len--;   /* the last one heads a chain: not a column */
    return len;
}
static int ring_at(const uint16_t *v, int n)
{
    int len = cols_at(v, n);
    if (len < RING_MIN) return 0;
    /* 33 columns: the ring has 32, and the first of them, not shown and at another height, only looks like one */
    if (len == 32 && !(v[0x8200 + n] & 0x3F) && cols_at(v, n + 1) == 32) {
        int j = 1;
        while (j < 32 && !(v[0x8200 + n + j] & 0x3F)) j++;
        if (j < 32 && (v[0x8200 + n + j] >> 7) != (v[0x8200 + n] >> 7)) return 0;
    }
    return len;
}

static void ring_store(Ring *r, int c, const uint16_t *t, bool seen)
{
    int i = c - r->origin;
    if (i < 0 || i >= RING_COLS) return;
    memcpy(r->tiles[i], t, sizeof r->tiles[0]);
    if (seen || !r->known[i]) r->known[i] = seen ? 1 : 2;
}

static bool ring_has(const Ring *r, int c)
{
    if (r->periodic || ((c & 31) < r->n && r->held[c & 31] == c)) return true;
    int i = c - r->origin;
    return i >= 0 && i < RING_COLS && r->known[i];
}

/* a new scene: the ring as it is, taken as the stage from 96 pixels left of the screen to 96 right of it (what the
   game loads when a stage begins). If its columns are ones known from before (the next round on the same stage),
   everything that was known of that stage is kept: a sprite holds only columns 32 apart, so few places are to be
   tried, and more than half of the columns must be the same (the others may be animated), eight at least that
   differ from their neighbour. */
static void ring_reset(Ring *r, const uint16_t *v)
{
    static uint16_t old[RING_COLS][64];
    static uint8_t old_known[RING_COLS], old_shown[RING_COLS];
    int old_origin = r->origin; bool again = r->was == r->base;
    if (again) { memcpy(old, r->tiles, sizeof old); memcpy(old_known, r->known, sizeof old_known); memcpy(old_shown, r->shown, sizeof old_shown); }
    r->was = r->base;
    r->scroll = (-(v[0x8400 + r->base] >> 7)) & 0x1FF;
    r->periodic = false;
    r->origin = floor16(r->scroll + 160) - RING_COLS / 2;
    memset(r->known, 0, sizeof r->known);
    memset(r->shown, 0, sizeof r->shown);
    for (int j = 0; j < r->n; j++) {
        int sx = ring_x(j * 16 - r->scroll, -96), c = floor16(r->scroll + sx);
        r->held[j] = c;
        r->doubt[j] = sx < 0 || sx > SCREEN_W - 16;     /* only assumed: at an end of the stage it is the other side's */
        memcpy(r->seen[j], &v[(r->base + j) * 64], sizeof r->seen[0]);
        ring_store(r, c, r->seen[j], !r->doubt[j]);
    }
    if (!again) return;
    int best = 0, by = 0;
    for (int d = -RING_COLS; d <= RING_COLS; d += 32) {
        int both = 0, same = 0, sure = 0;          /* (columns at the place assumed for them) */
        for (int j = 0; j < r->n; j++) {
            int c = r->held[j], i = c + d - old_origin;
            if (i < 0 || i >= RING_COLS || !old_known[i]) continue;
            both++;
            if (memcmp(old[i], r->seen[j], sizeof old[0])) continue;
            same++;
            if (memcmp(r->seen[j], r->seen[j ? j - 1 : 1], sizeof old[0])) sure++;
        }
        if (sure >= 8 && same * 2 > both && same > best) { best = same; by = d; }
    }
    if (!best) return;
    /* a column that is not the one assumed, but just the known one 32 further on or back: the sprite holds that */
    for (int j = 0; j < r->n; j++) {
        int c = r->held[j], i = c + by - old_origin;
        if (i >= 0 && i < RING_COLS && old_known[i] && !memcmp(old[i], r->seen[j], sizeof old[0])) { r->doubt[j] = false; continue; }
        for (int o = -32; o <= 32; o += 64)
            if (i + o >= 0 && i + o < RING_COLS && old_known[i + o] && !memcmp(old[i + o], r->seen[j], sizeof old[0])) {
                if (c - r->origin >= 0 && c - r->origin < RING_COLS) r->known[c - r->origin] = 0;
                r->held[j] = c + o; r->doubt[j] = false; ring_store(r, c + o, r->seen[j], true);
                break;
            }
    }
    for (int i = 0; i < RING_COLS; i++) {
        int o = r->origin + i + by - old_origin;
        if (o >= 0 && o < RING_COLS) r->shown[i] = old_shown[o];
        if (r->known[i] == 1 || o < 0 || o >= RING_COLS || !old_known[o] || (r->known[i] && old_known[o] == 2)) continue;
        memcpy(r->tiles[i], old[o], sizeof old[0]);
        r->known[i] = old_known[o];
    }
}

/* one frame later: where the ring is now, what the game wrote into it. Returns how far it moved (to the right
   positive); *anew: taken as a new scene instead. */
static int ring_update(Ring *r, const uint16_t *v, bool *anew)
{
    int now = (-(v[0x8400 + r->base] >> 7)) & 0x1FF;
    int d = ((now - r->scroll + 256) & 0x1FF) - 256;
    r->scroll += d;
    bool wr[32]; int nwr = 0;
    *anew = false;
    for (int j = 0; j < r->n; j++) { wr[j] = memcmp(r->seen[j], &v[(r->base + j) * 64], sizeof r->seen[0]) != 0; nwr += wr[j]; }
    if (nwr >= 12) {
        /* a new scene, if that many columns hold other tiles; else a large animation, or other colours */
        int other = 0;
        for (int j = 0; j < r->n; j++) {
            const uint16_t *t = &v[(r->base + j) * 64]; int diff = 0;
            if (wr[j]) for (int k = 0; k < 64; k += 2) diff += t[k] != r->seen[j][k];
            other += diff * 2 > r->rows;
        }
        if (other >= 12) { ring_reset(r, v); *anew = true; return 0; }
    }

    /* the columns the game shows, untouched: they tell whether the count is still right */
    int off = 0, cnt = 0; bool same = true;
    for (int j = 0; j < r->n; j++) {
        if (wr[j] || !(v[0x8200 + r->base + j] & 0x3F)) continue;
        int sx = ring_x(j * 16 - r->scroll, -96);
        if (sx < 0 || sx > SCREEN_W - 16) continue;
        int c = floor16(r->scroll + sx);
        if (r->doubt[j]) {
            int was = r->held[j] - r->origin;
            if (r->held[j] != c && was >= 0 && was < RING_COLS && r->known[was] == 2 && !memcmp(r->tiles[was], r->seen[j], sizeof r->tiles[0])) {
                r->known[was] = 0;                /* taken for a column it is not; so are its neighbours still in doubt */
                for (int k = 0; k < r->n; k++) {
                    int o = r->held[k] - r->origin;
                    if (k == j || !r->doubt[k] || (r->held[k] < c) != (r->held[j] < c)) continue;
                    if (o >= 0 && o < RING_COLS && r->known[o] == 2) r->known[o] = 0;
                    r->held[k] += c - r->held[j];
                    ring_store(r, r->held[k], r->seen[k], false);
                }
            }
            r->held[j] = c; r->doubt[j] = false; ring_store(r, c, r->seen[j], true); continue;
        }
        int dd = c - r->held[j];
        if (!cnt) off = dd; else if (dd != off) same = false;
        cnt++;
    }
    if (cnt && (off != 0 || !same)) {
        if (same) r->scroll -= off * 16;      /* the camera jumped more than half a ring: counted the wrong way round */
        else r->periodic = true;              /* the game shows the ring wrapped: an endless layer */
    }

    for (int j = 0; j < r->n; j++) {
        if (!wr[j]) continue;
        const uint16_t *t = &v[(r->base + j) * 64];
        int sx = ring_x(j * 16 - r->scroll, -96), c = floor16(r->scroll + sx), h = r->held[j];
        bool guess = false;
        if (h != c && !(v[0x8200 + r->base + j] & 0x3F)) {
            /* a column the game does not show, and the sprite held the stage from the other side: either the game
               loads the near column now, or it only moves on an animation of the far one it still holds */
            int i = h - r->origin, o = c - r->origin, rows = r->rows && r->rows < 32 ? r->rows : 32, far_diff = 99, near_diff = 99;
            if (i >= 0 && i < RING_COLS && r->known[i]) { far_diff = 0; for (int k = 0; k < rows; k++) far_diff += r->tiles[i][2 * k] != t[2 * k]; }
            if (o >= 0 && o < RING_COLS && r->known[o]) { near_diff = 0; for (int k = 0; k < rows; k++) near_diff += r->tiles[o][2 * k] != t[2 * k]; }
            /* (an animation changes a quarter of a column's tiles at most, another column more than half) */
            if (far_diff * 3 <= rows && far_diff < near_diff) { c = h; guess = true; }
        }
        r->held[j] = c; r->doubt[j] = guess;
        ring_store(r, c, t, !guess);
        memcpy(r->seen[j], t, sizeof r->seen[0]);
    }
    return d;
}

/* how many pixels beside the screen the layer is known, left and right */
static void ring_reach(const Ring *r, int *left, int *right)
{
    *left = *right = 0;
    for (int c = floor16(r->scroll - 1); *left < 160 && ring_has(r, c); c--) *left = r->scroll - c * 16;
    for (int c = floor16(r->scroll + SCREEN_W); *right < 160 && ring_has(r, c); c++) *right = c * 16 + 16 - r->scroll - SCREEN_W;
}

/* The same without the outermost column, if the game itself never showed that one. At an end of the stage it loads a
   column more than there is (the map begins again there, or anything follows): nobody sees that in its own picture,
   whose outer 8 pixels it covers. */
static void ring_shown(Ring *r, int *left, int *right)
{
    int a = floor16(r->scroll + 8) - r->origin, b = floor16(r->scroll + SCREEN_W - 9) - r->origin;
    for (int i = a; i <= b; i++) if (i >= 0 && i < RING_COLS) r->shown[i] = 1;
    if (r->periodic) return;
    a = floor16(r->scroll - *left) - r->origin; b = floor16(r->scroll + SCREEN_W + *right - 1) - r->origin;
    if (*left < 160 && a >= 0 && a < RING_COLS && !r->shown[a]) *left -= 16;
    if (*right < 160 && b >= 0 && b < RING_COLS && !r->shown[b]) *right -= 16;
}

/* The HUD's sprites of this frame (see "the HUD in the wider view"). step: how far the stage moved since the last
   frame. A chain is known by its place, height and length, so one that stays put is found again the next frame
   whatever sprite numbers the game gives it; a fighter's chain changes with every step it takes. */
static int fix_bar_row(void);

/* A text across the screen in several pieces (a word or a letter each): the last chains the game draws but for the
 * portraits, in lines - chains of one height and size after each other - that each lie about the middle of the
 * screen, TEXT_ROWS tiles high at most, one of them HUD_BANNER pixels wide at least, all at rest for HUD_STILL
 * frames. The pieces are remembered by their tiles: the next time they are known one by one, from the first frame on,
 * also while they grow or move, and a new line beside a known one is at its place at once. The very first time the text slides to the middle in TEXT_GLIDE frames. */
#define TEXT_ROWS 4
#define TEXT_KEYS 64
#define TEXT_GLIDE 12
static uint32_t text_key[TEXT_KEYS];
static int text_next, text_glide = TEXT_GLIDE;
static uint32_t text_hash(const uint16_t *v, int n, int k, int rows)
{
    uint32_t h = 2166136261u;
    for (int i = 0; i < k; i++) for (int j = 0; j < rows; j++) h = (h ^ v[(n + i) * 64 + 2 * j]) * 16777619u;
    return h ? h : 1;
}
static void text_frame(const uint16_t *v)
{
    typedef struct { short n, k, x0, x1, ty, rows; bool known, still, done; uint32_t key; } Piece;
    static Piece pc[MAX_SPRITES];
    int np = 0; bool any = false;
    for (int n = hud_top_ring + 1; n < MAX_SPRITES; ) {
        uint16_t s3 = v[0x8200 + n];
        int k = 1, w = ((v[0x8000 + n] >> 8) & 0xF) + 1, rows = s3 & 0x3F;
        while (n + k < MAX_SPRITES && (v[0x8200 + n + k] & 0x40)) { w += ((v[0x8000 + n + k] >> 8) & 0xF) + 1; k++; }
        if (!(s3 & 0x40) && rows && !wide_of_ring[n] && wide_hud[n] != 1 && wide_hud[n] != 3) {
            int x = v[0x8400 + n] >> 7;
            Piece *c = &pc[np++];
            c->n = (short)n; c->k = (short)k; c->rows = (short)rows; c->ty = (short)((0x200 - (s3 >> 7)) & 0x1FF);
            c->x0 = (short)(x >= 0x1C0 ? x - 0x200 : x); c->x1 = (short)(c->x0 + w);
            c->done = wide_hud[n] != 0; c->known = c->still = false; c->key = 0;
            if (rows <= TEXT_ROWS && k >= 2 && !c->done) {
                c->key = text_hash(v, n, k, rows);
                for (int i = 0; i < TEXT_KEYS && !c->known; i++) c->known = text_key[i] == c->key;
                uint32_t key = (uint32_t)x | (uint32_t)(s3 >> 7) << 9 | (uint32_t)rows << 18 | (uint32_t)(k > 63 ? 63 : k) << 24;
                for (int i = 0; i < HUD_KEYS && !c->still; i++) c->still = hud_keys[i].used && hud_keys[i].key == key && hud_now - hud_keys[i].since >= HUD_STILL;
            }
            if (c->known) { any = true; for (int i = 0; i < k; i++) wide_hud[n + i] = 9; }
        }
        n += k;
    }
    /* the lines, from the last one back */
    int first = np; bool wide = false, with = false;      /* with: there is a known text already */
    for (int i = 0; i < np; i++) with |= pc[i].known || pc[i].done;
    for (int e = np - 1; e >= 0; ) {
        int b = e, x0 = pc[e].x0, x1 = pc[e].x1; bool still = pc[e].still || pc[e].done, all = pc[e].known || pc[e].done;
        while (b > 0 && pc[b - 1].ty == pc[e].ty && pc[b - 1].rows == pc[e].rows) {
            b--;
            if (pc[b].x0 < x0) x0 = pc[b].x0;
            if (pc[b].x1 > x1) x1 = pc[b].x1;
            still = still && (pc[b].still || pc[b].done); all = all && (pc[b].known || pc[b].done);
        }
        int off = x0 + x1 - SCREEN_W;
        if (all) { e = b - 1; first = b; continue; }          /* (wherever it is: it may only be coming in) */
        if (!(still || with) || pc[e].rows > TEXT_ROWS || pc[e].ty < 32 || pc[e].ty + pc[e].rows * 16 > 184 || off < -32 || off > 32) break;
        wide = wide || x1 - x0 >= HUD_BANNER;
        first = b; e = b - 1;
    }
    bool fresh = false;
    for (int i = first; (wide || with) && i < np; i++) {
        if (pc[i].done || pc[i].known || !pc[i].key) continue;
        text_key[text_next] = pc[i].key; text_next = (text_next + 1) % TEXT_KEYS;
        for (int j = 0; j < pc[i].k; j++) wide_hud[pc[i].n + j] = 9;
        any = fresh = true;
    }
    if (fresh && !with) text_glide = 0;
    if (any && text_glide < TEXT_GLIDE) text_glide++;
}

static void hud_frame(const uint16_t *v, bool live, int step)
{
    memset(wide_hud, 0, sizeof wide_hud);
    hud_e = video_wide_hud ? wide_m : 0;
    if (!live) return;
    hud_now++;
    hud_cam += step;
    int bar = fix_bar_row() * 8;                                  /* the life bar's first line, < 0: none */
    for (int n = 1; n < MAX_SPRITES; ) {
        uint16_t s3 = v[0x8200 + n];
        int k = 1, w = ((v[0x8000 + n] >> 8) & 0xF) + 1, rows = s3 & 0x3F;
        while (n + k < MAX_SPRITES && (v[0x8200 + n + k] & 0x40)) { w += ((v[0x8000 + n + k] >> 8) & 0xF) + 1; k++; }
        if (!(s3 & 0x40) && rows && !wide_of_ring[n] && n > hud_top_ring) {
            int x = v[0x8400 + n] >> 7;
            uint32_t key = (uint32_t)x | (uint32_t)(s3 >> 7) << 9 | (uint32_t)rows << 18 | (uint32_t)(k > 63 ? 63 : k) << 24;
            HudKey *h = NULL, *spare = NULL;
            for (int i = 0; i < HUD_KEYS && !h; i++) {
                if (hud_keys[i].used && hud_keys[i].key == key) h = &hud_keys[i];
                else if (!hud_keys[i].used && !spare) spare = &hud_keys[i];
            }
            if (!h && spare) { h = spare; h->key = key; h->cam0 = hud_cam; h->since = hud_now; h->hud = false; h->used = true; }
            if (h) {
                int gone = hud_cam - h->cam0;
                if (gone >= HUD_TRAVEL || gone <= -HUD_TRAVEL) h->hud = true;
                h->last = hud_now;
                int x0 = x >= 0x1C0 ? x - 0x200 : x;              /* begins left of the picture */
                int off = 2 * x0 + w - SCREEN_W;                  /* twice its middle's distance from the screen's */
                int ty = (0x200 - (s3 >> 7)) & 0x1FF;
                if (!h->hud && bar >= 0 && k >= 2 && rows <= 3 && ty < bar + 8 && ty + rows * 16 > bar && hud_now - h->since >= HUD_STILL
                    && ((x0 >= 0 && x0 <= HUD_EDGE && x0 + w <= SCREEN_W / 2) || (x0 >= SCREEN_W / 2 && x0 + w <= SCREEN_W && x0 + w >= SCREEN_W - HUD_EDGE)))
                    h->hud = true;
                if (h->hud) {
                    /* of an edge only if it lies at that edge (a portrait); a piece further in (a name of the
                       round's opening) stays with the middle, at its distance from the pieces beside it */
                    uint8_t g = x0 + w <= SCREEN_W / 2 && x0 <= HUD_EDGE ? 1 : x0 >= SCREEN_W / 2 && x0 + w >= SCREEN_W - HUD_EDGE ? 3 : 2;
                    for (int i = 0; i < k; i++) wide_hud[n + i] = g;
                } else if (w >= HUD_BANNER && rows <= 3 && (v[0x8000 + n] & 0xFF) == 0xFF && off >= -16 && off <= 16) {
                    for (int i = 0; i < k; i++) wide_hud[n + i] = 2;
                }
            }
        }
        n += k;
    }
    /* a chain that is gone: forgotten at once if it was not of the HUD, else after HUD_KEEP frames */
    for (int i = 0; i < HUD_KEYS; i++)
        if (hud_keys[i].used && hud_keys[i].last != hud_now && (!hud_keys[i].hud || hud_now - hud_keys[i].last > HUD_KEEP))
            hud_keys[i].used = false;
    text_frame(v);
}

static void vs_frame(const uint16_t *v);
static int vs_top, vs_move, vs_edge;

/* a screen without a stage: its figures of each half (see there) */
static void back_figures(const uint16_t *v)
{
    back_d = hud_e * BACK_APART / 10;
    if (back_d <= 0) return;
    int ext[2][2] = { { 512, -512 }, { 512, -512 } };          /* where the figures of the left and right half stand */
    for (int pass = 0; pass < 2; pass++)
        for (int n = back_top + 1; n < MAX_SPRITES; ) {
            uint16_t s3 = v[0x8200 + n];
            int k = 1, w = ((v[0x8000 + n] >> 8) & 0xF) + 1, rows = s3 & 0x3F;
            while (n + k < MAX_SPRITES && (v[0x8200 + n + k] & 0x40)) { w += ((v[0x8000 + n + k] >> 8) & 0xF) + 1; k++; }
            if (!(s3 & 0x40) && rows) {
                int x = v[0x8400 + n] >> 7, x0 = x >= 0x1C0 ? x - 0x200 : x;
                int side = x0 + w <= SCREEN_W / 2 ? 0 : x0 >= SCREEN_W / 2 ? 1 : -1;
                if (side >= 0 && !pass && k >= 2 && rows >= 5 && rows <= 0x20) {
                    if (x0 < ext[side][0]) ext[side][0] = x0;
                    if (x0 + w > ext[side][1]) ext[side][1] = x0 + w;
                }
                if (side >= 0 && pass && x0 < ext[side][1] && x0 + w > ext[side][0])
                    for (int i = 0; i < k; i++) wide_hud[n + i] = (uint8_t)(5 + side);
            }
            n += k;
        }
}

/* once a frame, before its first line is parsed */
static void wide_frame(void)
{
    const uint16_t *v = ng->vram;
    wide_m = video_wide_margin > (VIDEO_WIDE_MAX - SCREEN_W) / 2 ? (VIDEO_WIDE_MAX - SCREEN_W) / 2 : video_wide_margin;
    video_wide_w = SCREEN_W + 2 * wide_m;
    memset(wide_rows, 0, sizeof wide_rows);
    memset(wide_src, 0, sizeof wide_src);
    for (int k = 0; k < RING_MAX; k++) rings[k].found = false;
    memset(wide_of_ring, 0, sizeof wide_of_ring);
    hud_top_ring = 0;

    int moved = 0, step = 0, left = 512, right = 512, left_s = 512, right_s = 512; bool any = false;
    for (int n = 1; n + RING_MIN <= MAX_SPRITES; n++) {
        int len = ring_at(v, n);
        if (!len) continue;
        Ring *r = NULL;
        for (int k = 0; k < RING_MAX; k++) if (rings[k].base == n) r = &rings[k];
        if (!r) {
            /* a layer known to begin a little further on: these columns are its own, with a stray one before it */
            bool later = false;
            for (int k = 0; k < RING_MAX; k++) later |= rings[k].base > n && rings[k].base <= n + 4 && ring_at(v, rings[k].base) == rings[k].n;
            if (later) continue;
        }
        int rows = 0;
        for (int j = 0; j < len; j++) { int h = v[0x8200 + n + j] & 0x3F; if (h > rows) rows = h; wide_of_ring[n + j] = true; }
        if (!rows) {
            /* hidden (between two rounds, in a flash): what the game does to it meanwhile is not looked at - it
               may empty the columns and load them again, still at the old place. It is compared with what is
               known once it is shown again. */
            if (r && r->n <= len) { r->found = true; r->lost = 0; r->rows = 0; }
            n += len - 1; continue;
        }
        if (r && len > r->n) len = r->n;           /* (a stray sprite right behind it) */
        if (r && r->n == len) {
            bool back = !r->rows;
            bool anew = false; int d = 0, a;
            if (back) d = (((-(v[0x8400 + n] >> 7)) - r->scroll + 256) & 0x1FF) - 256;
            int loaded = 0;
            if (back) for (int j = 0; j < len; j++) loaded += memcmp(r->seen[j], &v[(n + j) * 64], sizeof r->seen[0]) != 0;
            if (d > 32 || d < -32) { ring_reset(r, v); anew = true; }      /* set anew while hidden: recognized by its columns */
            else if (loaded >= 3) { ring_reset(r, v); d = 0; }             /* the same with the camera where it was */
            else d = ring_update(r, v, &anew);
            a = d < 0 ? -d : d;
            if (anew) moved = 256;
            else if (back) ;                                  /* shown again after a flash: no movement of the camera */
            else { if (a > moved) moved = a; if (a > (step < 0 ? -step : step)) step = d; }
        } else {
            for (int k = 0; k < RING_MAX && !r; k++) if (!rings[k].base && rings[k].was == n) r = &rings[k];
            for (int k = 0; k < RING_MAX && !r; k++) if (!rings[k].base && !rings[k].was) r = &rings[k];
            for (int k = 0; k < RING_MAX && !r; k++) if (!rings[k].base || rings[k].lost) r = &rings[k];
            if (!r) { n += len - 1; continue; }
            r->base = n; r->n = len; ring_reset(r, v); moved = 256;
        }
        r->found = true; r->lost = 0; r->rows = 0;
        for (int j = 0; j < len; j++) { int h = v[0x8200 + n + j] & 0x3F; if (h > r->rows) { r->rows = h; r->y = v[0x8200 + n + j] >> 7; } }
        if (r->rows) {
            int l, rr; ring_reach(r, &l, &rr);
            r->reach_l = l; r->reach_r = rr;
            if (r->n == 32 || r->periodic) {                  /* (a smaller one moves by itself, see r->own) */
                if (l < left) left = l;
                if (rr < right) right = rr;
                ring_shown(r, &l, &rr);
                if (l < left_s) left_s = l;
                if (rr < right_s) right_s = rr;
            }
            any = true;
            /* a layer far on in the sprites' order lies before the fighters (they are drawn between): not counted */
            if (!hud_top_ring || n - hud_top_ring < 128) hud_top_ring = n + len - 1;
        }
        n += len - 1;
    }
    /* gone: kept for a while (a flash hides the stage, or shows it otherwise, and it comes back as it was), then
       a new scene will begin anew */
    for (int k = 0; k < RING_MAX; k++)
        if (rings[k].base && !rings[k].found) { rings[k].rows = 0; if (++rings[k].lost > RING_KEEP) rings[k].base = 0; }

    /* the stage hidden for a moment: the picture stays wide, with what is over the stage where it was */
    static int hold, last_top;
    bool plain_screen = false;
    if (any) { hold = WIDE_HOLD; last_top = hud_top_ring; }
    else {
        for (int n = 1; n + BACK_MIN <= MAX_SPRITES && !plain_screen; n++)
            plain_screen = (v[0x8200 + n] & 0x3F) && (v[0x8400 + n] >> 7) == 0 && cols_at(v, n) >= BACK_MIN;
        if (plain_screen) hold = 0;
        if (hold > 0) { hold--; hud_top_ring = last_top; }
    }
    bool held = !any && hold > 0;
    hud_frame(v, any || held, step);
    if (any || held) vs_frame(v); else vs_top = -1;

    back_top = 0;
    if (!any) {
        for (int n = 1; n + BACK_MIN <= MAX_SPRITES && !back_top; n++) {
            if (!(v[0x8200 + n] & 0x3F) || (v[0x8400 + n] >> 7) != 0) continue;
            int len = cols_at(v, n);
            if (len >= BACK_MIN) back_top = n + len - 1;
        }
        back_plain = back_top && back_lines >= SCREEN_H / 2 && back_busy <= (back_plain ? 6 : 4) * back_lines;
        if (back_top) back_figures(v);
    } else back_plain = false;
    back_busy = back_lines = 0;

    video_wide_live = any || held || (back_top && back_plain);
    if (any) {
        /* the wider picture shows screen x from -m + shift to 320 + m + shift: only known stage, as near the
           middle as that allows; it moves back to the middle only while the game scrolls, and with 16 pixels of
           play so that the loading of single columns does not make it go to and fro. The
           outermost columns are only used if there is no other way: the picture glides off them (ring_shown) */
        int low = wide_m - left, high = right - wide_m, s = wide_was_live && moved < 256 ? wide_shift : 0;
        if (low > high) s = s < high ? high : s > low ? low : s;        /* too little is known: as it was, if it can be */
        else {
            if (s < low) s = low;
            if (s > high) s = high;
            int ls = wide_m - left_s, hs = right_s - wide_m, go = moved ? moved : 1;
            if (ls < low) ls = low;
            if (hs > high) hs = high;
            if (ls <= hs) {
                low = ls; high = hs;
                if (s < low) s += go < low - s ? go : low - s;
                else if (s > high) s -= go < s - high ? go : s - high;
            }
            if (s > 0) { int fl = low + 16 > 0 ? low + 16 : 0; if (s > fl) s -= moved < s - fl ? moved : s - fl; }
            else if (s < 0) { int ce = high - 16 < 0 ? high - 16 : 0; if (s < ce) s += moved < ce - s ? moved : ce - s; }
        }
        if (s > wide_m + 8) s = wide_m + 8;
        if (s < -wide_m - 8) s = -wide_m - 8;
        wide_shift = s;
        memset(wide_own, 0, sizeof wide_own);
        for (int k = 0; k < RING_MAX; k++) {
            Ring *r = &rings[k];
            r->own = 0;
            if (!r->base || !r->found || !r->rows || r->n == 32 || r->periodic) continue;
            int lo = wide_m + s - r->reach_r, hi = r->reach_l - wide_m + s;       /* from lo to hi it fills the picture */
            int o = lo > hi ? (lo + hi) / 2 : lo > 0 ? lo : hi < 0 ? hi : 0;
            r->own = o > OWN_MAX ? OWN_MAX : o < -OWN_MAX ? -OWN_MAX : o;
            r->reach_l -= r->own; r->reach_r += r->own;
            for (int j = 0; j < r->n; j++) wide_own[r->base + j] = (int8_t)r->own;
        }
        for (int e = 0; e < 2; e++) {
            hole_n0[e] = 0;
            for (int k = 0, worst = 0; k < RING_MAX; k++) {
                const Ring *r = &rings[k];
                if (!r->base || !r->found || !r->rows) continue;
                int lack = e ? wide_m + s - r->reach_r : wide_m - s - r->reach_l;
                if (lack <= worst) continue;
                worst = lack; hole_n0[e] = r->base; hole_n1[e] = r->base + r->n - 1;
                hole_x[e] = e ? SCREEN_W + r->reach_r - 1 : -r->reach_l;
            }
        }
        for (int k = 0; k < RING_MAX; k++) {
            const Ring *r = &rings[k];
            if (!r->base || !r->found || !r->rows) continue;
            int from = -wide_m + s - 16 - r->own;
            for (int j = 0; j < r->n; j++) {
                int n = r->base + j;
                if (v[0x8200 + n] & 0x3F) continue;                    /* the game shows it */
                wide_y[n] = r->y;
                int x = ring_x(j * 16 - r->scroll, from);
                if (x + r->own >= SCREEN_W + wide_m + s) continue;              /* not in the wider picture */
                int c = floor16(r->scroll + x), i = c - r->origin;
                if (r->periodic || r->held[j] == c) wide_rows[n] = (uint8_t)r->rows;
                else if (i >= 0 && i < RING_COLS && r->known[i]) { wide_rows[n] = (uint8_t)r->rows; wide_src[n] = r->tiles[i]; }
            }
        }
    } else { if (!held) wide_shift = 0; memset(wide_own, 0, sizeof wide_own); hole_n0[0] = hole_n0[1] = 0; }
    wide_was_live = any || held;
    {   /* test: NGL_WIDE_LOG=file - a line per frame: frame, stage found, sideways move, known stage left and right, shown wider */
        static FILE *log; static bool asked;
        if (!asked) { const char *e = getenv("NGL_WIDE_LOG"); asked = true; if (e && *e) log = fopen(e, "w"); }
        if (log) fprintf(log, "%llu %d %d %d %d %d\n", (unsigned long long)ng->frame, any, wide_shift, any ? left : 0, any ? right : 0, (int)video_wide_live);
    }
}

/* the stage's sprites and the HUD's go into lists of their own */
static void wide_parse_line(int vpos)
{
    uint16_t *list = wide_list[vpos & 3], *hud = hud_list[vpos & 3], *back = back_list[vpos & 3];
    int nact = 0, nhud = 0, nback = 0, nhole[2] = { 0, 0 }, y = 0, rows = 0;
    for (int n = 1; n < MAX_SPRITES; n++) {
        uint16_t scb3 = ng->vram[0x8200 + n];
        if (!(scb3 & 0x40)) { y = 0x200 - (scb3 >> 7); rows = scb3 & 0x3F; if (!rows && wide_rows[n]) { rows = wide_rows[n]; y = 0x200 - wide_y[n]; } }
        if (!rows || !(rows > 0x20 || ((vpos - y) & 0x1FF) < rows * 16)) continue;
        for (int e = 0; e < 2; e++) if (hole_n0[e] && n >= hole_n0[e] && n <= hole_n1[e] && nhole[e] < 32) hole_list[e][vpos & 3][nhole[e]++] = (uint16_t)n;
        if (wide_hud[n]) { if (nhud < HUD_PER_LINE) hud[nhud++] = (uint16_t)n; }
        else if (n <= back_top) { if (nback < BACK_PER_LINE) back[nback++] = (uint16_t)n; }
        else if (nact < WIDE_PER_LINE) list[nact++] = (uint16_t)n;
    }
    list[nact] = 0; hud[nhud] = 0; back[nback] = 0;
    for (int e = 0; e < 2; e++) hole_list[e][vpos & 3][nhole[e]] = 0;
}

/* wide: 0 the picture of 320; 1 the wider view's stage; 2 the wider view's HUD sprites, each at its own place */
static void render_list(int vpos, uint16_t *line, const uint16_t *list, int max_list, int wide);

/* render the list of line vpos into the line buffer (runs at the end of line vpos-1) */
static void render_sprites(int vpos)
{
    render_list(vpos, sprbuf[vpos & 1], act_list[vpos & 3], MAX_PER_LINE, 0);
    if (video_wide_margin > 0) {
        render_list(vpos, widebuf[vpos & 1], wide_list[vpos & 3], WIDE_PER_LINE, 1);
        render_list(vpos, hudbuf[vpos & 1], hud_list[vpos & 3], HUD_PER_LINE, 2);
        render_list(vpos, backbuf[vpos & 1], back_list[vpos & 3], BACK_PER_LINE, 1);
        for (int e = 0; e < 2; e++) if (hole_n0[e]) render_list(vpos, holebuf[e][vpos & 1], hole_list[e][vpos & 3], 32, 1);
    }
}

static void render_list(int vpos, uint16_t *line, const uint16_t *list, int max_list, int wide)
{
    memset(line, 0, sizeof sprbuf[0]);

    if (!ng->spr_disable) {
        const uint16_t *vram = ng->vram;
        int y = 0, rows = 0, zoom_y = 0xFF, x = 0, zoom_x = 0xF;
        uint8_t anim = ng->anim_counter;
        uint32_t crom_tiles = ng->crom_size / 128, crom_mask = 1;
        while (crom_mask < crom_tiles) crom_mask <<= 1;
        crom_mask--;
        bool anim_off = ng->lspc_mode & 0x08;
        (void)vram;

        for (int k = 0; k < max_list && list[k]; k++) {
            int n = list[k], ta = 4 * k, tt = 4 * k + 6;
            uint16_t scb2 = vram_at((uint16_t)(0x8000 + n), ta), scb3 = vram_at((uint16_t)(0x8200 + n), ta),
                     scb4 = vram_at((uint16_t)(0x8400 + n), ta);
            if (scb3 & 0x40) {
                x = (x + zoom_x + 1) & 0x1FF;
                zoom_x = (scb2 >> 8) & 0xF;
            } else {
                y = 0x200 - (scb3 >> 7);
                rows = scb3 & 0x3F;
                if (wide == 1 && !rows && wide_rows[n]) { rows = wide_rows[n]; y = 0x200 - wide_y[n]; }
                zoom_y = scb2 & 0xFF;
                x = scb4 >> 7;
                if (wide == 1) x = (x + wide_own[n]) & 0x1FF;
                if (wide == 2) {
                    static const int8_t dir[9] = { 0, -1, 0, 1, 0, -1, 1, -1, 1 };
                    uint8_t g = wide_hud[n];
                    x = (x + (g == 9 ? -wide_shift * (TEXT_GLIDE - text_glide) / TEXT_GLIDE : g == 4 ? vs_move : dir[g] * (g >= 7 ? vs_edge : g >= 5 ? back_d : hud_e))) & 0x1FF;
                }
                zoom_x = (scb2 >> 8) & 0xF;
            }
            /* the parse decided that the sprite is on this line: the render does not check the size again
               (a size changed in between does not drop it, measured in the simulation) */
            int sline = (vpos - y) & 0x1FF;
            int zline = sline & 0xFF;
            bool invert = sline & 0x100;
            if (rows > 0x20) {
                /* endless height: the pattern repeats mirrored */
                if (invert) zline ^= 0xFF;
                int period = (zoom_y + 1) << 1;
                zline %= period;
                if (zline > zoom_y) { zline = period - 1 - zline; invert = !invert; }
            } else {
                if (invert) zline ^= 0xFF;
            }
            uint8_t zy = ng->zoomy[zoom_y << 8 | zline];
            int tile_row = zy >> 4, pix_row = zy & 0xF;
            if (invert) { tile_row ^= 0x1F; pix_row ^= 0xF; }
            tile_row &= 0x1F;

            uint16_t lo = vram_at((uint16_t)(n * 64 + tile_row * 2), tt);
            uint16_t attr = vram_at((uint16_t)(n * 64 + tile_row * 2 + 1), tt);
            if (wide && wide_src[n]) { lo = wide_src[n][tile_row * 2]; attr = wide_src[n][tile_row * 2 + 1]; }
            uint32_t tile = lo | (uint32_t)(attr & 0xF0) << 12;
            if (!anim_off) {
                if (attr & 0x08) tile = (tile & ~7u) | (anim & 7);
                else if (attr & 0x04) tile = (tile & ~3u) | (anim & 3);
            }
            if (!wide && lspclog_spr && (long)ng->frame == lspclog_frame + lspclog_frames - 1) fprintf(lspclog_spr, "%d %d %d %05x %d %d\n", vpos, k, n, (unsigned)tile, pix_row ^ ((attr & 2) ? 0xF : 0), x);
            const uint8_t *td;
            if (ng->sys == SYS_AES) {     /* cartridge: C-ROM; tile number masked like the address decoding */
                if (tile >= crom_tiles) { tile &= crom_mask; if (tile >= crom_tiles) continue; }
                td = &ng->crom[tile * 128];
            } else {
                tile &= 0x7FFF; /* 4 MiB sprite RAM = 32768 tiles */
                td = &ng->spr[tile * 128];
            }
            if (attr & 2) pix_row ^= 0xF;
            uint16_t pbase = (uint16_t)((attr >> 8) << 4);
            bool hflip = attr & 1;
            int ox = x;
            for (int i = 0; i < 16; i++) {
                int sx = hflip ? 15 - i : i;
                if (!hzoom_mask[zoom_x][i]) continue;
                int c = spr_pixel(td, sx, pix_row);
                int px = ox & 0x1FF;
                if (c) line[px] = (uint16_t)(pbase | c) | 0x8000;
                ox++;
            }
        }
    }
}

/* end of line vpos: output it, render line vpos+1, parse line vpos+2 */
void video_line_end(int vpos, uint32_t *framebuf)
{
    if (vpos >= FIRST_VIS_LINE && vpos < FIRST_VIS_LINE + SCREEN_H)
        video_render_line(vpos, &framebuf[(vpos - FIRST_VIS_LINE) * SCREEN_W]);
    int r = (vpos + 1) % LINES_PER_FRAME, p = (vpos + 2) % LINES_PER_FRAME;
    if (r >= FIRST_VIS_LINE && r < FIRST_VIS_LINE + SCREEN_H) render_sprites(r);
    if (p >= FIRST_VIS_LINE && p < FIRST_VIS_LINE + SCREEN_H) {
        parse_line(p);
        if (video_wide_margin > 0) {
            if (p == FIRST_VIS_LINE) wide_frame();
            wide_parse_line(p);
        }
    }
}

uint32_t video_wide_fb[VIDEO_WIDE_MAX * SCREEN_H];
int video_wide_margin = 0;
bool video_wide_always = false;
static bool fix_tile_plain(const uint8_t *td)
{
    int c = fix_pixel(td, 0, 0);
    if (!c) return false;
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) if (fix_pixel(td, x, y) != c) return false;
    return true;
}

/* not empty, and the same again every two pixels across (plain, or hatched): a piece of a bar, which can be put
   side by side with itself to make the bar longer */
static bool fix_tile_bar(const uint8_t *td)
{
    bool any = false;
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
            int c = fix_pixel(td, x, y);
            if (c) any = true;
            if (x < 6 && fix_pixel(td, x + 2, y) != c) return false;
        }
    return any;
}

/* the FIX tile of map entry e in column col, row row. Cartridge with S data > 128 KiB: row/column banks (MAME
   neogeo_spr.cpp, BSD-3), gbank from fix_banks() */
static inline const uint8_t *fix_tile(int col, int row, uint16_t e, bool banked, const int *gbank, uint32_t fmask)
{
    uint32_t code = e & 0xFFF;
    if (banked) {
        if (cart_fix_banktype == 1) code += 0x1000 * (gbank[(row - 2) & 31] ^ 3);
        else if (cart_fix_banktype == 3) code += 0x3000;   /* no banking: the default bank */
        else code += 0x1000 * (((ng->vram[0x7500 + ((row - 1) & 31) + 32 * (col / 6)] >> (5 - (col % 6)) * 2) & 3) ^ 3);
    }
    const uint8_t *bf = hle_board_fix();   /* the BIOS's FIX ROM (its US screen) */
    return bf ? &bf[((e & 0xFFF) * 32) & 0x1FFFF] : &ng->fix[(code * 32) & fmask];
}

/* cartridge with S data > 128 KiB: row/column banks (see fix_tile) */
static void fix_params(bool *banked, int *gbank, uint32_t *fmask)
{
    *banked = ng->sys == SYS_AES && ng->fix_size > 0x20000 && cart_fix_banktype;
    memset(gbank, 0, 34 * sizeof gbank[0]);
    if (*banked && cart_fix_banktype == 1) {
        int bank = 0, k = 0, y = 0;
        while (y < 32) {
            if (ng->vram[0x7500 + k] == 0x0200 && (ng->vram[0x7580 + k] & 0xff00) == 0xff00) {
                bank = ng->vram[0x7580 + k] & 3;
                gbank[y++] = bank;
            }
            gbank[y++] = bank;
            k += 2;
        }
    }
    *fmask = (ng->sys == SYS_AES && ng->fix_size ? ng->fix_size : 0x20000) - 1;
}

/* the columns of a FIX row that show something, as bits */
static uint64_t fix_row_bits(int row, bool banked, const int *gbank, uint32_t fmask)
{
    static const uint8_t none[32];
    uint64_t bits = 0;
    if (row < 0 || row > 31) return 0;
    for (int col = 0; col < 40; col++)
        if (memcmp(fix_tile(col, row, ng->vram[0x7000 + col * 32 + row], banked, gbank, fmask), none, 32)) bits |= 1ull << col;
    return bits;
}

/* its pieces: columns side by side, a gap of one column (a space in a text) not parting them. First and last column
   of each; returns how many */
static int fix_runs(uint64_t bits, int run[][2])
{
    int n = 0;
    for (int c = 0; c < 40; c++) {
        if (!(bits >> c & 1)) continue;
        int t = c;
        for (;;) {
            if (t + 1 < 40 && (bits >> (t + 1) & 1)) t += 1;
            else if (t + 2 < 40 && (bits >> (t + 2) & 1)) t += 2;
            else break;
        }
        run[n][0] = c; run[n][1] = t; n++;
        c = t;
    }
    return n;
}

/* Where the pieces of FIX row `row` belong in the wider view (fix_grp, fix_cut_l/r; see "the HUD in the wider view"):
     - a piece left of the middle goes with the left edge if it lies at that edge (begins within HUD_EDGE pixels
       of it), or right over or under a piece that does (a name under a bar); one right of the middle likewise.
       Any other piece of one side stays in the middle, at its distance from what is beside it (the fighters'
       names around the VS of a round's opening);
     - a piece across the middle that reaches towards an edge (a life bar running into the timer) is parted: its
       middle stays, as wide as the pieces in the middle of the rows above and below it (the timer), its ends go
       with the edges. The bar is cut at the bar tile nearest to the middle, and the cut is filled with that tile
       side by side (the tile where the bar's filling ends is no bar tile: it stays with the middle, so the bar
       still shows what it showed);
     - another piece across the middle stays there whole if it lies about the middle (a text); else only its
       part at the very middle stays (a score written beside the timer goes with its edge). */
/* the FIX row in the screen's upper part with a bar through the middle that reaches towards the edges (the life bars),
   -1: none. A row filled from edge to edge is none: the game blanks the screen with those. */
static int fix_bar_row(void)
{
    if (ng->fix_disable) return -1;
    bool banked; int gbank[34]; uint32_t fmask;
    fix_params(&banked, gbank, &fmask);
    for (int row = 2; row <= 8; row++) {
        int run[20][2], n = fix_runs(fix_row_bits(row, banked, gbank, fmask) & ~(1ull | 1ull << 39), run);
        for (int i = 0; i < n; i++)
            if (run[i][0] < 8 && run[i][1] > 31 && !(run[i][0] <= 1 && run[i][1] >= 38)) return row;
    }
    return -1;
}

/* The pair of names (a round's opening: one fighter's name, an emblem, the other's name, and a logo beside them).
 * The game sets the three to the left of the logo; on the wider screen the logo goes to the edge like the rest of
 * the HUD, and the names with their emblem into the very middle. Found by its shape: two FIX rows or more that
 * hold just two pieces, one left of the middle and one beginning at it, neither at an edge, with a gap between
 * them, and a sprite chain at full size lying in that gap (the emblem). Rows right over and under them that hold
 * only one of the names (one is written in two lines, the other in one) are of the pair too. Then
 *   - the names and the emblem move sideways until the gap's middle is the screen's (vs_move; never further than
 *     the pieces of the edges move, so nothing comes nearer to anything than the game had it), the left name
 *     VS_NUDGE pixels more: the emblem's letters do not sit in the middle of their own picture, and so both
 *     names end up as near to them;
 *   - the chains drawn next to the emblem in the sprites' order that lie in the same rows (a fighter does not:
 *     he stands far higher) go with the edge of their side. */
#define VS_NUDGE 2
#define VS_KEYS 8
#define VS_GLIDE 12
static int vs_edge;                        /* how far what lies beside the pair moves */
static int vs_glide;                       /* the first pair of all, not known before its names are there: it slides to
                                              its place in VS_GLIDE frames */
static int vs_top = -1, vs_bot, vs_move;   /* FIX rows of the pair (vs_top < 0: none), and how far it moves */
/* the last pair seen: where its gap was, its lines, and the pieces beside it by place and size. The game shows the
   logo and lets the emblem grow before it writes the names; with these they are at their places from the start
   the next time, and do not jump there when the names come. */
static int vs_mem_gap, vs_mem_y0, vs_mem_y1, vs_nkeys;
static uint32_t vs_key[VS_KEYS];
static uint8_t vs_key_g[VS_KEYS];
typedef struct { short n, k, x0, w; uint32_t key; bool in, mid; } VsChain;

static void vs_frame(const uint16_t *v)
{
    vs_top = -1; vs_move = 0; vs_edge = hud_e;
    if (hud_e <= 0 || ng->fix_disable) return;
    bool banked; int gbank[34]; uint32_t fmask;
    fix_params(&banked, gbank, &fmask);
    int top = -1, bot = -1, at = 0, bs = 40;
    for (int row = 2; row < 30; row++) {
        int run[20][2], n = fix_runs(fix_row_bits(row, banked, gbank, fmask) & ~(1ull | 1ull << 39), run);
        bool pair = n == 2 && run[0][1] < 20 && run[0][0] * 8 > HUD_EDGE && run[1][0] >= 18 && run[1][0] <= 21
                    && run[1][1] * 8 + 8 < SCREEN_W - HUD_EDGE && run[1][0] - run[0][1] >= 3;
        if (pair) {
            if (top < 0) top = row;
            bot = row;
            if (run[0][1] > at) at = run[0][1];
            if (run[1][0] < bs) bs = run[1][0];
        } else if (top >= 0) break;
    }
    bool pair = top >= 0 && bot > top;
    for (int dir = -1; pair && dir <= 1; dir += 2)
        for (int row = dir < 0 ? top - 1 : bot + 1, i = 0; i < 3 && row >= 2 && row < 30; row += dir, i++) {
            int run[20][2], n = fix_runs(fix_row_bits(row, banked, gbank, fmask) & ~(1ull | 1ull << 39), run);
            if (n != 1) break;
            bool l = run[0][1] <= at && run[0][1] >= at - 8 && run[0][0] * 8 > HUD_EDGE;
            bool r = run[0][0] >= bs && run[0][0] <= bs + 2 && run[0][1] * 8 + 8 < SCREEN_W - HUD_EDGE;
            if (!l && !r) break;
            if (dir < 0) top = row; else bot = row;
        }
    if (!pair && !vs_nkeys) return;
    int gap = pair ? ((at + 1) * 8 + bs * 8) / 2 : vs_mem_gap;
    int y0 = pair ? top * 8 : vs_mem_y0, y1 = pair ? bot * 8 + 8 : vs_mem_y1;   /* lines as the sprites count them */

    static VsChain ch[MAX_SPRITES];
    int nc = 0, em = -1;
    for (int n = 1; n < MAX_SPRITES; ) {
        uint16_t s3 = v[0x8200 + n], s2 = v[0x8000 + n];
        int k = 1, w = ((s2 >> 8) & 0xF) + 1, rows = s3 & 0x3F;
        while (n + k < MAX_SPRITES && (v[0x8200 + n + k] & 0x40)) { w += ((v[0x8000 + n + k] >> 8) & 0xF) + 1; k++; }
        if (!(s3 & 0x40) && rows && !wide_of_ring[n] && n > hud_top_ring) {
            int x = v[0x8400 + n] >> 7, ty = (0x200 - (s3 >> 7)) & 0x1FF, h = rows * 16;
            VsChain *c = &ch[nc++];
            c->n = (short)n; c->k = (short)k; c->x0 = (short)(x >= 0x1C0 ? x - 0x200 : x); c->w = (short)w;
            c->key = (uint32_t)x | (uint32_t)(s3 >> 7) << 9 | (uint32_t)rows << 18 | (uint32_t)(k > 63 ? 63 : k) << 24;
            bool band = rows <= 0x20 && ty < y1 && ty + h > y0 && ty >= y0 - 56 && ty + h <= y1 + 32;
            int off = 2 * c->x0 + w - 2 * gap;
            c->in = band && (s2 & 0xFF) == 0xFF;
            c->mid = band && w <= 96 && off >= -16 && off <= 16;        /* the emblem, at any size */
            if (c->in && c->mid && w >= 32) em = nc - 1;
        }
        n += k;
    }
    int move = SCREEN_W / 2 - gap;
    if (move > hud_e) move = hud_e;
    if (move < -hud_e) move = -hud_e;

    if (pair) {
        if (em < 0) return;
        if (vs_glide < VS_GLIDE) vs_glide++;
        vs_top = top; vs_bot = bot; vs_move = move * vs_glide / VS_GLIDE; vs_edge = hud_e * vs_glide / VS_GLIDE;
        uint32_t key[VS_KEYS]; uint8_t key_g[VS_KEYS]; int nkeys = 0;
        int ex0 = ch[em].x0, ex1 = ex0 + ch[em].w;
        for (int dir = -1; dir <= 1; dir += 2)
            for (int i = em + (dir > 0); i >= 0 && i < nc && ch[i].in; i += dir) {
                uint8_t g = ch[i].x0 >= ex1 - 8 ? 8 : ch[i].x0 + ch[i].w <= ex0 + 8 ? 7 : 4;
                for (int j = 0; j < ch[i].k; j++) wide_hud[ch[i].n + j] = g;
                if (g != 4 && nkeys < VS_KEYS) { key[nkeys] = ch[i].key; key_g[nkeys++] = g; }
            }
        /* remembered: the fullest set of pieces seen at this place (the pieces go one by one when the pair leaves) */
        if (gap != vs_mem_gap || nkeys >= vs_nkeys) {
            memcpy(vs_key, key, sizeof key); memcpy(vs_key_g, key_g, sizeof key_g);
            vs_nkeys = nkeys; vs_mem_gap = gap; vs_mem_y0 = y0; vs_mem_y1 = y1;
        }
        return;
    }

    /* no names (yet): the pieces of the last pair, if two of them or more are there again */
    int first = -1, last = -1, hits = 0;
    for (int i = 0; i < nc; i++)
        for (int q = 0; q < vs_nkeys; q++)
            if (ch[i].key == vs_key[q]) { if (first < 0) first = i; last = i; hits++; break; }
    if (hits < (vs_nkeys < 2 ? vs_nkeys : 2)) return;
    vs_move = move * vs_glide / VS_GLIDE; vs_edge = hud_e * vs_glide / VS_GLIDE;
    /* with them all chains drawn next to them that lie in the pair's rows (a piece that still changes, the emblem
       while it grows), each by where it lies around the emblem's place */
    while (first > 0 && (ch[first - 1].in || ch[first - 1].mid)) first--;
    while (last + 1 < nc && (ch[last + 1].in || ch[last + 1].mid)) last++;
    for (int i = first; i <= last; i++) {
        if (!ch[i].in && !ch[i].mid) continue;
        uint8_t g = ch[i].mid ? 4 : ch[i].x0 >= gap + 24 ? 8 : ch[i].x0 + ch[i].w <= gap - 24 ? 7 : 4;
        for (int j = 0; j < ch[i].k; j++) wide_hud[ch[i].n + j] = g;
    }
}

/* is a piece at the given edge in the row over or under columns s..t of `row`? */
static bool fix_by_edge(int row, int s, int t, bool left, bool banked, const int *gbank, uint32_t fmask)
{
    for (int d = -1; d <= 1; d += 2) {
        int nr[20][2], nn = fix_runs(fix_row_bits(row + d, banked, gbank, fmask) & ~(1ull | 1ull << 39), nr);
        for (int k = 0; k < nn; k++)
            if (nr[k][0] <= t && nr[k][1] >= s && (left ? nr[k][0] * 8 <= HUD_EDGE : nr[k][1] * 8 + 8 >= SCREEN_W - HUD_EDGE)) return true;
    }
    return false;
}

static void fix_layout(int row, bool banked, const int *gbank, uint32_t fmask, const uint16_t *pal)
{
    memset(fix_grp, 0, sizeof fix_grp);
    memset(fix_off, 0, sizeof fix_off);
    fix_cut_l = fix_cut_r = -1;
    uint64_t all = fix_row_bits(row, banked, gbank, fmask), bits = all;
    /* the game's own cover over the picture's first and last 8 pixels (games made for 304 columns): a plain dark
       block. The wider view shows the stage under it. */
    for (int col = 0; col < 40; col += 39) {
        uint16_t e = ng->vram[0x7000 + col * 32 + row];
        const uint8_t *td = fix_tile(col, row, e, banked, gbank, fmask);
        if (fix_tile_plain(td) && (color_lut[pal[(e >> 12) << 4 | fix_pixel(td, 0, 0)]] & 0xF0F0F0) == 0) {
            fix_grp[col] = 4; bits &= ~(1ull << col);
        }
    }
    int run[20][2], n = fix_runs(bits, run);
    fix_full_l = fix_full_r = false;
    for (int i = 0; i < n; i++)
        if (run[i][0] <= 1 && run[i][1] >= 38) {
            fix_full_l = fix_tile_plain(fix_tile(run[i][0], row, ng->vram[0x7000 + run[i][0] * 32 + row], banked, gbank, fmask));
            fix_full_r = fix_tile_plain(fix_tile(run[i][1], row, ng->vram[0x7000 + run[i][1] * 32 + row], banked, gbank, fmask));
        }
    if (back_top) {
        /* a screen without a stage: only a row's two pieces at its two edges go to the edges */
        int le = -1, re = -1;
        for (int i = 0; i < n; i++) {
            if (run[i][1] < 20 && run[i][0] * 8 <= HUD_EDGE) le = i;
            if (run[i][0] >= 20 && run[i][1] * 8 + 8 >= SCREEN_W - HUD_EDGE) re = i;
        }
        for (int i = 0; i < n; i++)
            for (int c = run[i][0]; c <= run[i][1]; c++) fix_grp[c] = le >= 0 && re >= 0 && i == le ? 1 : le >= 0 && re >= 0 && i == re ? 3 : 2;
        return;
    }
    for (int i = 0; i < n; i++) {
        int s = run[i][0], t = run[i][1], bl, br;        /* columns before bl: left; from br on: right */
        if (t < 20) { bl = s * 8 <= HUD_EDGE || fix_by_edge(row, s, t, true, banked, gbank, fmask) ? 40 : 0; br = 40; }
        else if (s >= 20) { br = t * 8 + 8 >= SCREEN_W - HUD_EDGE || fix_by_edge(row, s, t, false, banked, gbank, fmask) ? 0 : 40; bl = 0; }
        else if (s < 8 || t > 31) {
            int lo = 40, hi = -1;
            for (int d = -1; d <= 1; d += 2) {
                int nr[20][2], nn = fix_runs(fix_row_bits(row + d, banked, gbank, fmask), nr);
                for (int k = 0; k < nn; k++)
                    if (nr[k][0] < 20 && nr[k][1] >= 20 && nr[k][0] >= 12 && nr[k][1] <= 27) {
                        if (nr[k][0] < lo) lo = nr[k][0];
                        if (nr[k][1] > hi) hi = nr[k][1];
                    }
            }
            if (hi >= 0) { bl = lo; br = hi + 1; } else { bl = 18; br = 22; }
            for (int c = bl - 1; c >= s && c >= bl - 3; c--)
                if (fix_tile_bar(fix_tile(c, row, ng->vram[0x7000 + c * 32 + row], banked, gbank, fmask))) { bl = c + 1; fix_cut_l = bl * 8; break; }
            for (int c = br; c <= t && c <= br + 2; c++)
                if (fix_tile_bar(fix_tile(c, row, ng->vram[0x7000 + c * 32 + row], banked, gbank, fmask))) { br = c; fix_cut_r = br * 8; break; }
        }
        else if (s + t >= 35 && s + t <= 43) { bl = 0; br = 40; }
        else {
            bl = br = 20;
            while (bl > s && (bits >> (bl - 1) & 1)) bl--;
            while (br <= t && (bits >> br & 1)) br++;
        }
        for (int c = s; c <= t; c++) fix_grp[c] = c < bl ? 1 : c < br ? 2 : 3;
        if (vs_top >= 0 && row >= vs_top && row <= vs_bot)       /* the pair of names: see vs_frame */
            for (int c = s; c <= t; c++) { fix_grp[c] = 2; fix_off[c] = (int8_t)(vs_move + (t < 20 && hud_e >= VS_NUDGE ? VS_NUDGE : 0)); }
    }
}

/* ArcadeRecomp, the wider view: line vpos again with video_wide_margin columns more at each side. With a stage:
   the stage's sprites (moved sideways by wide_shift), over them the HUD's sprites and the FIX layer, each piece at
   its place on the wider screen. Without one: the line of 320 as just made (fb), in the middle. */
static void wide_line(int vpos, const uint32_t *fb)
{
    int m = wide_m, w = SCREEN_W + 2 * m, at = m - wide_shift;     /* at: where the stage's screen x 0 is */
    uint32_t *out = &video_wide_fb[(vpos - FIRST_VIS_LINE) * w];
    const uint16_t *pal = ng->pal[ng->pal_bank];
    const uint16_t *back = backbuf[vpos & 1];
    if (back_top && ng->video_enable) {           /* how plain the background is where it would be mirrored */
        uint16_t seen[8]; int ns = 0;
        for (int k = 0; k < 2 * m && ns < 8; k++) {
            uint16_t p = back[k < m ? k : SCREEN_W - 2 * m + k]; int j = 0;
            while (j < ns && seen[j] != p) j++;
            if (j == ns) seen[ns++] = p;
        }
        back_busy += ns; back_lines++;
    }
    uint16_t side_p[2] = { 0, 0 };                /* the background's colour of this line, left and right */
    for (int e = 0; e < 2 && back_top; e++) {
        static uint32_t above[2]; static bool has_above[2];
        uint16_t val[12]; int cnt[12], nv = 0, best = 0, bd = 1 << 30;
        for (int x = 0; x < BACK_EDGE; x++) {
            uint16_t p = back[e ? SCREEN_W - 1 - x : x]; int j = 0;
            while (j < nv && val[j] != p) j++;
            if (j == nv) { if (nv == 12) continue; val[nv] = p; cnt[nv++] = 0; }
            cnt[j]++;
        }
        if (vpos == FIRST_VIS_LINE) has_above[e] = false;
        for (int j = 0; j < nv; j++) {
            uint32_t c = color_lut[pal[val[j] ? val[j] & 0xFFF : 0xFFF]];
            int d = 0;
            if (has_above[e]) {
                if (cnt[j] < BACK_EDGE / 8) continue;
                for (int k = 0; k < 24; k += 8) { int a = (int)(c >> k & 0xFF) - (int)(above[e] >> k & 0xFF); d += a < 0 ? -a : a; }
            }
            if (d < bd || (d == bd && cnt[j] > cnt[best])) { bd = d; best = j; }
        }
        if (bd == 1 << 30) for (int j = 1; j < nv; j++) if (cnt[j] > cnt[best]) best = j;
        side_p[e] = val[best];
        above[e] = color_lut[pal[side_p[e] ? side_p[e] & 0xFFF : 0xFFF]]; has_above[e] = true;
    }
    if (!(ng->video_enable && (video_wide_live || video_wide_always))) {
        uint32_t side = color_lut[pal[0xFFF]];
        if (ng->shadow && ng->video_enable) side = (side >> 1 & 0x7F7F7F) | 0xFF000000u;
        for (int i = 0; i < w; i++) out[i] = side;
        memcpy(out + m, fb, SCREEN_W * sizeof *fb);
        return;
    }

    /* the FIX layer's pixels of this line, each piece at its place */
    static uint16_t hf[VIDEO_WIDE_MAX];
    int e = hud_e;
    memset(hf, 0, (size_t)w * sizeof hf[0]);
    for (int x = 0; x < SCREEN_W; x++) {
        uint16_t f = fixline[x];
        int g = fix_grp[x >> 3];
        if (f && g != 4) {
            int to = m + x + (g == 1 ? -e : g == 3 ? e : 0) + fix_off[x >> 3];
            if (to >= 0 && to < w) hf[to] = f;
        }
    }
    if (e > 0) {
        /* a cut bar: the tile beside the cut again and again, in step with it */
        if (fix_cut_l > 0) for (int i = 0; i < e; i++) { uint16_t f = fixline[fix_cut_l - 8 + (i & 7)]; if (f) hf[m + fix_cut_l - e + i] = f; }
        if (fix_cut_r > 0) for (int i = 0; i < e; i++) { uint16_t f = fixline[fix_cut_r + ((i - e) & 7)]; if (f) hf[m + fix_cut_r + i] = f; }
    }

    if (fix_full_l) { int l = 0; while (l < w && !hf[l]) l++; if (l + 8 <= w) for (int i = 0; i < l; i++) hf[i] = hf[l + ((i - l) & 7)]; }
    if (fix_full_r) { int r = w - 1; while (r >= 0 && !hf[r]) r--; if (r >= 7) for (int i = r + 1; i < w; i++) hf[i] = hf[r - 7 + ((i - r - 1) & 7)]; }

    const uint16_t *line = widebuf[vpos & 1], *hud = hudbuf[vpos & 1];
    int bank = ng->pal_bank;
    for (int i = 0; i < w; i++) {
        uint16_t p = hf[i];
        if (!p) p = hud[(i - m) & 0x1FF];
        if (!p) p = line[(i - at) & 0x1FF];
        int idx, x = i - m;
        if (!p) {
            int sx = i - at;
            if (hole_n0[0] && sx < hole_x[0]) p = holebuf[0][vpos & 1][hole_x[0] & 0x1FF];
            else if (hole_n0[1] && sx > hole_x[1]) p = holebuf[1][vpos & 1][hole_x[1] & 0x1FF];
        }
        if (!p && back_top) p = x < 0 ? side_p[0] : x >= SCREEN_W ? side_p[1] : back[x];
        idx = p ? p & 0xFFF : 0xFFF;
        /* the palette as it is at the pixel's time in the line (a pixel beside the picture: at the picture's edge) */
        uint32_t c = color_lut[nplog ? pal_at(bank, idx, 14 + (x < 0 ? 0 : x >= SCREEN_W ? SCREEN_W - 1 : x)) : pal[idx]];
        if (ng->shadow) c = (c >> 1 & 0x7F7F7F) | 0xFF000000u;
        out[i] = c;
    }
}

static void render_line_320(int vpos, uint32_t *fb);
void video_render_line(int vpos, uint32_t *fb)
{
    render_line_320(vpos, fb);
    if (video_wide_margin > 0 && vpos >= FIRST_VIS_LINE && vpos < FIRST_VIS_LINE + SCREEN_H) wide_line(vpos, fb);
}

static void render_line_320(int vpos, uint32_t *fb)
{
    const uint16_t *pal = ng->pal[ng->pal_bank];
    uint32_t back = color_lut[pal[0xFFF]];
    for (int x = 0; x < SCREEN_W; x++) fb[x] = back;
    if (video_wide_margin > 0) memset(fixline, 0, sizeof fixline);
    if (!ng->video_enable) return;

    /* palette indexes first; colours at the end, at each pixel's time if the palette changed in this line */
    static uint16_t pix[SCREEN_W];
    const uint16_t *line = sprbuf[vpos & 1];
    for (int i = 0; i < SCREEN_W; i++) pix[i] = line[i] ? (line[i] & 0xFFF) : 0xFFF;

    if (!ng->fix_disable) {
        int row = (vpos >> 3) & 31, py = vpos & 7;
        bool banked; int gbank[34]; uint32_t fmask;
        fix_params(&banked, gbank, &fmask);
        if (video_wide_margin > 0 && (py == 0 || vpos == FIRST_VIS_LINE)) fix_layout(row, banked, gbank, fmask, pal);
        /* the LSPC reads the map entry of column col during the line, for the left 4 pixels at line pixel
           9 + 8 col and again for the right 4 at 13 + 8 col (simulation: FIX map latch before each S-ROM fetch) */
        for (int half = 0; half < 320 / 4; half++) {
            int col = half >> 1;
            uint16_t e = vram_at((uint16_t)(0x7000 + col * 32 + row), 9 + 4 * half);
            const uint8_t *td = fix_tile(col, row, e, banked, gbank, fmask);
            uint16_t pb = (uint16_t)((e >> 12) << 4);
            for (int k = (half & 1) * 4; k < (half & 1) * 4 + 4; k++) {
                int c = fix_pixel(td, k, py);
                if (c) { pix[col * 8 + k] = (uint16_t)(pb | c); fixline[col * 8 + k] = (uint16_t)(pb | c) | 0x8000; }
            }
        }
    }

    if (lspclog_pix && (long)ng->frame == lspclog_frame + lspclog_frames - 1) { int16_t v = (int16_t)vpos; fwrite(&v, 2, 1, lspclog_pix); fwrite(pix, 2, SCREEN_W, lspclog_pix); }
    if (nplog) for (int x = 0; x < SCREEN_W; x++) fb[x] = color_lut[pal_at(ng->pal_bank, pix[x], 14 + x)];
    else for (int x = 0; x < SCREEN_W; x++) fb[x] = color_lut[pal[pix[x]]];

    if (ng->shadow)
        for (int x = 0; x < SCREEN_W; x++) fb[x] = (fb[x] >> 1 & 0x7F7F7F) | 0xFF000000u;
}
