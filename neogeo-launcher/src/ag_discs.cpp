// SPDX-License-Identifier: GPL-3.0-only
#include "ag_discs.h"
#include "miniz.h"
#include <libchdr/chd.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <vector>

namespace ag::discs {
namespace fs = std::filesystem;
static std::string lower(std::string s) { for (auto &c : s) c = (char)tolower((unsigned char)c); return s; }
static std::string ending(const fs::path &p) { return lower(p.extension().u8string()); }
/* of a name as a ZIP or a list has it, with folders or without: "Folder/Game.ISO" -> ".iso", "Game.ISO" */
static std::string ending_of(const std::string &name)
{
    const size_t slash = name.find_last_of("/\\"), dot = name.rfind('.');
    return dot == name.npos || (slash != name.npos && dot < slash) ? "" : lower(name.substr(dot));
}
static std::string base_of(const std::string &name) { const size_t slash = name.find_last_of("/\\"); return slash == name.npos ? name : name.substr(slash + 1); }
static std::string folder_of(const std::string &name) { const size_t slash = name.find_last_of("/\\"); return slash == name.npos ? "" : name.substr(0, slash + 1); }

bool image_name(const std::string &file)
{
    static const std::set<std::string> kinds = { ".cue", ".gdi", ".ccd", ".iso", ".cso", ".chd", ".cdi" };
    return kinds.count(ending_of(file)) != 0;
}
bool track_name(const std::string &file)
{
    static const std::set<std::string> kinds = { ".bin", ".img", ".raw", ".sub", ".wav", ".flac", ".ogg", ".mp3" };
    return kinds.count(ending_of(file)) != 0;
}

/* One track of an image: where its first sector is, and how big a sector is as it is stored there. */
struct Track {
    std::string file;        /* "": in the CHD */
    uint64_t at = 0;         /* of its first sector: bytes into the file; in a CHD its number among the frames */
    uint32_t size = 2352;    /* 2352: the whole sector (2448: and what lies under it); 2336: without its first 16 bytes; 2048: only what the game put there */
    bool data = false;       /* not music */
    bool given = false;      /* its bytes are in memory (Image::mem), or are read out of a ZIP as far as needed (Image::start) */
};

/* The beginning of a file that lies packed in a ZIP: unpacked into memory as far as it is asked for, and no further
   than `most`. What decides which machine a disc is for lies in its first megabytes. */
struct Start {
    static constexpr uint64_t most = 64u << 20;
    mz_zip_archive z;
    mz_zip_reader_extract_iter_state *in = nullptr;
    std::vector<uint8_t> got;
    bool open = false, over = false;
    Start() { memset(&z, 0, sizeof z); }
    Start(const Start &) = delete;
    ~Start() { if (in) mz_zip_reader_extract_iter_free(in); if (open) mz_zip_reader_end(&z); }
    bool begin(const std::string &zip, unsigned index)
    {
        if (!mz_zip_reader_init_file(&z, zip.c_str(), 0)) return false;
        open = true;
        in = mz_zip_reader_extract_iter_new(&z, (mz_uint)index, 0);
        return in != nullptr;
    }
    bool reach(uint64_t end)
    {
        if (!in || end > most) return false;
        while (got.size() < end && !over) {
            const size_t have = got.size(), step = std::max<size_t>(1u << 20, (size_t)end - have);
            got.resize(have + step);
            const size_t n = mz_zip_reader_extract_iter_read(in, got.data() + have, step);
            got.resize(have + n);
            over = n < step;
        }
        return got.size() >= end;
    }
};

struct Image {
    std::vector<Track> tracks;
    chd_file *chd = nullptr;
    uint32_t frame = 2448;   /* bytes of one sector in the CHD: 2448 on a CD (the sector and what lies under it), 2048 on a DVD */
    std::vector<uint8_t> hunk;
    uint32_t hunk_at = ~0u;
    const uint8_t *mem = nullptr;   /* the bytes of the tracks that are "given": all there is of them ... */
    size_t mem_size = 0;
    Start *start = nullptr;         /* ... or read on out of a ZIP */
    ~Image() { if (chd) chd_close(chd); }
    bool open(const std::string &file);
    bool sector(const Track &t, uint32_t n, uint8_t *to);   /* the 2048 bytes of the game in sector n of this track */
    bool list_text(const std::string &text, const fs::path &folder);
    bool gdi_text(const std::string &text, const fs::path &folder);
private:
    bool juggler(const fs::path &file);
    bool packed(const std::string &file);
    bool stored(const Track &t, uint32_t n, uint8_t *raw);
};

static const uint8_t sync[12] = { 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0 };

/* what a list says (never long: one megabyte of it is more than enough) */
static std::string text_of(const fs::path &file)
{
    std::ifstream f(file, std::ios::binary);
    std::string s(1u << 20, 0);
    f.read(s.data(), (std::streamsize)s.size());
    s.resize((size_t)f.gcount());
    return s;
}

/* a track that is a file by itself: 2352 bytes a sector when it starts as whole sectors do, else 2048 */
static Track alone(const fs::path &file)
{
    Track t;
    t.file = file.u8string();
    t.data = true;
    uint8_t b[12] = {};
    std::ifstream f(file, std::ios::binary);
    f.read((char *)b, sizeof b);
    t.size = !memcmp(b, sync, sizeof sync) ? 2352 : 2048;
    return t;
}

/* a .cue: FILE "name" BINARY / TRACK 02 MODE1/2352 / INDEX 01 00:02:00 */
bool Image::list_text(const std::string &text, const fs::path &folder)
{
    std::istringstream f(text);
    std::string line, file;
    while (std::getline(f, line) && tracks.size() < 100) {
        size_t a = line.find_first_not_of(" \t\r\xef\xbb\xbf");
        if (a == line.npos) continue;
        const std::string word = lower(line.substr(a, line.find_first_of(" \t", a) - a));
        std::string rest = line.substr(std::min(line.size(), a + word.size()));
        while (!rest.empty() && strchr(" \t\r", rest.back())) rest.pop_back();
        rest.erase(0, rest.find_first_not_of(" \t"));
        if (word == "file") {
            const size_t q = rest.find('"'), z = rest.rfind('"');
            const std::string name = q != rest.npos && z > q ? rest.substr(q + 1, z - q - 1) : rest.substr(0, rest.rfind(' '));
            file = (folder / fs::u8path(name)).u8string();
        } else if (word == "track") {
            const std::string kind = lower(rest.substr(std::min(rest.size(), rest.find_first_of(" \t") + 1)));
            Track t;
            t.file = file;
            t.data = kind.rfind("mode", 0) == 0 || kind.rfind("cdi", 0) == 0;
            const size_t slash = kind.find('/');
            t.size = slash == kind.npos ? 2352 : (uint32_t)atoi(kind.c_str() + slash + 1);
            if (t.size != 2048 && t.size != 2336 && t.size != 2352 && t.size != 2448) t.size = 2352;
            tracks.push_back(t);
        } else if (word == "index" && !tracks.empty()) {
            int number = 0, m = 0, s = 0, fr = 0;
            if (sscanf(rest.c_str(), "%d %d:%d:%d", &number, &m, &s, &fr) == 4 && number == 1)
                tracks.back().at = (uint64_t)((m * 60 + s) * 75 + fr) * tracks.back().size;
        }
    }
    return !tracks.empty();
}

/* a .gdi (Dreamcast): the number of tracks, then for each: its number, where it starts, 4 for data, sector size, file, bytes to skip */
bool Image::gdi_text(const std::string &text, const fs::path &folder)
{
    std::istringstream f(text);
    std::string line;
    std::getline(f, line);
    while (std::getline(f, line) && tracks.size() < 100) {
        int number = 0, kind = 0, size = 0, used = 0;
        long start = 0;
        if (sscanf(line.c_str(), "%d %ld %d %d %n", &number, &start, &kind, &size, &used) < 4 || !used) continue;
        std::string name = line.substr((size_t)used);
        while (!name.empty() && strchr(" \t\r", name.back())) name.pop_back();
        long skip = 0;
        if (!name.empty() && name[0] == '"') {
            const size_t z = name.find('"', 1);
            if (z == name.npos) continue;
            skip = atol(name.c_str() + z + 1);
            name = name.substr(1, z - 1);
        } else {
            const size_t z = name.rfind(' ');
            if (z != name.npos) { skip = atol(name.c_str() + z + 1); name = name.substr(0, z); }
        }
        Track t;
        t.file = (folder / fs::u8path(name)).u8string();
        t.data = kind == 4;
        t.size = size == 2048 ? 2048 : 2352;
        t.at = (uint64_t)std::max(0L, skip);
        tracks.push_back(t);
    }
    return !tracks.empty();
}

/* a .cdi (DiscJuggler, the usual image of a Dreamcast game that players made): its tracks lie one after the other from
   the start of the file, and their list is at its end. The last eight bytes say which version of the format it is and
   where that list starts. (The places of the numbers in it: as cdirip and the engines that read these images have them.) */
bool Image::juggler(const fs::path &file)
{
    std::ifstream f(file, std::ios::binary | std::ios::ate);
    const uint64_t length = f ? (uint64_t)f.tellg() : 0;
    auto u32 = [&f](uint32_t &v) { uint8_t b[4]; if (!f.read((char *)b, 4)) return false; v = b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24; return true; };
    auto u16 = [&f](uint32_t &v) { uint8_t b[2]; if (!f.read((char *)b, 2)) return false; v = b[0] | b[1] << 8; return true; };
    auto skip = [&f](std::streamoff n) { return (bool)f.seekg(n, std::ios::cur); };
    const uint32_t second = 0x80000004u, last = 0x80000006u;   /* versions 2, 3 and 3.5 */
    uint32_t version = 0, where = 0, sessions = 0;
    if (length < 8 || !f.seekg((std::streamoff)(length - 8)) || !u32(version) || !u32(where) || !where || version < second || version > last) return false;
    const uint64_t start = version == last ? length - std::min<uint64_t>(length, where) : where;
    if (start >= length || !f.seekg((std::streamoff)start) || !u16(sessions) || sessions > 255) return false;
    uint64_t at = 0;   /* where the next track's sectors are */
    auto all_of_it = [&]() {   /* (false: the list breaks off; the tracks before that are right) */
        for (uint32_t s = 0; s < sessions; s++) {
            uint32_t count = 0;
            if (!u16(count) || count > 100) return false;
            for (uint32_t n = 0; n < count; n++) {
                static const uint8_t begins[10] = { 0, 0, 1, 0, 0, 0, 0xff, 0xff, 0xff, 0xff };
                static const uint32_t sizes[] = { 2048, 2336, 2352, 0, 2448 };
                uint32_t v = 0, gap = 0, sectors = 0, mode = 0, first = 0, all = 0, kind = 0;
                uint8_t mark[10], name = 0;
                if (!u32(v) || (v && !skip(8))) return false;
                for (int twice = 0; twice < 2; twice++) if (!f.read((char *)mark, sizeof mark) || memcmp(mark, begins, sizeof mark)) return false;
                if (!skip(4) || !f.read((char *)&name, 1) || !skip(name + 19) || !u32(v) || (v == 0x80000000u && !skip(8))) return false;
                if (!skip(2) || !u32(gap) || !u32(sectors) || !skip(6) || !u32(mode) || !skip(12) || !u32(first) || !u32(all) || !skip(16) || !u32(kind)) return false;
                if (kind > 4 || !sizes[kind] || mode > 2 || !skip(29)) return false;
                if (version != second) { if (!skip(5) || !u32(v) || (v == 0xffffffffu && !skip(78))) return false; }
                Track t;
                t.file = file.u8string();
                t.size = sizes[kind];
                t.data = mode != 0;
                t.at = at + (uint64_t)gap * t.size;
                if (t.at >= length) return false;
                tracks.push_back(t);
                at += (uint64_t)all * t.size;
            }
            if (!skip(version != second ? 13 : 12)) return false;
        }
        return true;
    };
    all_of_it();
    return !tracks.empty();
}

/* a .chd: its tracks one after the other, each filled up to a full four sectors (the words of its list are libchdr's:
   CDROM_TRACK_METADATA2_FORMAT and its two relatives, with a limit on how long a word may be) */
bool Image::packed(const std::string &file)
{
    if (chd_open(file.c_str(), CHD_OPEN_READ, nullptr, &chd) != CHDERR_NONE) { chd = nullptr; return false; }
    const chd_header *h = chd_get_header(chd);
    if (!h || !h->hunkbytes) return false;
    hunk.resize(h->hunkbytes);
    uint64_t at = 0;
    for (uint32_t i = 0; i < 100; i++) {
        char text[512] = {}, kind[64] = {}, sub[64] = {}, gap_kind[64] = {}, gap_sub[64] = {};
        int number = 0, frames = 0, pad = 0, gap = 0, after = 0;
        uint32_t length = 0, tag = 0;
        uint8_t flags = 0;
        if (chd_get_metadata(chd, GDROM_TRACK_METADATA_TAG, i, text, sizeof text - 1, &length, &tag, &flags) == CHDERR_NONE) {
            if (sscanf(text, "TRACK:%d TYPE:%63s SUBTYPE:%63s FRAMES:%d PAD:%d PREGAP:%d PGTYPE:%63s PGSUB:%63s POSTGAP:%d", &number, kind, sub, &frames, &pad, &gap, gap_kind, gap_sub, &after) < 4) break;
        } else if (chd_get_metadata(chd, CDROM_TRACK_METADATA2_TAG, i, text, sizeof text - 1, &length, &tag, &flags) == CHDERR_NONE) {
            if (sscanf(text, "TRACK:%d TYPE:%63s SUBTYPE:%63s FRAMES:%d PREGAP:%d PGTYPE:%63s PGSUB:%63s POSTGAP:%d", &number, kind, sub, &frames, &gap, gap_kind, gap_sub, &after) < 4) break;
        } else if (chd_get_metadata(chd, CDROM_TRACK_METADATA_TAG, i, text, sizeof text - 1, &length, &tag, &flags) == CHDERR_NONE) {
            if (sscanf(text, "TRACK:%d TYPE:%63s SUBTYPE:%63s FRAMES:%d", &number, kind, sub, &frames) < 4) break;
        } else break;
        Track t;
        const std::string k = kind;
        t.data = k != "AUDIO";
        t.size = k == "MODE1" || k == "MODE2_FORM1" ? 2048 : k == "MODE2" || k == "MODE2_FORM_MIX" ? 2336 : 2352;
        t.at = at + (gap_kind[0] == 'V' ? (uint64_t)std::max(0, gap) : 0);   /* (V: the gap in front of the track is stored too) */
        tracks.push_back(t);
        at += ((uint64_t)std::max(0, frames) + 3) / 4 * 4;
    }
    if (tracks.empty()) {   /* no list of tracks: a DVD (2048 bytes a sector), or one data track */
        Track t;
        t.data = true;
        if (h->hunkbytes % 2448) { frame = 2048; t.size = 2048; }
        tracks.push_back(t);
    }
    return true;
}

bool Image::open(const std::string &file)
{
    const fs::path p = fs::u8path(file);
    const std::string x = ending(p);
    if (x == ".cue") return list_text(text_of(p), p.parent_path());
    if (x == ".gdi") return gdi_text(text_of(p), p.parent_path());
    if (x == ".cdi") return juggler(p);
    if (x == ".chd") return packed(file);
    if (x == ".ccd") { fs::path img = p; img.replace_extension(".img"); Track t = alone(img); t.size = 2352; tracks.push_back(t); return true; }
    tracks.push_back(alone(p));
    return true;
}

/* sector n of the track, as it is stored (2352 bytes of it at most) */
bool Image::stored(const Track &t, uint32_t n, uint8_t *raw)
{
    const uint32_t take = std::min<uint32_t>(t.size, 2352);
    if (t.given) {
        const uint64_t at = t.at + (uint64_t)n * t.size;
        if (start && !start->reach(at + take)) return false;
        const uint8_t *from = start ? start->got.data() : mem;
        const uint64_t all = start ? start->got.size() : mem_size;
        if (!from || at + take > all) return false;
        memcpy(raw, from + at, take);
        return true;
    }
    if (t.file.empty()) {
        if (!chd) return false;
        const uint64_t at = (t.at + n) * frame;
        const uint32_t in = (uint32_t)(at / hunk.size()), from = (uint32_t)(at % hunk.size());
        if (in != hunk_at) { if (chd_read(chd, in, hunk.data()) != CHDERR_NONE) { hunk_at = ~0u; return false; } hunk_at = in; }
        if (from + take > hunk.size()) return false;   /* (a sector never lies across two hunks) */
        memcpy(raw, hunk.data() + from, take);
        return true;
    }
    std::ifstream f(fs::u8path(t.file), std::ios::binary);
    return f.seekg((std::streamoff)(t.at + (uint64_t)n * t.size)) && f.read((char *)raw, take);
}
bool Image::sector(const Track &t, uint32_t n, uint8_t *to)
{
    uint8_t raw[2352] = {};
    if (!stored(t, n, raw)) return false;
    /* a whole sector starts with twelve bytes that are always the same, then says which kind it is: the game's bytes are
       16 or 24 in. One stored without its start has them 8 in. One of 2048 bytes is the game's bytes only. */
    const size_t in = t.size >= 2352 && !memcmp(raw, sync, sizeof sync) ? (raw[15] == 2 ? 24 : 16) : t.size == 2336 ? 8 : 0;
    memcpy(to, raw + in, 2048);
    return true;
}

static uint32_t number(const uint8_t *b) { return b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24; }

/* a PlayStation disc: the second machine's games are started by a line "BOOT2 = ..." in SYSTEM.CNF, the first one's by
   "BOOT = ...". Where that file cannot be read (it lies further in than was unpacked), the size says it: the first
   machine's discs are CDs, and what is bigger than a CD is a DVD of the second. */
static std::string playstation(Image &im, const Track &t, const uint8_t *volume)
{
    const uint32_t folder = number(volume + 156 + 2), bytes = number(volume + 156 + 10);
    const char *unread = (uint64_t)number(volume + 80) * 2048 > (900ull << 20) ? "ps2" : "ps1";
    uint8_t b[2048];
    for (uint32_t s = 0; s < std::min<uint32_t>((bytes + 2047) / 2048, 16); s++) {
        if (!im.sector(t, folder + s, b)) return unread;
        for (size_t at = 0; at + 34 <= sizeof b && b[at];) {
            const size_t length = b[at], name = b[at + 32];
            if (at + length > sizeof b || 33 + name > length) break;
            if (name >= 10 && !memcmp(b + at + 33, "SYSTEM.CNF", 10)) {
                uint8_t text[2049] = {};
                if (!im.sector(t, number(b + at + 2), text)) return unread;
                return strstr((const char *)text, "BOOT2") ? "ps2" : "ps1";
            }
            at += length;
        }
    }
    return "ps1";   /* (some of the first machine's games have no such file: they start PSX.EXE) */
}

/* the names in the disc's first folder, in capitals and without the ";1" behind them */
static std::set<std::string> first_folder(Image &im, const Track &t, const uint8_t *volume)
{
    std::set<std::string> names;
    const uint32_t folder = number(volume + 156 + 2), bytes = number(volume + 156 + 10);
    uint8_t b[2048];
    for (uint32_t s = 0; s < std::min<uint32_t>((bytes + 2047) / 2048, 16); s++) {
        if (!im.sector(t, folder + s, b)) break;
        for (size_t at = 0; at + 34 <= sizeof b && b[at];) {
            const size_t length = b[at], name = b[at + 32];
            if (at + length > sizeof b || 33 + name > length) break;
            std::string n((const char *)b + at + 33, name);
            if (const size_t end = n.find(';'); end != n.npos) n.erase(end);
            for (auto &c : n) c = (char)toupper((unsigned char)c);
            if (n.size() > 1 || (n.size() == 1 && (unsigned char)n[0] > 1)) names.insert(n);   /* (not the folder itself and the one above) */
            at += length;
        }
    }
    return names;
}

/* a name as a disc has it: letters with spaces behind and often many between */
static std::string words(const uint8_t *b, size_t n)
{
    std::string s;
    for (size_t i = 0; i < n; i++) {
        const char c = b[i] >= 32 && b[i] < 127 ? (char)b[i] : ' ';
        if (c != ' ' || (!s.empty() && s.back() != ' ')) s += c;
    }
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
}
static uint32_t sum(const uint8_t *b, size_t n, uint32_t h) { for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u; return h; }

/* a PSP disc packed as the PSP's own tools pack it (.cso): "CISO", then how long this start is, how long the disc is,
   and 2048 for the size of a sector. (A GameCube disc packed as a .ciso starts with the same four letters and has other
   numbers there.) */
static bool psp_packed(const uint8_t *b, size_t n)
{
    if (n < 24 || memcmp(b, "CISO", 4) || number(b + 16) != 2048) return false;
    const uint64_t all = number(b + 8) | (uint64_t)number(b + 12) << 32;
    return all && all % 2048 == 0;
}

/* what the image is: its tracks are known, their sectors can be read */
static Disc tell(Image &im)
{
    Disc d;
    const Track *of = nullptr;
    uint8_t first[2048], b[2048];
    for (const auto &t : im.tracks) {
        if (!t.data) continue;
        if (!of) of = &t;
        /* a Dreamcast disc has its start in the first track of its outer part, or of its last session: not in the first of all */
        if (im.sector(t, 0, first) && !memcmp(first, "SEGA SEGAKATANA ", 16)) { d.machine = "dc"; d.name = words(first + 0x80, 128); of = &t; break; }
    }
    if (!of) return d;
    const bool start = im.sector(*of, 0, first);
    if (d.machine.empty() && start) {
        if (!memcmp(first, "SEGA SEGASATURN ", 16)) { d.machine = "saturn"; d.name = words(first + 0x60, 112); }
        for (const char *name : { "SEGADISCSYSTEM  ", "SEGABOOTDISC    ", "SEGADISC        ", "SEGADATADISC    " })
            if (!memcmp(first, name, 16)) { d.machine = "segacd"; d.name = words(first + 0x150, 48); if (d.name.empty()) d.name = words(first + 0x120, 48); }
    }
    if (d.machine.empty() && im.sector(*of, 1, b) && !memcmp(b + 0x20, "PC Engine CD-ROM SYSTEM", 23)) { d.machine = "pcecd"; d.name = words(b + 0x6a, 16); }
    const bool volume = im.sector(*of, 16, b);
    if (d.machine.empty() && volume && !memcmp(b, "\1CD001", 6) && !memcmp(b + 8, "PLAYSTATION", 11)) d.machine = playstation(im, *of, b);
    /* none of the machines of ag_machines.h: one of these others, by the same kind of signs */
    if (d.machine.empty() && start) {
        auto big = [&](size_t at) { return (uint32_t)first[at] << 24 | first[at + 1] << 16 | first[at + 2] << 8 | first[at + 3]; };
        if (big(0x1c) == 0xc2339f3du) d.other = "gc";
        else if (big(0x18) == 0x5d1c9ea3u) d.other = "wii";
        else if (!memcmp(first, "\x01\x5a\x5a\x5a\x5a\x5a\x01", 7)) d.other = "3do";
    }
    if (d.machine.empty() && d.other.empty() && volume && !memcmp(b + 1, "CD-I ", 5)) d.other = "cdi";
    if (d.machine.empty() && d.other.empty() && volume && !memcmp(b, "\1CD001", 6)) {
        const std::set<std::string> names = first_folder(im, *of, b);
        auto has = [&](const char *n) { return names.count(n) != 0; };
        if (!memcmp(b + 8, "PSP GAME", 8) || has("PSP_GAME") || has("UMD_DATA.BIN")) d.other = "psp";
        else if (has("IPL.TXT")) d.other = "neocd";   /* (what a Neo Geo CD starts with) */
        else if (has("PS3_GAME") || has("PS3_DISC.SFB")) d.other = "ps3";
        else if (has("VIDEO_TS")) d.other = "film";
        else if (has("AUTORUN.INF") || std::any_of(names.begin(), names.end(), [](const std::string &n) { return n.size() > 4 && !n.compare(n.size() - 4, 4, ".EXE"); })) d.other = "pc";
        if (!d.other.empty()) d.name = words(b + 40, 32);
    }
    uint8_t later[2048];
    if (d.machine.empty() && d.other.empty() && im.sector(*of, 32, later) && !memcmp(later, "MICROSOFT*XBOX*MEDIA", 20)) d.other = "xbox";
    if (d.machine.empty() && d.other.empty()) return d;
    if (!start) memset(first, 0, sizeof first);
    d.mark = sum(first, sizeof first, 2166136261u);
    if (volume) d.mark = sum(b, sizeof b, d.mark);
    return d;
}

Disc read(const std::string &file)
{
    try {
        Disc d;
        const std::string x = ending(fs::u8path(file));
        if (x == ".cso" || x == ".iso" || x == ".ciso") {
            uint8_t b[24] = {};
            std::ifstream f(fs::u8path(file), std::ios::binary);
            f.read((char *)b, sizeof b);
            if (psp_packed(b, (size_t)f.gcount())) { d.other = "psp"; return d; }
        }
        Image im;
        if (!im.open(file)) return d;
        return tell(im);
    } catch (...) { return {}; }   /* (a name in a list that is no text at all) */
}

Disc read(const uint8_t *start, size_t bytes)
{
    Disc d;
    if (!start || bytes < 2048) return d;
    if (psp_packed(start, bytes)) { d.other = "psp"; return d; }
    Image im;
    im.mem = start;
    im.mem_size = bytes;
    Track t;
    t.given = t.data = true;
    t.size = !memcmp(start, sync, sizeof sync) ? 2352 : 2048;
    im.tracks.push_back(t);
    return tell(im);
}

std::string called(const Disc &d)
{
    static const std::pair<const char *, const char *> all[] = {
        { "ps1", "a PlayStation game" }, { "ps2", "a PlayStation 2 game" }, { "saturn", "a Saturn game" }, { "segacd", "a Sega CD game" },
        { "pcecd", "a PC Engine CD game" }, { "dc", "a Dreamcast game" }, { "neocd", "a Neo Geo CD game" }, { "psp", "a PSP game" },
        { "gc", "a GameCube game" }, { "wii", "a Wii game" }, { "ps3", "a PlayStation 3 game" }, { "xbox", "an Xbox game" },
        { "3do", "a 3DO game" }, { "cdi", "a CD-i disc" }, { "film", "a film on DVD, not a game" }, { "pc", "a disc for a Windows PC, not for a console" } };
    const std::string &is = d.machine.empty() ? d.other : d.machine;
    for (const auto &a : all) if (is == a.first) return a.second;
    return "";
}

std::vector<std::string> files_of(const std::string &image)
{
    std::vector<std::string> all = { image };
    try {
        const fs::path p = fs::u8path(image);
        const std::string x = ending(p);
        std::error_code e;
        auto also = [&](const fs::path &f) {
            const std::string name = f.generic_u8string();
            if (fs::is_regular_file(f, e) && std::find(all.begin(), all.end(), name) == all.end()) all.push_back(name);
        };
        if (x == ".ccd") { for (const char *of : { ".img", ".sub" }) { fs::path t = p; also(t.replace_extension(of)); } }
        else if (x == ".cue" || x == ".gdi") { Image im; if (im.open(image)) for (const auto &t : im.tracks) if (!t.file.empty()) also(fs::u8path(t.file)); }
    } catch (...) {}
    return all;
}

/* The disc in a ZIP: its list (.cue .gdi .ccd) when it has one, else its biggest single file. The tracks of a list are
   the files beside it in the ZIP that it names. A ZIP with a cartridge in it too (.neo) is the cartridge's. */
Packed in_zip(const std::string &zip)
{
    Packed p;
    try {
        struct Entry { std::string name, base, x; uint64_t bytes = 0; unsigned index = 0; };
        std::vector<Entry> all;
        bool cartridge = false;
        std::string text;   /* of its list */
        const Entry *image = nullptr;
        {
            mz_zip_archive z;
            memset(&z, 0, sizeof z);
            if (!mz_zip_reader_init_file(&z, zip.c_str(), 0)) return p;
            for (mz_uint i = 0; i < mz_zip_reader_get_num_files(&z) && i < 20000; i++) {
                mz_zip_archive_file_stat s;
                if (!mz_zip_reader_file_stat(&z, i, &s) || s.m_is_directory) continue;
                Entry e;
                e.name = s.m_filename;
                e.base = lower(base_of(e.name));
                e.x = ending_of(e.name);
                e.bytes = s.m_uncomp_size;
                e.index = i;
                cartridge |= e.x == ".neo";
                if (image_name(e.name) || track_name(e.name)) all.push_back(e);
            }
            if (!cartridge) {
                for (const char *list : { ".cue", ".gdi", ".ccd" }) for (const auto &e : all) if (!image && e.x == list) image = &e;
                if (!image) for (const auto &e : all) if (image_name(e.name) && (!image || e.bytes > image->bytes)) image = &e;
                if (image && (image->x == ".cue" || image->x == ".gdi") && image->bytes <= (1u << 20)) {
                    size_t n = 0;
                    if (void *t = mz_zip_reader_extract_to_heap(&z, image->index, &n, 0)) { text.assign((const char *)t, n); mz_free(t); }
                }
            }
            mz_zip_reader_end(&z);
        }
        if (!image) return p;
        auto beside = [&](const std::string &base) -> const Entry * {   /* the file of that name in the list's own folder of the ZIP */
            for (const auto &e : all) if (e.base == base && lower(folder_of(e.name)) == lower(folder_of(image->name))) return &e;
            return nullptr;
        };
        auto take = [&](const Entry *e) {
            if (!e || std::find(p.at.begin(), p.at.end(), e->index) != p.at.end()) return;
            p.files.push_back(e->name);
            p.at.push_back(e->index);
            p.bytes += e->bytes;
        };
        p.image = image->name;
        take(image);
        Image im;
        Start start;
        const Entry *from = nullptr;   /* the file whose beginning says what the disc is */
        if (image->x == ".iso" || image->x == ".cso") from = image;
        else if (image->x == ".ccd") {
            const std::string stem = image->base.substr(0, image->base.size() - 4);
            from = beside(stem + ".img");
            take(from);
            take(beside(stem + ".sub"));
            if (from) { Track t; t.given = t.data = true; im.tracks.push_back(t); }
        } else if (image->x == ".cue" || image->x == ".gdi") {
            if (image->x == ".cue" ? im.list_text(text, fs::path()) : im.gdi_text(text, fs::path())) {
                /* a Dreamcast's game starts in the third track of its list; any other disc in its first track that is not music */
                const Track *of = nullptr;
                if (image->x == ".gdi" && im.tracks.size() >= 3 && im.tracks[2].data) of = &im.tracks[2];
                for (const auto &t : im.tracks) if (!of && t.data) of = &t;
                for (const auto &t : im.tracks) take(beside(lower(base_of(t.file))));
                from = of ? beside(lower(base_of(of->file))) : nullptr;
                for (auto &t : im.tracks) {
                    if (from && beside(lower(base_of(t.file))) == from) t.given = true;
                    else t.file = zip + "|" + t.file;   /* (not to be read: no file is called so) */
                }
            }
        }
        if (!from || !start.begin(zip, from->index)) return p;
        if (image->x == ".iso" || image->x == ".cso") {
            if (start.reach(24) && psp_packed(start.got.data(), start.got.size())) { p.disc.other = "psp"; return p; }
            Track t;
            t.given = t.data = true;
            t.size = start.reach(sizeof sync) && !memcmp(start.got.data(), sync, sizeof sync) ? 2352 : 2048;
            im.tracks.push_back(t);
        }
        im.start = &start;
        p.disc = tell(im);
    } catch (...) { p.disc = {}; }
    return p;
}

bool unpack(const std::string &zip, const Packed &p, const std::string &to, const std::function<bool()> &stop)
{
    if (p.files.empty() || p.files.size() != p.at.size()) return false;
    mz_zip_archive z;
    memset(&z, 0, sizeof z);
    if (!mz_zip_reader_init_file(&z, zip.c_str(), 0)) return false;
    std::error_code e;
    std::vector<fs::path> made;
    std::vector<uint8_t> b(1u << 20);
    bool ok = true;
    try {
        fs::create_directories(fs::u8path(to), e);
        for (size_t i = 0; ok && i < p.files.size(); i++) {
            mz_zip_archive_file_stat s;
            if (!mz_zip_reader_file_stat(&z, (mz_uint)p.at[i], &s)) { ok = false; break; }
            const fs::path file = fs::u8path(to) / fs::u8path(base_of(p.files[i]));
            made.push_back(file);
            std::ofstream o(file, std::ios::binary | std::ios::trunc);
            auto *in = mz_zip_reader_extract_iter_new(&z, (mz_uint)p.at[i], 0);
            uint64_t all = 0;
            ok = o && in;
            while (ok) {
                const size_t n = mz_zip_reader_extract_iter_read(in, b.data(), b.size());
                if (!n) break;
                all += n;
                ok = (bool)o.write((const char *)b.data(), (std::streamsize)n) && !(stop && stop());
            }
            if (in && !mz_zip_reader_extract_iter_free(in)) ok = false;   /* (false too when its checksum is not as the ZIP says) */
            o.close();
            ok = ok && !o.fail() && all == s.m_uncomp_size;
        }
    } catch (...) { ok = false; }
    mz_zip_reader_end(&z);
    if (!ok) for (const auto &f : made) fs::remove(f, e);
    return ok;
}

/* the files that the lists of a folder name as their tracks: read once for each folder as it is now */
bool part(const std::string &file)
{
    const fs::path p = fs::u8path(file);
    static const std::set<std::string> kinds = { ".bin", ".img", ".raw", ".iso", ".sub", ".wav", ".flac", ".ogg", ".mp3" };
    if (!kinds.count(ending(p))) return false;
    const fs::path folder = p.parent_path().empty() ? fs::path(".") : p.parent_path();
    struct Folder { fs::file_time_type at; std::set<std::string> tracks; };
    static std::mutex lock;
    static std::map<std::string, Folder> known;
    const std::lock_guard<std::mutex> hold(lock);
    std::error_code e;
    const auto at = fs::last_write_time(folder, e);
    if (e) return false;
    auto it = known.find(folder.u8string());
    if (it == known.end() || it->second.at != at) {
        Folder f;
        f.at = at;
        int lists = 0;
        for (const auto &o : fs::directory_iterator(folder, e)) {
            const std::string x = ending(o.path());
            if (x == ".ccd") { for (const char *of : { ".img", ".sub" }) { fs::path t = o.path().filename(); f.tracks.insert(lower(t.replace_extension(of).u8string())); } continue; }
            if ((x != ".cue" && x != ".gdi") || ++lists > 2000) continue;
            try {
                Image im;
                if (im.open(o.path().u8string())) for (const auto &t : im.tracks) f.tracks.insert(lower(fs::u8path(t.file).filename().u8string()));
            } catch (...) {}
        }
        if (known.size() > 64) known.clear();
        it = known.insert_or_assign(folder.u8string(), std::move(f)).first;
    }
    return it->second.tracks.count(lower(p.filename().u8string())) != 0;
}
}
