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
 *   - everything else (fighters, objects) is drawn where the game put it.
 * Own list and line buffer; nothing here writes to the game's memory. */
#define WIDE_PER_LINE 192
#define RING_MAX 8
#define RING_COLS 256                    /* columns of a stage that are kept: 4096 pixels */
#define RING_NONE (-0x40000000)
typedef struct {
    int base;                            /* first of the 32 sprites, 0 = unused */
    bool found, periodic;                /* periodic: the game lets the ring wrap in the picture (an endless layer) */
    int scroll;                          /* unwrapped: the stage column c is at screen x = c * 16 - scroll */
    int rows;                            /* height of the columns the game shows, 0 = none shown */
    int origin;                          /* the stage column kept in tiles[0] */
    int held[32];                        /* the stage column a sprite holds */
    bool doubt[32];                      /* held[] was a guess (a write beside the screen that looked like an animation) */
    uint16_t seen[32][64];               /* the sprite's tiles as last looked at */
    uint16_t tiles[RING_COLS][64];
    uint8_t known[RING_COLS];
} Ring;
static Ring rings[RING_MAX];
static uint16_t widebuf[2][512];
static uint16_t wide_list[4][WIDE_PER_LINE + 1];
static uint8_t wide_rows[MAX_SPRITES];            /* height for a column the game switched off, 0 = leave it off */
static const uint16_t *wide_src[MAX_SPRITES];     /* its tiles if not the sprite's own */
static int wide_shift, wide_m;                    /* this frame: sideways move, columns more at each side */
static bool wide_was_live;
int video_wide_w = SCREEN_W;
bool video_wide_live = false;

static inline int floor16(int a) { return a >= 0 ? a / 16 : -((15 - a) / 16); }
static inline int ring_x(int x, int from) { return ((x - from) & 0x1FF) + from; }   /* x mod 512 in [from, from + 512) */

static bool ring_at(const uint16_t *v, int n)
{
    if (n + 32 > MAX_SPRITES) return false;
    uint16_t s3 = v[0x8200 + n], s2 = v[0x8000 + n];
    int x = v[0x8400 + n] >> 7;
    if (((s2 >> 8) & 0xF) != 0xF) return false;
    for (int j = 0; j < 32; j++) {
        uint16_t m3 = v[0x8200 + n + j];
        if ((m3 & 0x40) || (m3 >> 7) != (s3 >> 7) || (v[0x8000 + n + j] & 0xFFF) != (s2 & 0xFFF)) return false;
        if ((v[0x8400 + n + j] >> 7) != ((x + 16 * j) & 0x1FF)) return false;
    }
    return !(n + 32 < MAX_SPRITES && (v[0x8200 + n + 32] & 0x40));
}

static void ring_store(Ring *r, int c, const uint16_t *t)
{
    int i = c - r->origin;
    if (i < 0 || i >= RING_COLS) return;
    memcpy(r->tiles[i], t, sizeof r->tiles[0]);
    r->known[i] = 1;
}

static bool ring_has(const Ring *r, int c)
{
    if (r->periodic || r->held[c & 31] == c) return true;
    int i = c - r->origin;
    return i >= 0 && i < RING_COLS && r->known[i];
}

/* a new scene: the ring as it is, taken as the stage from 96 pixels left of the screen to 96 right of it (what the
   game loads when a stage begins) */
static void ring_reset(Ring *r, const uint16_t *v)
{
    r->scroll = (-(v[0x8400 + r->base] >> 7)) & 0x1FF;
    r->periodic = false;
    r->origin = floor16(r->scroll + 160) - RING_COLS / 2;
    memset(r->known, 0, sizeof r->known);
    for (int j = 0; j < 32; j++) {
        int c = floor16(r->scroll + ring_x(j * 16 - r->scroll, -96));
        r->held[j] = c; r->doubt[j] = false;
        memcpy(r->seen[j], &v[(r->base + j) * 64], sizeof r->seen[0]);
        ring_store(r, c, r->seen[j]);
    }
}

/* one frame later: where the ring is now, what the game wrote into it. Returns how far it moved. */
static int ring_update(Ring *r, const uint16_t *v)
{
    int now = (-(v[0x8400 + r->base] >> 7)) & 0x1FF;
    int d = ((now - r->scroll + 256) & 0x1FF) - 256;
    r->scroll += d;
    bool wr[32]; int nwr = 0;
    for (int j = 0; j < 32; j++) { wr[j] = memcmp(r->seen[j], &v[(r->base + j) * 64], sizeof r->seen[0]) != 0; nwr += wr[j]; }
    if (nwr >= 12) { ring_reset(r, v); return 256; }

    /* the columns the game shows, untouched: they tell whether the count is still right */
    int off = 0, cnt = 0; bool same = true;
    for (int j = 0; j < 32; j++) {
        if (wr[j] || !(v[0x8200 + r->base + j] & 0x3F)) continue;
        int sx = ring_x(j * 16 - r->scroll, -96);
        if (sx < 0 || sx > SCREEN_W - 16) continue;
        int c = floor16(r->scroll + sx);
        if (r->doubt[j]) { r->held[j] = c; r->doubt[j] = false; ring_store(r, c, r->seen[j]); continue; }
        int dd = c - r->held[j];
        if (!cnt) off = dd; else if (dd != off) same = false;
        cnt++;
    }
    if (cnt && (off != 0 || !same)) {
        if (same) r->scroll -= off * 16;      /* the camera jumped more than half a ring: counted the wrong way round */
        else r->periodic = true;              /* the game shows the ring wrapped: an endless layer */
    }

    for (int j = 0; j < 32; j++) {
        if (!wr[j]) continue;
        const uint16_t *t = &v[(r->base + j) * 64];
        int sx = ring_x(j * 16 - r->scroll, -96), c = floor16(r->scroll + sx), h = r->held[j];
        bool guess = false;
        if (h != c && !(v[0x8200 + r->base + j] & 0x3F)) {
            /* a column the game does not show, and the sprite held the stage from the other side: either the game
               loads the near column now, or it only moves on an animation of the far one it still holds */
            int i = h - r->origin, diff = 64;
            if (i >= 0 && i < RING_COLS && r->known[i]) { diff = 0; for (int k = 0; k < 64; k++) diff += r->tiles[i][k] != t[k]; }
            if (diff <= 32) { c = h; guess = true; }
        }
        r->held[j] = c; r->doubt[j] = guess;
        ring_store(r, c, t);
        memcpy(r->seen[j], t, sizeof r->seen[0]);
    }
    return d < 0 ? -d : d;
}

/* how many pixels beside the screen the layer is known, left and right */
static void ring_reach(const Ring *r, int *left, int *right)
{
    *left = *right = 0;
    for (int c = floor16(r->scroll - 1); *left < 160 && ring_has(r, c); c--) *left = r->scroll - c * 16;
    for (int c = floor16(r->scroll + SCREEN_W); *right < 160 && ring_has(r, c); c++) *right = c * 16 + 16 - r->scroll - SCREEN_W;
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

    int moved = 0, left = 512, right = 512; bool any = false;
    for (int n = 1; n + 32 <= MAX_SPRITES; n++) {
        if (!ring_at(v, n)) continue;
        Ring *r = NULL;
        for (int k = 0; k < RING_MAX; k++) if (rings[k].base == n) r = &rings[k];
        if (r) { int d = ring_update(r, v); if (d > moved) moved = d; }
        else {
            for (int k = 0; k < RING_MAX && !r; k++) if (!rings[k].base) r = &rings[k];
            if (!r) { n += 31; continue; }
            r->base = n; ring_reset(r, v); moved = 256;
        }
        r->found = true; r->rows = 0;
        for (int j = 0; j < 32; j++) { int h = v[0x8200 + n + j] & 0x3F; if (h > r->rows) r->rows = h; }
        if (r->rows) {
            int l, rr; ring_reach(r, &l, &rr);
            if (l < left) left = l;
            if (rr < right) right = rr;
            any = true;
        }
        n += 31;
    }
    for (int k = 0; k < RING_MAX; k++) if (!rings[k].found) rings[k].base = 0;   /* gone: a new scene will begin anew */

    video_wide_live = any;
    if (any) {
        /* the wider picture shows screen x from -m + shift to 320 + m + shift: only known stage, as near the
           middle as that allows; it moves back to the middle only while the game scrolls, and with 16 pixels of
           play so that the loading of single columns does not make it go to and fro */
        int low = wide_m - left, high = right - wide_m, s = wide_was_live ? wide_shift : 0;
        if (low > high) s = (low + high) / 2;
        else {
            if (s < low) s = low;
            if (s > high) s = high;
            if (s > 0) { int fl = low + 16 > 0 ? low + 16 : 0; if (s > fl) s -= moved < s - fl ? moved : s - fl; }
            else if (s < 0) { int ce = high - 16 < 0 ? high - 16 : 0; if (s < ce) s += moved < ce - s ? moved : ce - s; }
        }
        if (s > wide_m) s = wide_m;
        if (s < -wide_m) s = -wide_m;
        wide_shift = s;
        for (int k = 0; k < RING_MAX; k++) {
            const Ring *r = &rings[k];
            if (!r->base || !r->rows) continue;
            int from = -wide_m + s - 16;
            for (int j = 0; j < 32; j++) {
                int n = r->base + j;
                if (v[0x8200 + n] & 0x3F) continue;                    /* the game shows it */
                int x = ring_x(j * 16 - r->scroll, from);
                if (x >= SCREEN_W + wide_m + s) continue;              /* not in the wider picture */
                int c = floor16(r->scroll + x), i = c - r->origin;
                if (r->periodic || r->held[j] == c) wide_rows[n] = (uint8_t)r->rows;
                else if (i >= 0 && i < RING_COLS && r->known[i]) { wide_rows[n] = (uint8_t)r->rows; wide_src[n] = r->tiles[i]; }
            }
        }
    } else wide_shift = 0;
    wide_was_live = any;
}

static void wide_parse_line(int vpos)
{
    uint16_t *list = wide_list[vpos & 3];
    int nact = 0, y = 0, rows = 0;
    for (int n = 1; n < MAX_SPRITES && nact < WIDE_PER_LINE; n++) {
        uint16_t scb3 = ng->vram[0x8200 + n];
        if (!(scb3 & 0x40)) { y = 0x200 - (scb3 >> 7); rows = scb3 & 0x3F; if (!rows) rows = wide_rows[n]; }
        if (rows && (rows > 0x20 || ((vpos - y) & 0x1FF) < rows * 16)) list[nact++] = (uint16_t)n;
    }
    list[nact] = 0;
}

static void render_list(int vpos, uint16_t *line, const uint16_t *list, int max_list, bool wide);

/* render the list of line vpos into the line buffer (runs at the end of line vpos-1) */
static void render_sprites(int vpos)
{
    render_list(vpos, sprbuf[vpos & 1], act_list[vpos & 3], MAX_PER_LINE, false);
    if (video_wide_margin > 0) render_list(vpos, widebuf[vpos & 1], wide_list[vpos & 3], WIDE_PER_LINE, true);
}

static void render_list(int vpos, uint16_t *line, const uint16_t *list, int max_list, bool wide)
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
                if (wide && !rows) rows = wide_rows[n];
                zoom_y = scb2 & 0xFF;
                x = scb4 >> 7;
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
/* the FIX tile of the first and of the last column in this line is a plain dark block: the game's own cover over
   the picture's first and last 8 pixels (games made for 304 columns). The wider view shows the stage under it. */
static bool wide_cover[2];

static bool fix_tile_plain(const uint8_t *td)
{
    int c = fix_pixel(td, 0, 0);
    if (!c) return false;
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) if (fix_pixel(td, x, y) != c) return false;
    return true;
}

/* ArcadeRecomp, the wider view: line vpos again with video_wide_margin columns more at each side, from the sprite
   line buffer (fb: the line of 320 as just made, taken as it is for the middle) */
static void wide_line(int vpos, const uint32_t *fb)
{
    int m = wide_m, w = SCREEN_W + 2 * m, at = m - wide_shift;     /* at: where the picture of 320 begins */
    uint32_t *out = &video_wide_fb[(vpos - FIRST_VIS_LINE) * w];
    const uint16_t *pal = ng->pal[ng->pal_bank];
    uint32_t back = color_lut[pal[0xFFF]];
    const uint16_t *line = widebuf[vpos & 1];
    bool on = ng->video_enable && (video_wide_live || video_wide_always);
    for (int i = 0; i < w; i++) {
        if (i == at) { i += SCREEN_W - 1; continue; }
        uint16_t p = on ? line[(i - at) & 0x1FF] : 0;
        uint32_t c = p ? color_lut[pal[p & 0xFFF]] : back;
        if (ng->shadow && ng->video_enable) c = (c >> 1 & 0x7F7F7F) | 0xFF000000u;
        out[i] = c;
    }
    memcpy(out + at, fb, SCREEN_W * sizeof *fb);
    for (int side = 0; side < 2; side++) {
        if (!wide_cover[side] || !on) continue;
        for (int i = 0; i < 8; i++) {
            int x = side ? SCREEN_W - 8 + i : i;
            uint32_t c = line[x] ? color_lut[pal[line[x] & 0xFFF]] : back;
            if (ng->shadow) c = (c >> 1 & 0x7F7F7F) | 0xFF000000u;
            out[at + x] = c;
        }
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
    wide_cover[0] = wide_cover[1] = false;
    if (!ng->video_enable) return;

    /* palette indexes first; colours at the end, at each pixel's time if the palette changed in this line */
    static uint16_t pix[SCREEN_W];
    const uint16_t *line = sprbuf[vpos & 1];
    for (int i = 0; i < SCREEN_W; i++) pix[i] = line[i] ? (line[i] & 0xFFF) : 0xFFF;

    if (!ng->fix_disable) {
        int row = (vpos >> 3) & 31, py = vpos & 7;
        /* cartridge with S data > 128 KiB: row/column banks (MAME neogeo_spr.cpp, BSD-3) */
        bool banked = ng->sys == SYS_AES && ng->fix_size > 0x20000 && cart_fix_banktype;
        int gbank[34] = { 0 };
        if (banked && cart_fix_banktype == 1) {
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
        uint32_t fmask = (ng->sys == SYS_AES && ng->fix_size ? ng->fix_size : 0x20000) - 1;
        /* the LSPC reads the map entry of column col during the line, for the left 4 pixels at line pixel
           9 + 8 col and again for the right 4 at 13 + 8 col (simulation: FIX map latch before each S-ROM fetch) */
        for (int half = 0; half < 320 / 4; half++) {
            int col = half >> 1;
            uint16_t e = vram_at((uint16_t)(0x7000 + col * 32 + row), 9 + 4 * half);
            uint32_t code = e & 0xFFF;
            if (banked) {
                if (cart_fix_banktype == 1) code += 0x1000 * (gbank[(row - 2) & 31] ^ 3);
                else if (cart_fix_banktype == 3) code += 0x3000;   /* no banking: the default bank */
                else code += 0x1000 * (((ng->vram[0x7500 + ((row - 1) & 31) + 32 * (col / 6)] >> (5 - (col % 6)) * 2) & 3) ^ 3);
            }
            const uint8_t *bf = hle_board_fix();   /* the BIOS's FIX ROM (its US screen) */
            const uint8_t *td = bf ? &bf[((e & 0xFFF) * 32) & 0x1FFFF] : &ng->fix[(code * 32) & fmask];
            uint16_t pb = (uint16_t)((e >> 12) << 4);
            if (video_wide_margin > 0 && (half == 0 || half == 78) && fix_tile_plain(td)) {
                uint32_t c = color_lut[pal[pb | fix_pixel(td, 0, 0)]];
                wide_cover[half ? 1 : 0] = (c & 0xF0F0F0) == 0;
            }
            for (int k = (half & 1) * 4; k < (half & 1) * 4 + 4; k++) {
                int c = fix_pixel(td, k, py);
                if (c) pix[col * 8 + k] = (uint16_t)(pb | c);
            }
        }
    }

    if (lspclog_pix && (long)ng->frame == lspclog_frame + lspclog_frames - 1) { int16_t v = (int16_t)vpos; fwrite(&v, 2, 1, lspclog_pix); fwrite(pix, 2, SCREEN_W, lspclog_pix); }
    if (nplog) for (int x = 0; x < SCREEN_W; x++) fb[x] = color_lut[pal_at(ng->pal_bank, pix[x], 14 + x)];
    else for (int x = 0; x < SCREEN_W; x++) fb[x] = color_lut[pal[pix[x]]];

    if (ng->shadow)
        for (int x = 0; x < SCREEN_W; x++) fb[x] = (fb[x] >> 1 & 0x7F7F7F) | 0xFF000000u;
}
