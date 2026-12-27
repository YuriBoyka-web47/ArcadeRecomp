// SPDX-License-Identifier: GPL-3.0-only
#include "ag_engines.h"
#include "ag_adventures.h"
#include "ag_bios.h"
#include "ag_discs.h"
#include "ag_machines.h"
#include "ag_paths.h"
#include "miniz.h"
#include <libchdr/chd.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <unordered_map>

namespace ag::engines {
namespace fs = std::filesystem;
const std::vector<Engine> all = {
    { "mame", "MAME", "mame.exe" },
    { "dolphin", "Dolphin", "Dolphin.exe" },
    { "n64", "RMG", "RMG.exe" },
    { "nds", "melonDS", "melonDS.exe" },
    /* (these are machines of ag_machines.h as well: their names, their covers and their places in the library are there) */
    { "dc", "Flycast", "flycast.exe" },
    { "ps2", "PCSX2", "pcsx2-qt.exe" },
    { "scummvm", "ScummVM", "scummvm.exe" },
    { "msx", "openMSX", "openmsx.exe" },
};
const Engine *find(const std::string &id)
{
    for (const auto &e : all) if (id == e.id) return &e;
    return nullptr;
}
static std::string root() { return paths::data() + "/engines"; }   /* what they save */
std::string folder(const Engine &e) { return paths::package() + "/engines/" + e.id; }
static bool there(const std::string &p) { std::error_code x; return fs::exists(fs::u8path(p), x); }
static std::string list_file(const Engine &e) { return folder(e) + "/arcade-games.tsv"; }
bool installed(const Engine &e) { return there(folder(e) + "/" + e.program) && (strcmp(e.id, "mame") || there(list_file(e))); }

static std::string core(const machines::Machine &m) { return paths::package() + "/cores/" + m.file; }
bool ready(const std::string &id) { const auto *e = find(id); const auto *m = machines::find(id); return e ? installed(*e) : m && there(core(*m)); }
std::string name(const std::string &id) { const auto *e = find(id); const auto *m = machines::find(id); return e ? e->name : m ? m->engine : id; }
static std::string home(const std::string &id) { return root() + "/" + id + "-saves"; }
std::string log(const std::string &id) { std::error_code x; fs::create_directories(fs::u8path(home(id)), x); return home(id) + "/last game.log"; }
/* the newest file of a folder whose name ends so; "": none */
static std::string newest(const std::string &dir, const std::string &ending)
{
    std::error_code x;
    std::string best;
    fs::file_time_type at{};
    for (const auto &p : fs::directory_iterator(fs::u8path(dir), x)) {
        const std::string n = p.path().filename().u8string();
        if (n.size() <= ending.size() || n.compare(n.size() - ending.size(), ending.size(), ending)) continue;
        std::error_code y;
        const auto t = p.last_write_time(y);
        if (best.empty() || t > at) { best = p.path().u8string(); at = t; }
    }
    return best;
}
static std::string ps2_state(const std::string &set);
static std::string msx_name(const std::string &set);
bool kept(const std::string &id, const std::string &set)
{
    if (id == "msx") return there(home(id) + "/savestates/" + msx_name(set) + ".resume.oms");   /* (what openMSX saves when the game is closed) */
    if (id == "dc") return !newest(home(id) + "/states/" + set, ".state").empty();   /* (what Flycast saves when the game is closed) */
    if (id == "ps2") return !ps2_state(set).empty();                                 /* (and PCSX2) */
    if (id == "scummvm") return adventures::kept(set);                               /* (ScummVM saves by itself once a minute) */
    return id == "mame" ? there(home(id) + "/states/" + set + "/auto.sta") : !find(id) && machines::find(id) && there(home(id) + "/" + set + "/auto.state");
}

/* ---- MAME's own list, made short by scripts/mame_list.py when the package is made: one line for each arcade game ----
   set, title, year, maker, players, state, the set whose files it also uses, the checksums of its own files and of those,
   and 1 when MAME can save the game where it is */
struct Set { std::string title, year, maker, also; int players = 0; bool weak = false, keeps = false; std::vector<uint32_t> own, others; };
static std::mutex g_list_lock;
static std::unordered_map<std::string, Set> g_sets;
static std::unordered_multimap<uint32_t, const std::pair<const std::string, Set> *> g_by_crc;
static bool load_list()   /* (g_list_lock held) */
{
    if (!g_sets.empty()) return true;
    const auto *e = find("mame");
    if (!installed(*e)) return false;
    std::ifstream in(fs::u8path(list_file(*e)));
    std::string line;
    auto crcs = [](const std::string &s, std::vector<uint32_t> &to) {
        for (const char *c = s.c_str(); *c;) { char *end; to.push_back((uint32_t)strtoul(c, &end, 16)); if (end == c) { to.pop_back(); break; } c = *end ? end + 1 : end; }
    };
    while (std::getline(in, line)) {
        std::vector<std::string> f(1);
        for (char c : line) { if (c == '\t') f.emplace_back(); else if (c != '\r') f.back() += c; }
        if (f.size() != 10) continue;
        Set s;
        s.title = f[1]; s.year = f[2]; s.maker = f[3]; s.players = atoi(f[4].c_str()); s.weak = f[5] == "preliminary"; s.also = f[6];
        crcs(f[7], s.own); crcs(f[8], s.others); s.keeps = f[9] == "1";
        g_sets.emplace(f[0], std::move(s));
    }
    for (const auto &s : g_sets) for (const uint32_t c : s.second.own) g_by_crc.emplace(c, &s);
    return !g_sets.empty();
}
static std::set<uint32_t> checksums(const std::string &zip)
{
    std::set<uint32_t> r;
    mz_zip_archive z;
    memset(&z, 0, sizeof z);
    if (!mz_zip_reader_init_file(&z, zip.c_str(), 0)) return r;
    for (mz_uint i = 0; i < mz_zip_reader_get_num_files(&z); i++) {
        mz_zip_archive_file_stat s;
        if (mz_zip_reader_file_stat(&z, i, &s) && !s.m_is_directory) r.insert(s.m_crc32);
    }
    mz_zip_reader_end(&z);
    return r;
}
static std::string lower(std::string s) { for (auto &c : s) c = (char)tolower((unsigned char)c); return s; }
bool arcade(const std::string &zip, Match &m)
{
    const std::lock_guard<std::mutex> lock(g_list_lock);
    if (!load_list()) return false;
    const auto has = checksums(zip);
    if (has.empty()) return false;
    /* how much of each set is in the ZIP: all of its own files first, then the ZIP's name, then the most files.
       (The name alone does not say it: a ZIP called as the main set is may hold the whole of another version, its two
       own files and the main set's. It is that version then, not a main set with parts missing.) */
    std::map<const std::pair<const std::string, Set> *, int> found;
    for (const uint32_t c : has) for (auto [a, b] = g_by_crc.equal_range(c); a != b; ++a) found[a->second]++;
    const std::string called = lower(fs::u8path(zip).stem().u8string());
    const std::pair<const std::string, Set> *best = nullptr;
    double most = 0;
    for (const auto &[s, n] : found) {
        const auto &own = s->second.own;
        const std::set<uint32_t> need(own.begin(), own.end());
        const double part = (double)n / (double)need.size();
        if (part < 0.5) continue;
        const double score = (part >= 1 ? 5000 : part * 100) + n + (s->first == called ? 2000 : 0) + (s->second.also.empty() ? 0.5 : 0);
        if (score > most) { most = score; best = s; }
    }
    if (!best) return false;
    const Set &s = best->second;
    m = {};
    m.engine = "mame"; m.set = best->first; m.title = s.title; m.year = s.year; m.maker = s.maker; m.players = s.players; m.weak = s.weak;
    auto lacks = [](const std::vector<uint32_t> &want, const std::set<uint32_t> &in) { for (uint32_t c : want) if (!in.count(c)) return true; return false; };
    if (lacks(s.own, has)) m.need = "whole " + best->first + ".zip (parts are missing in this one)";
    else if (lacks(s.others, has)) {   /* the rest is in the main set's ZIP, beside this one */
        auto more = has;
        for (std::string up = s.also; !up.empty();) {
            const auto part = checksums((fs::u8path(zip).parent_path() / fs::u8path(up + ".zip")).u8string());
            more.insert(part.begin(), part.end());
            const auto it = g_sets.find(up);
            up = it == g_sets.end() ? "" : it->second.also;
        }
        if (lacks(s.others, more)) m.need = s.also + ".zip";
    }
    return true;
}

std::string save_keys(const std::string &id, const std::string &set)
{
    if (id == "scummvm") return "Ctrl+F5: ScummVM's menu";   /* (its games save through a menu: their own, or ScummVM's for all of them) */
    if (id == "msx") return "F5 and F9. The MSX's own F5 key is F6";
    return id == "dolphin" || id == "nds" ? "SHIFT+F1 AND F1" : can_save(id, set) ? "F5 AND F9" : "MAME CANNOT SAVE THIS GAME";
}
static std::string windows(std::string p);
std::vector<std::string> environment(const std::string &id)
{
    if (id == "scummvm") return adventures::environment();
    /* openMSX keeps what it saves and its settings where these two say: without them, in the player's own documents */
    if (id == "msx") return { "OPENMSX_HOME=" + windows(home(id)), "OPENMSX_USER_DATA=" + windows(home(id) + "/share") };
    return {};
}
bool can_save(const std::string &id, const std::string &set)
{
    if (id != "mame") return true;
    const std::lock_guard<std::mutex> lock(g_list_lock);
    const auto s = load_list() ? g_sets.find(set) : g_sets.end();
    return s != g_sets.end() && s->second.keeps;
}
bool nintendo_disc(const std::string &file, Match &m)
{
    std::ifstream f(fs::u8path(file), std::ios::binary);
    uint8_t b[0x8100] = {};
    f.read((char *)b, sizeof b);
    const std::streamsize n = f.gcount();
    auto big = [&](size_t at) { return (uint32_t)b[at] << 24 | b[at + 1] << 16 | b[at + 2] << 8 | b[at + 3]; };
    if (lower(fs::u8path(file).extension().u8string()) == ".dol") {   /* a program without a disc, as players make them */
        if (n < 0x100 || big(0) < 0x100 || big(0) >= 0x1000 || big(0x48) >> 28 != 8 || big(0xe0) >> 28 != 8) return false;
        m = {};
        m.engine = "dolphin";
        m.title = fs::u8path(file).stem().u8string();
        std::replace(m.title.begin(), m.title.end(), '_', ' ');
        for (const char c : m.title) if (isalnum((unsigned char)c)) m.set += (char)tolower((unsigned char)c);
        m.maker = "Wii and GameCube";
        return !m.set.empty();
    }
    size_t at = 0;                                          /* the disc's own header */
    if (n >= 0x100 && (!memcmp(b, "RVZ\1", 4) || !memcmp(b, "WIA\1", 4))) at = 0x58;
    else if (n >= 0x300 && !memcmp(b, "WBFS", 4)) at = (size_t)1 << b[8];   /* one sector in */
    else if (n >= 0x8100 && !memcmp(b, "CISO", 4)) at = 0x8000;
    if (at + 0x80 > (size_t)n) return false;
    const bool wii = big(at + 0x18) == 0x5d1c9ea3, cube = big(at + 0x1c) == 0xc2339f3d;
    if (!wii && !cube) return false;
    m = {};
    m.engine = "dolphin";
    for (int i = 0; i < 6; i++) if (isalnum(b[at + i])) m.set += (char)b[at + i];
    for (int i = 0; i < 0x40 && b[at + 0x20 + i]; i++) if (b[at + 0x20 + i] >= 32 && b[at + 0x20 + i] < 127) m.title += (char)b[at + 0x20 + i];
    while (!m.title.empty() && m.title.back() == ' ') m.title.pop_back();
    if (m.title.empty()) m.title = fs::u8path(file).stem().u8string();
    m.maker = wii ? "Wii" : "GameCube";
    return !m.set.empty();
}

/* "PLAYSTATION" is the system's name in the disc's own first page (sector 16) */
static bool is_playstation(const uint8_t *page) { return !memcmp(page, "\1CD001", 6) && !memcmp(page + 8, "PLAYSTATION", 11); }
static bool playstation_track(const std::string &file)
{
    std::ifstream f(fs::u8path(file), std::ios::binary);
    uint8_t b[64];
    for (const long at : { 16 * 2352L + 24, 16 * 2048L, 16 * 2352L + 16, 16 * 2448L + 24 }) {
        f.clear();
        if (f.seekg(at) && f.read((char *)b, sizeof b) && is_playstation(b)) return true;
    }
    return false;
}
bool playstation_disc(const std::string &file, Match &m)
{
    const fs::path p = fs::u8path(file);
    const std::string x = lower(p.extension().u8string());
    bool is = false;
    if (x == ".cue") {
        std::ifstream f(p);
        std::string line;
        while (!is && std::getline(f, line)) {
            const size_t a = line.find("FILE"), b = line.find('"'), c = line.rfind('"');
            if (a == std::string::npos) continue;
            std::string of = b != std::string::npos && c > b ? line.substr(b + 1, c - b - 1) : line.substr(a + 5, line.rfind(' ') - a - 5);
            is = playstation_track((p.parent_path() / fs::u8path(of)).u8string());
            break;   /* (the first track) */
        }
    } else if (x == ".chd") {
        chd_file *chd = nullptr;
        if (chd_open(file.c_str(), CHD_OPEN_READ, nullptr, &chd) == CHDERR_NONE) {
            const chd_header *h = chd_get_header(chd);
            const uint32_t at = 16 * 2448;
            if (h && h->hunkbytes >= 2448 && h->hunkbytes % 2448 == 0) {
                std::vector<uint8_t> hunk(h->hunkbytes);
                if (chd_read(chd, at / h->hunkbytes, hunk.data()) == CHDERR_NONE) {
                    const uint8_t *s = hunk.data() + at % h->hunkbytes;
                    is = is_playstation(s + 24) || is_playstation(s + 16) || is_playstation(s);
                }
            }
            chd_close(chd);
        }
    } else if (x == ".pbp") {   /* (a PSP file: a PlayStation game when its last part is a PlayStation disc) */
        std::ifstream f(p, std::ios::binary);
        uint8_t b[40] = {};
        char part[12] = {};
        f.read((char *)b, sizeof b);
        if (!memcmp(b, "\0PBP", 4) && f.seekg(b[36] | b[37] << 8 | b[38] << 16 | (uint32_t)b[39] << 24) && f.read(part, sizeof part - 1))
            is = !memcmp(part, "PSISOIMG", 8) || !memcmp(part, "PSTITLEIMG", 10);
    } else {
        if (discs::part(file) || (x != ".iso" && there(fs::path(p).replace_extension(".cue").u8string()))) return false;   /* (its .cue is the game) */
        is = playstation_track(file);
    }
    if (!is || discs::machine(file) == "ps2") return false;   /* (the second PlayStation's discs start the same way) */
    m = {};
    m.engine = "ps1";
    m.title = m.cover = p.stem().u8string();
    std::replace(m.title.begin(), m.title.end(), '_', ' ');
    for (unsigned char c : m.title) m.set += isalnum(c) || c >= 0x80 ? (char)c : '_';
    m.players = 2;
    return true;
}
/* the first 0x160 bytes of a game: the file's own, or those of the one such game in a ZIP. name: its file name */
static bool cartridge_head(const std::string &file, uint8_t *b, size_t size, std::string &name)
{
    static const std::set<std::string> kinds = { ".z64", ".n64", ".v64", ".nds" };
    const fs::path p = fs::u8path(file);
    const std::string x = lower(p.extension().u8string());
    if (kinds.count(x)) {
        std::ifstream f(p, std::ios::binary);
        name = p.stem().u8string();
        return !!f.read((char *)b, (std::streamsize)size);
    }
    mz_zip_archive z;
    memset(&z, 0, sizeof z);
    if (x != ".zip" || !mz_zip_reader_init_file(&z, file.c_str(), 0)) return false;
    int at = -1, more = 0;
    mz_zip_archive_file_stat s;
    for (mz_uint i = 0; i < mz_zip_reader_get_num_files(&z); i++)
        if (mz_zip_reader_file_stat(&z, i, &s) && !s.m_is_directory && kinds.count(lower(fs::path(s.m_filename).extension().string()))) {
            if (at < 0) { at = (int)i; name = p.stem().u8string(); } else more++;
        }
    size_t n = 0;
    if (at >= 0 && !more)
        if (auto *in = mz_zip_reader_extract_iter_new(&z, (mz_uint)at, 0)) { n = mz_zip_reader_extract_iter_read(in, b, size); mz_zip_reader_extract_iter_free(in); }
    mz_zip_reader_end(&z);
    return n == size;
}
bool cartridge(const std::string &file, Match &m)
{
    uint8_t b[0x160];
    std::string name;
    if (!cartridge_head(file, b, sizeof b, name)) return false;
    static const uint8_t swapped[] = { 0x37, 0x80, 0x40, 0x12 }, turned[] = { 0x40, 0x12, 0x37, 0x80 }, plain64[] = { 0x80, 0x37, 0x12, 0x40 };
    if (!memcmp(b, swapped, 4)) for (size_t i = 0; i < sizeof b; i += 2) std::swap(b[i], b[i + 1]);
    else if (!memcmp(b, turned, 4)) for (size_t i = 0; i < sizeof b; i += 4) { std::swap(b[i], b[i + 3]); std::swap(b[i + 1], b[i + 2]); }
    const bool n64 = !memcmp(b, plain64, 4), nds = (b[0x15c] | b[0x15d] << 8) == 0xcf56;   /* (the checksum of the logo in every DS game) */
    if (!n64 && !nds) return false;
    m = {};
    m.engine = n64 ? "n64" : "nds";
    std::string inside;   /* the name in the game itself */
    for (int i = 0; i < (n64 ? 20 : 12); i++) if (const uint8_t c = b[(n64 ? 0x20 : 0) + i]; c >= 32 && c < 127) inside += (char)c;
    while (!inside.empty() && inside.back() == ' ') inside.pop_back();
    for (unsigned char c : lower(inside)) m.set += isalnum(c) ? (char)c : '_';
    m.title = name.substr(0, name.find_first_of("(["));   /* "Name (USA) (En,Fr)" */
    std::replace(m.title.begin(), m.title.end(), '_', ' ');
    while (!m.title.empty() && m.title.back() == ' ') m.title.pop_back();
    if (m.title.empty()) m.title = inside;
    if (m.set.empty()) m.set = m.engine;
    m.players = n64 ? 4 : 1;
    return true;
}
/* a disc of another machine of ag_machines.h: what is on it says which (ag_discs.h) */
static bool console_disc(const std::string &file, Match &m)
{
    if (discs::part(file)) return false;   /* (the list beside it is the game) */
    const discs::Disc d = discs::read(file);
    const machines::Machine *machine = d.machine == "ps1" ? nullptr : machines::find(d.machine);
    if (!machine) return false;
    /* It is called as its file is. A file's name that says nothing ("disc.gdi" in the folder "Game Name"): as its folder
       is, and as the disc calls itself when that says nothing either. */
    static const std::set<std::string> nothing = { "game", "disc", "disk", "disc1", "disc 1", "image", "img", "track", "track01", "track1", "cd", "cdrom", "iso", "rom" };
    const fs::path p = fs::u8path(file);
    std::string called = p.stem().u8string();
    if (nothing.count(lower(called))) {
        std::error_code x;
        const std::string in = fs::absolute(p, x).parent_path().filename().u8string();
        called = !in.empty() && !nothing.count(lower(in)) ? in : !d.name.empty() ? d.name : called;
    }
    m = {};
    m.engine = d.machine;
    m.title = machines::title(called);
    m.cover = called;
    /* its saves go by that name and by a mark of the disc itself: two games in files of the same name stay two */
    for (const unsigned char c : called) m.set += isalnum(c) || c >= 0x80 ? (char)c : '_';
    size_t cut = std::min<size_t>(m.set.size(), 54);
    while (cut && cut < m.set.size() && ((unsigned char)m.set[cut] & 0xc0) == 0x80) cut--;   /* (not in the middle of a letter) */
    char mark[12];
    snprintf(mark, sizeof mark, "_%08x", (unsigned)d.mark);
    m.set = m.set.substr(0, cut) + mark;
    m.players = machine->players;
    return true;
}
bool disc(const std::string &file, Match &m)
{
    const std::string x = lower(fs::u8path(file).extension().u8string());
    static const std::set<std::string> wii = { ".iso", ".gcm", ".rvz", ".wia", ".wbfs", ".ciso", ".dol" }, ps = { ".cue", ".bin", ".img", ".iso", ".chd", ".pbp" },
        other = { ".cue", ".bin", ".img", ".iso", ".chd", ".gdi", ".cdi", ".ccd" };
    return (wii.count(x) && nintendo_disc(file, m)) || (ps.count(x) && playstation_disc(file, m)) || (other.count(x) && console_disc(file, m)) || cartridge(file, m);
}

/* A game for DOS: a ZIP with DOS programs in it and no Windows ones, or a .dosz, which is such a ZIP. Its engine opens
   the ZIP itself, and what the game writes goes to the saves folder: the player's file stays as it is. */
static bool dos_game(const std::string &file, Match &m)
{
    const fs::path p = fs::u8path(file);
    const std::string x = lower(p.extension().u8string());
    if ((x != ".zip" && x != ".dosz") || !machines::find("dos")) return false;
    mz_zip_archive z;
    memset(&z, 0, sizeof z);
    if (!mz_zip_reader_init_file(&z, file.c_str(), 0)) return false;
    int dos = 0, windows = 0;
    bool packed = false;                 /* with the settings of DOSBox in it: packed as a DOS game, whatever else is there */
    uint32_t mark = 2166136261u;         /* of what is in it: two games in ZIPs of the same name stay two */
    mz_zip_archive_file_stat s;
    for (mz_uint i = 0; i < mz_zip_reader_get_num_files(&z) && i < 20000; i++) {
        if (!mz_zip_reader_file_stat(&z, i, &s) || s.m_is_directory) continue;
        mark = (mark ^ (uint32_t)s.m_crc32) * 16777619u;
        mark = (mark ^ (uint32_t)s.m_uncomp_size) * 16777619u;
        const std::string name = lower(s.m_filename), e = name.size() > 4 ? name.substr(name.size() - 4) : "";
        if (e == ".com" && s.m_uncomp_size > 2 && s.m_uncomp_size < 65280) dos++;
        else if (e == "conf" && name.find("dosbox") != name.npos) packed = true;
        else if (e == ".exe" && s.m_uncomp_size > 64 && dos + windows < 60) {
            /* both begin with "MZ"; a Windows program says "PE" or "NE" where its newer part begins */
            uint8_t b[4096];
            size_t n = 0;
            if (auto *in = mz_zip_reader_extract_iter_new(&z, i, 0)) { n = mz_zip_reader_extract_iter_read(in, b, sizeof b); mz_zip_reader_extract_iter_free(in); }
            if (n < 64 || !((b[0] == 'M' && b[1] == 'Z') || (b[0] == 'Z' && b[1] == 'M'))) continue;
            const uint32_t at = b[0x3c] | b[0x3d] << 8 | b[0x3e] << 16 | (uint32_t)b[0x3f] << 24;
            const bool newer = b[0x18] >= 0x40 && at >= 0x40 && at + 2 <= n && ((b[at] == 'P' && b[at + 1] == 'E') || (b[at] == 'N' && b[at + 1] == 'E'));
            newer ? windows++ : dos++;
        }
    }
    mz_zip_reader_end(&z);
    if (x != ".dosz" && (!dos || (windows && !packed))) return false;
    const std::string stem = p.stem().u8string();
    m = {};
    m.engine = "dos";
    m.title = machines::title(stem);
    m.cover = stem;
    m.named = true;                      /* (no arcade set has programs for DOS in it) */
    m.players = machines::find("dos")->players;
    for (const unsigned char l : stem) m.set += isalnum(l) || l >= 0x80 ? (char)l : '_';
    size_t cut = std::min<size_t>(m.set.size(), 54);
    while (cut && cut < m.set.size() && ((unsigned char)m.set[cut] & 0xc0) == 0x80) cut--;
    char end[12];
    snprintf(end, sizeof end, "_%08x", (unsigned)mark);
    m.set = m.set.substr(0, cut) + end;
    return true;
}
bool console(const std::string &file, Match &m, bool added)
{
    if (dos_game(file, m)) return true;
    machines::Cartridge c;
    if (!machines::cartridge(file, c) || (c.guess && !added)) return false;
    m = {};
    m.engine = c.machine->id;
    m.title = machines::title(c.stem);
    m.players = c.machine->players;
    m.named = c.named;
    m.cover = c.stem;
    /* its saves go by the name of the game's file, in a ZIP or not: not too long for a folder */
    for (const unsigned char l : c.stem) m.set += isalnum(l) || l >= 0x80 ? (char)l : '_';
    size_t cut = std::min<size_t>(m.set.size(), 54);
    while (cut && cut < m.set.size() && ((unsigned char)m.set[cut] & 0xc0) == 0x80) cut--;   /* (not in the middle of a letter) */
    m.set = m.set.substr(0, cut) + "_" + c.mark;
    return true;
}

/* ---- playing ---- */
static void write_once(const std::string &file, const std::string &text)   /* (the player may change it: written when it is not there) */
{
    if (there(file)) return;
    std::error_code x;
    fs::create_directories(fs::u8path(file).parent_path(), x);
    std::ofstream(fs::u8path(file), std::ios::binary) << text;
}
static std::string mame_keys()
{
    std::string s = "<?xml version=\"1.0\"?>\n<!-- the keys of Arcade Games -->\n<mameconfig version=\"10\">\n  <system name=\"default\">\n    <input>\n";
    auto port = [&s](const std::string &type, const std::string &keys) { s += "      <port type=\"" + type + "\"><newseq type=\"standard\">" + keys + "</newseq></port>\n"; };
    static const char *first[] = { "A", "S", "D", "Z", "X", "C" }, *second[] = { "F", "G", "H", "V", "B", "N" };
    for (int p = 1; p <= 4; p++) {
        const std::string P = "P" + std::to_string(p) + "_", J = "JOYCODE_" + std::to_string(p) + "_";
        static const char *way[] = { "UP", "DOWN", "LEFT", "RIGHT" }, *arrows[] = { "UP", "DOWN", "LEFT", "RIGHT" }, *letters[] = { "I", "K", "J", "L" };
        for (int i = 0; i < 4; i++) {
            const std::string pad = J + (i < 2 ? "YAXIS_" : "XAXIS_") + way[i] + "_SWITCH OR " + J + "HAT1" + way[i];
            port(P + "JOYSTICK_" + way[i], p == 1 ? std::string("KEYCODE_") + arrows[i] + " OR " + pad : p == 2 ? std::string("KEYCODE_") + letters[i] + " OR " + pad : pad);
        }
        for (int i = 0; i < 6; i++) {
            const std::string pad = J + "BUTTON" + std::to_string(i + 1);
            port(P + "BUTTON" + std::to_string(i + 1), p == 1 ? std::string("KEYCODE_") + first[i] + " OR " + pad : p == 2 ? std::string("KEYCODE_") + second[i] + " OR " + pad : pad);
        }
        const std::string n = std::to_string(p);
        port("START" + n, "KEYCODE_" + n + " OR " + J + "START"); port("COIN" + n, "KEYCODE_" + std::to_string(p + 4) + " OR " + J + "SELECT");
    }
    port("UI_MENU", "KEYCODE_F1 OR KEYCODE_TAB"); port("UI_SAVE_STATE_QUICK", "KEYCODE_F5"); port("UI_LOAD_STATE_QUICK", "KEYCODE_F9");
    port("UI_SAVE_STATE", "KEYCODE_F6"); port("UI_LOAD_STATE", "KEYCODE_F7"); port("UI_PAUSE", "KEYCODE_P");
    for (const char *off : { "UI_FRAMESKIP_INC", "UI_FRAMESKIP_DEC", "UI_TOGGLE_CHEAT", "UI_ON_SCREEN_DISPLAY" }) port(off, "NONE");
    return s + "    </input>\n  </system>\n</mameconfig>\n";
}
/* RMG and melonDS keep what they save beside themselves. So each runs from its folder of saved games: its files are linked
   there (copied where Windows cannot link), and brought up to date when the package has other ones. */
static bool lay_out(const std::string &base, const std::string &own)
{
    std::error_code x;
    fs::create_directories(fs::u8path(own), x);
    for (const auto &f : fs::recursive_directory_iterator(fs::u8path(base), x)) {
        const fs::path to = fs::u8path(own) / f.path().lexically_relative(fs::u8path(base));
        std::error_code y;
        if (f.is_directory(y)) { fs::create_directories(to, y); continue; }
        const auto size = f.file_size(y);
        std::error_code none;
        if (fs::exists(to, none) && fs::file_size(to, none) == size && !none && fs::last_write_time(to, none) == f.last_write_time(y)) continue;
        fs::remove(to, y);
        y.clear();
        fs::create_hard_link(f.path(), to, y);
        if (!y) continue;
        y.clear();
        if (!fs::copy_file(f.path(), to, fs::copy_options::overwrite_existing, y)) return false;
        fs::last_write_time(to, f.last_write_time(none), y);
    }
    return !x;
}
/* the four controllers of a Nintendo 64: a real one each when it is there, and the keys of this launcher for player 1
   (its numbers are SDL's: a key's scancode; a button; an axis and its direction) */
static std::string n64_settings()
{
    struct Control { const char *name; int key, type, data, extra; };
    static const Control all_of[] = {
        { "A", 4, 0, 0, 0 }, { "B", 22, 0, 2, 0 }, { "Start", 30, 0, 6, 0 }, { "ZTrigger", 29, 1, 4, 1 },                       /* A, S, 1, Z */
        { "LeftTrigger", 20, 0, 9, 0 }, { "RightTrigger", 26, 0, 10, 0 },                                                            /* Q, W */
        { "CButtonUp", 12, 1, 3, 0 }, { "CButtonDown", 14, 1, 3, 1 }, { "CButtonLeft", 13, 1, 2, 0 }, { "CButtonRight", 15, 1, 2, 1 },   /* I K J L */
        { "DpadUp", 23, 0, 11, 0 }, { "DpadDown", 10, 0, 12, 0 }, { "DpadLeft", 9, 0, 13, 0 }, { "DpadRight", 11, 0, 14, 0 },    /* T G F H */
        { "AnalogStickUp", 82, 1, 1, 0 }, { "AnalogStickDown", 81, 1, 1, 1 }, { "AnalogStickLeft", 80, 1, 0, 0 }, { "AnalogStickRight", 79, 1, 0, 1 },
    };
    std::string s = "[Rosalie's Mupen GUI]\nCheckForUpdates = False\nConfirmExitWhileInGame = False\nPauseEmulationOnFocusLoss = True\n\n"
                    "[Rosalie's Mupen GUI KeyBindings]\nSaveState = \"F5\"\nLoadState = \"F9\"\nRefreshROMList = \"\"\nGSButton = \"\"\nSoftReset = \"\"\n";
    for (int p = 0; p < 4; p++) {
        s += "\n[Rosalie's Mupen GUI - Input Plugin Profile " + std::to_string(p) + "]\nPluggedIn = True\nDeviceType = 2\nDeviceName = \"Automatic\"\nDeadzone = 9\nSensitivity = 100\nPak = 0\n";
        for (const auto &c : all_of) {
            const std::string n = c.name, pad = std::to_string(c.type) + ";", key = p ? "" : "-1;";
            s += n + "_InputType = \"" + key + pad + "\"\n" + n + "_Name = \"" + (p ? "" : "key;") + "pad;\"\n" + n + "_Data = \"" + (p ? "" : std::to_string(c.key) + ";") + std::to_string(c.data) + ";\"\n"
               + n + "_ExtraData = \"" + (p ? "" : "0;") + std::to_string(c.extra) + ";\"\n";
        }
    }
    return s;
}
/* Nintendo DS: the numbers are Qt's keys, and the buttons of a usual controller; the mouse is the pen */
static std::string nds_settings()
{
    return "PauseLostFocus = true\n\n[Instance0]\nSaveFilePath = \"\"\nSavestatePath = \"\"\n\n[Instance0.Keyboard]\nA = 65\nB = 83\nX = 68\nY = 90\nL = 81\nR = 87\nStart = 49\nSelect = 53\n"
           "Up = 16777235\nDown = 16777237\nLeft = 16777234\nRight = 16777236\nHK_Pause = 80\n\n[Instance0.Joystick]\nA = 1\nB = 0\nX = 3\nY = 2\nL = 4\nR = 5\nSelect = 6\nStart = 7\n"
           "Up = 257\nRight = 258\nDown = 260\nLeft = 264\n";
}
/* the player's file stays alone: saved games go to the launcher's folder, wherever that is now */
static void nds_places(const std::string &file, const std::string &to)
{
    std::ifstream in(fs::u8path(file), std::ios::binary);
    std::string text, line, place = to;
    std::replace(place.begin(), place.end(), '\\', '/');
    while (std::getline(in, line)) {
        if (line.rfind("SaveFilePath =", 0) == 0) line = "SaveFilePath = \"" + place + "/saves\"";
        else if (line.rfind("SavestatePath =", 0) == 0) line = "SavestatePath = \"" + place + "/states\"";
        text += line + "\n";
    }
    in.close();
    std::ofstream(fs::u8path(file), std::ios::binary) << text;
    std::error_code x;
    fs::create_directories(fs::u8path(to + "/saves"), x);
    fs::create_directories(fs::u8path(to + "/states"), x);
}
/* the game's last screen is its picture in the library: taken a while after the start, and when the game is closed */
static const char mame_picture[] =
    "local function take()\n"
    "    for _, s in pairs(manager.machine.screens) do s:snapshot(\"last/\" .. manager.machine.system.name .. \".png\") return end\n"
    "end\n"
    "at_the_end = emu.add_machine_stop_notifier(take)\n"
    "emu.wait(20)\n"
    "take()\n";
/* ---- Dreamcast: Flycast ----
   It keeps what it saves beside itself, so it runs from its folder of saved games, as RMG does. Nothing is sent to anybody.
   The four controllers are plugged in, each with a memory card: the first real controller is player 1 (with the keys),
   the second player 2, and so on.
   It draws on the thread that plays (rend.ThreadedRendering = no): with a thread of its own for drawing, Flycast 2.7 often
   stood still for good after a saved game was loaded while the game ran (F9), on the PC this was made on. So it did not
   in any of the runs with one thread. A player with a slow PC may switch it back in Flycast's own settings. */
static const char dc_settings[] =
    "[config]\nDiscordPresence = no\nFetchBoxart = no\nUploadCrashLogs = no\nrend.ThreadedRendering = no\n\n"
    "[input]\ndevice2 = 0\ndevice2.1 = 1\ndevice3 = 0\ndevice3.1 = 1\ndevice4 = 0\ndevice4.1 = 1\n";
/* the keys of this launcher for player 1 (the numbers are the keys' places, as USB names them): A S D Z are A B X Y,
   Q W the triggers, 1 is Start, the arrows the cross, I J K L the stick, Tab its menu. One key for one button: it takes
   no second one. F5 and F9 are its quick save and load, which are a file of their own (not the one it writes at the end). */
static const char dc_keys[] =
    "[analog]\n\n[combo]\n\n[digital]\n"
    "bind0 = 4:btn_a\nbind1 = 22:btn_b\nbind2 = 7:btn_x\nbind3 = 29:btn_y\nbind4 = 20:btn_trigger_left\nbind5 = 26:btn_trigger_right\n"
    "bind6 = 30:btn_start\nbind7 = 82:btn_dpad1_up\nbind8 = 81:btn_dpad1_down\nbind9 = 80:btn_dpad1_left\nbind10 = 79:btn_dpad1_right\n"
    "bind11 = 12:btn_analog_up\nbind12 = 14:btn_analog_down\nbind13 = 13:btn_analog_left\nbind14 = 15:btn_analog_right\n"
    "bind15 = 43:btn_menu\nbind16 = 62:btn_quick_save_ram\nbind17 = 66:btn_jump_state_ram\n\n"
    "[emulator]\ndead_zone = 10\nmapping_name = Keyboard\nrumble_power = 100\nsaturation = 100\nversion = 4\n";
/* It puts a picture of the screen into what it saves: "FLYSAVE1", a date, a version, the picture's size, the picture (PNG) */
static std::string dc_picture(const std::string &dir)
{
    const std::string state = newest(dir, ".state"), to = dir + "/picture.png";
    if (state.empty()) return "";
    std::error_code x;
    if (there(to) && fs::last_write_time(fs::u8path(to), x) >= fs::last_write_time(fs::u8path(state), x)) return to;
    std::ifstream in(fs::u8path(state), std::ios::binary);
    uint8_t h[24];
    if (!in.read((char *)h, sizeof h) || memcmp(h, "FLYSAVE1", 8)) return "";
    const uint32_t size = h[20] | h[21] << 8 | h[22] << 16 | (uint32_t)h[23] << 24;
    if (size < 64 || size > 16u << 20) return "";
    std::vector<char> png(size);
    if (!in.read(png.data(), size) || memcmp(png.data(), "\x89PNG", 4)) return "";
    { std::ofstream o(fs::u8path(to + ".part"), std::ios::binary); if (!o.write(png.data(), size)) return ""; }
    fs::remove(fs::u8path(to), x);
    x.clear();
    fs::rename(fs::u8path(to + ".part"), fs::u8path(to), x);
    return x ? "" : to;
}
/* ---- PlayStation 2: PCSX2 ----
   It keeps everything below the folder it is told (in a folder "PCSX2" there), so it runs where it is in the package.
   Its own paths are Windows paths: with "/" in them it does not find its files.
   Its settings are written once, and are the player's after that. What is not in them is as PCSX2 has it by itself.
     - No questions at the start or the end: the first-time pages are done, closing the window does not ask.
     - When the game's window is closed PCSX2 saves where the game is, and Continue starts there. (So it has its main
       window, with the game in it: with the game in a window of its own, closing that one saves nothing.)
     - F5 and F9 save and load, as everywhere here. F11 is full screen, P pauses, Esc is PCSX2's own menu (Esc again:
       back to the game). A disc without a game number cannot be saved so: F5 brings PCSX2's notice, Enter goes on.
     - Nothing is fetched or sent: no look for updates, no achievements, no Discord.
     - The BIOS is the player's: the one that ag_bios.h keeps, in its folder.
     - Player 1: the keys of this launcher as on the first PlayStation (A S D Z X C Q W are Cross, Circle, L1, Square,
       Triangle, R1, L2, R2; 1 or Enter is Start, 5 Select, the arrows the cross, I J K L the left stick, T F G H the
       right one, 3 and 4 the sticks pressed), and the first controller. Player 2: the second controller. */
static std::string ps2_settings()
{
    std::string bios;
    for (const auto &f : bios::all) if (!strcmp(f.machine, "ps2")) bios = f.name;
    std::string t =
        "[UI]\nSettingsVersion = 1\nInhibitScreensaver = true\nConfirmShutdown = false\nStartPaused = false\nPauseOnFocusLoss = false\n"
        "StartFullscreen = false\nDoubleClickTogglesFullscreen = true\nHideMouseCursor = true\nRenderToSeparateWindow = false\n"
        "HideMainWindowWhenRunning = false\nDisableWindowResize = false\nPreferEnglishGameList = false\nTheme = darkfusionblue\n"
        "SetupWizardIncomplete = false\n\n"
        "[AutoUpdater]\nCheckAtStartup = false\n\n"
        "[Folders]\nBios = ..\\..\\system\n\n"
        "[Filenames]\nBIOS = " + bios + "\n\n"
        "[EmuCore]\nSaveStateOnShutdown = true\nEnableDiscordPresence = false\n\n"
        "[Achievements]\nEnabled = false\n\n"
        "[InputSources]\nKeyboard = true\nMouse = true\nSDL = true\nDInput = false\nXInput = false\nSDLControllerEnhancedMode = true\nSDLPS5PlayerLED = true\n\n"
        "[Hotkeys]\nToggleFullscreen = Keyboard/F11\nToggleFullscreen = Keyboard/Alt & Keyboard/Return\nSaveStateToSlot = Keyboard/F5\n"
        "LoadStateFromSlot = Keyboard/F9\nOpenPauseMenu = Keyboard/Escape\nTogglePause = Keyboard/P\nToggleTurbo = Keyboard/Tab\nScreenshot = Keyboard/F8\n\n"
        "[Pad]\nMultitapPort1 = false\nMultitapPort2 = false\nPointerXScale = 8\nPointerYScale = 8\n\n";
    /* a button, its key for player 1, what it is on a controller */
    static const char *const pad[][3] = {
        { "Up", "Up", "DPadUp" }, { "Right", "Right", "DPadRight" }, { "Down", "Down", "DPadDown" }, { "Left", "Left", "DPadLeft" },
        { "Cross", "A", "FaceSouth" }, { "Circle", "S", "FaceEast" }, { "L1", "D", "LeftShoulder" }, { "Square", "Z", "FaceWest" },
        { "Triangle", "X", "FaceNorth" }, { "R1", "C", "RightShoulder" }, { "L2", "Q", "+LeftTrigger" }, { "R2", "W", "+RightTrigger" },
        { "Start", "1", "Start" }, { "Select", "5", "Back" }, { "L3", "3", "LeftStick" }, { "R3", "4", "RightStick" },
        { "LUp", "I", "-LeftY" }, { "LRight", "L", "+LeftX" }, { "LDown", "K", "+LeftY" }, { "LLeft", "J", "-LeftX" },
        { "RUp", "T", "-RightY" }, { "RRight", "H", "+RightX" }, { "RDown", "G", "+RightY" }, { "RLeft", "F", "-RightX" } };
    for (int player = 0; player < 2; player++) {
        const std::string n = std::to_string(player + 1), c = "SDL-" + std::to_string(player) + "/";
        t += "[Pad" + n + "]\nType = DualShock2\nInvertL = 0\nInvertR = 0\nDeadzone = 0\nAxisScale = 1.33\nLargeMotorScale = 1\nSmallMotorScale = 1\n"
             "ButtonDeadzone = 0\nPressureModifier = 0.5\n";
        for (const auto &b : pad) {
            if (!player) t += std::string(b[0]) + " = Keyboard/" + b[1] + "\n";
            if (!player && !strcmp(b[0], "Start")) t += "Start = Keyboard/Return\n";
            t += std::string(b[0]) + " = " + c + b[2] + "\n";
        }
        t += "LargeMotor = " + c + "LargeMotor\nSmallMotor = " + c + "SmallMotor\n\n";
    }
    return t;
}
static std::string windows(std::string p) { std::replace(p.begin(), p.end(), '/', '\\'); return p; }
/* What PCSX2 saved when a game was closed, "": nothing. It calls that file by the game's own number and a checksum of
   its program ("SLUS-20328 (833FE0A4).resume.p2s"), which only PCSX2 works out. So each game has a log of its own (told
   at its start), and PCSX2 says both in it: the last time it says them is the disc that is in. A game without such a
   number (some that players made) is not saved by it.
   The log is read again when it has changed, and not more often than every two seconds: PCSX2 writes to it while the
   game runs. */
static std::string ps2_state(const std::string &set)
{
    struct Known { fs::file_time_type at{}; std::chrono::steady_clock::time_point read{}; std::string file; };
    static std::mutex lock;
    static std::map<std::string, Known> known;
    const std::string own = home("ps2"), log = own + "/games/" + set + ".txt";
    std::error_code x;
    const auto at = fs::last_write_time(fs::u8path(log), x);
    if (x) return "";
    std::lock_guard<std::mutex> hold(lock);
    Known &k = known[set];
    const auto now = std::chrono::steady_clock::now();
    if (k.at != at && (k.read == std::chrono::steady_clock::time_point{} || now - k.read >= std::chrono::seconds(2))) {
        k.at = at;
        k.read = now;
        k.file.clear();
        std::ifstream in(fs::u8path(log), std::ios::binary);
        std::string line, serial, crc;
        auto said = [&](const char *word, std::string &to) {   /* "[    0.1923]   Serial: XUMP-00110" */
            const size_t w = line.find(word);
            if (w == line.npos || line.find_first_not_of(' ', line.find(']') + 1) != w) return;
            to = line.substr(w + strlen(word));
            while (!to.empty() && (to.back() == '\r' || to.back() == ' ')) to.pop_back();
        };
        while (std::getline(in, line)) { said("Serial: ", serial); said("CRC: ", crc); }
        const bool hex = crc.size() == 8 && crc.find_first_not_of("0123456789ABCDEF") == crc.npos;
        if (!serial.empty() && hex && serial.find_first_of("/\\:*?\"<>|") == serial.npos) k.file = own + "/PCSX2/sstates/" + serial + " (" + crc + ").resume.p2s";
    }
    return !k.file.empty() && there(k.file) ? k.file : "";
}
/* the picture of the screen that PCSX2 puts into what it saves (a ZIP; the picture is in it as it is) */
static std::string ps2_picture(const std::string &set)
{
    const std::string state = ps2_state(set), to = home("ps2") + "/games/" + set + ".png";
    if (state.empty()) return "";
    std::error_code x;
    if (there(to) && fs::last_write_time(fs::u8path(to), x) >= fs::last_write_time(fs::u8path(state), x)) return to;
    mz_zip_archive z;
    memset(&z, 0, sizeof z);
    if (!mz_zip_reader_init_file(&z, state.c_str(), 0)) return "";
    size_t size = 0;
    void *png = mz_zip_reader_extract_file_to_heap(&z, "Screenshot.png", &size, 0);
    mz_zip_reader_end(&z);
    bool ok = png && size > 64 && !memcmp(png, "\x89PNG", 4);
    if (ok) { std::ofstream o(fs::u8path(to + ".part"), std::ios::binary); ok = !!o.write((const char *)png, (std::streamsize)size); }
    mz_free(png);
    if (!ok) return "";
    fs::remove(fs::u8path(to), x);
    x.clear();
    fs::rename(fs::u8path(to + ".part"), fs::u8path(to), x);
    return x ? "" : to;
}
/* ---- MSX: openMSX ----
   Its free BIOS (C-BIOS) is in it and runs cartridges, so these need nothing from the player. A disk or a tape needs an
   MSX's own BIOS, which is not in it: those are not taken yet.
   What it saves and its settings are below the folder that its environment names (environment() above).
   A game is told to it by a script in its own language, written anew at each start:
     - F5 and F9 save and load, as everywhere here. The MSX has a key F5 of its own, and some games ask for it: that
       one is F6 here.
     - When the window is closed it saves where the game is, and Continue starts there.
   Its own keys stay: F10 its console, F11 full screen, F12 no sound, Page Up a second back in time, Pause; and its menu
   at the top of the window when the mouse goes there. The keyboard is the MSX's keyboard (most games: the arrows and
   Space). A controller is the MSX's joystick by itself.
   Its small windows over the picture (the setup at the first start, the bar of the time, the lamps) are off at first:
   that file is written once, and is the player's after that. */
static std::string msx_name(const std::string &set)   /* (in its script and of its files: plain letters, so nothing has to be written in a special way) */
{
    std::string n;
    for (const unsigned char c : set) n += c < 0x80 && isalnum(c) ? (char)c : '_';
    return n;
}
static std::vector<std::string> msx_command(const std::string &program, const std::string &own, const std::string &set, const std::string &file, bool fullscreen, bool go_on)
{
    const std::string name = msx_name(set);
    std::error_code x;
    fs::create_directories(fs::u8path(own + "/games"), x);
    write_once(own + "/share/imgui.ini", "[openmsx][machine]\nshowQuickSetupEditor=0\n\n[openmsx][reverse bar]\nshow=0\n\n[openmsx][OSD icons]\nshow=0\n");
    std::string game = file;
    if (lower(fs::u8path(file).extension().u8string()) == ".zip") {   /* (of a ZIP it would take the first file, whatever that is: the game is taken out for it) */
        machines::Cartridge c;
        std::vector<uint8_t> data;
        std::string ending;
        if (!machines::cartridge(file, c) || !machines::read(file, c.entry, data, ending)) return {};
        game = own + "/games/" + name + "." + (ending.empty() ? "rom" : ending);
        if (!there(game) || fs::file_size(fs::u8path(game), x) != data.size()) {
            { std::ofstream o(fs::u8path(game + ".part"), std::ios::binary); if (!o.write((const char *)data.data(), (std::streamsize)data.size())) return {}; }
            fs::remove(fs::u8path(game), x);
            x.clear();
            fs::rename(fs::u8path(game + ".part"), fs::u8path(game), x);
            if (x) return {};
        }
    }
    const std::string script = own + "/games/" + name + ".tcl";
    {
        std::ofstream o(fs::u8path(script), std::ios::binary);
        o << "# Arcade Games writes this file anew at each start of the game\n"
             "set fullscreen " << (fullscreen ? "on" : "off") << "\n"
             "bind F5 {if {[catch {savestate " << name << "}]} {catch {message {It could not be saved}}} else {catch {message {Saved}}}}\n"
             "bind F9 {if {[catch {loadstate " << name << "}]} {catch {message {Nothing is saved yet: F5 saves}}}}\n"
             "bind F6 {keymatrixdown 7 0x02}\n"
             "bind F6,release {keymatrixup 7 0x02}\n"
             "after quit {catch {savestate " << name << ".resume}}\n";
        if (go_on) o << "catch {loadstate " << name << ".resume}\n";
        if (!o) return {};
    }
    return { program, "-cart", windows(game), "-script", windows(script) };
}
std::vector<std::string> command(const std::string &engine, const std::string &set, const std::string &file, bool fullscreen, bool go_on)
{
    if (!ready(engine)) return {};
    if (const auto *m = find(engine) ? nullptr : machines::find(engine)) {
        std::vector<std::string> a = { plat_exe_path(), "--ag-core", core(*m), file, home(engine), set, "--machine", m->id, "--system", bios::folder() };
        std::error_code x;
        fs::create_directories(fs::u8path(bios::folder()), x);
        if (fullscreen) a.push_back("--fullscreen");
        if (go_on) a.push_back("--continue");
        return a;
    }
    const auto *e = find(engine);
    const std::string own = home(engine), base = folder(*e);
    if (engine == "dc") {
        if (!lay_out(base, own)) return {};
        write_once(own + "/emu.cfg", dc_settings);
        write_once(own + "/mappings/SDL_Keyboard.cfg", dc_keys);
        /* What it saves is called as the game's file is, and two games may be called the same ("disc.gdi"): each game has
           its folder. When the game is closed it saves where it is, and Continue starts there. These are told for this
           start only: its own settings file stays the player's. */
        std::string states = own + "/states/" + set;
        std::error_code x;
        fs::create_directories(fs::u8path(states), x);
        std::replace(states.begin(), states.end(), '\\', '/');
        return { own + "/" + e->program, "-config", "config:Dreamcast.SavestatePath=\"" + states + "\",config:Dreamcast.AutoSaveState=yes,config:Dreamcast.AutoLoadState="
                 + std::string(go_on ? "yes" : "no") + ",window:fullscreen=" + (fullscreen ? "yes" : "no"), file };
    }
    if (engine == "scummvm") return adventures::command(base + "/" + e->program, set, file, fullscreen, go_on);
    if (engine == "msx") return msx_command(base + "/" + e->program, own, set, file, fullscreen, go_on);
    if (engine == "ps2") {
        std::error_code x;
        fs::create_directories(fs::u8path(own + "/games"), x);
        write_once(own + "/PCSX2/inis/PCSX2.ini", ps2_settings());
        const std::string state = go_on ? ps2_state(set) : "";   /* (asked before the game's log is begun anew) */
        std::vector<std::string> a = { base + "/" + e->program, "-batch", "-datapath", windows(own), fullscreen ? "-fullscreen" : "-nofullscreen",
                                       "-logfile", windows(own + "/games/" + set + ".txt") };
        if (!state.empty()) a.insert(a.end(), { "-statefile", windows(state) });
        a.insert(a.end(), { "--", windows(file) });
        return a;
    }
    if (engine == "n64" || engine == "nds") {
        if (!lay_out(base, own)) return {};
        std::vector<std::string> a = { own + "/" + e->program };
        if (engine == "n64") {
            write_once(own + "/Config/mupen64plus.cfg", n64_settings());
            a.insert(a.end(), { "--nogui", "--quit-after-emulation" });
        } else {
            write_once(own + "/portable/melonDS.toml", nds_settings());
            nds_places(own + "/portable/melonDS.toml", own);
        }
        if (fullscreen) a.push_back("--fullscreen");
        a.push_back(file);
        return a;
    }
    std::error_code x;
    fs::create_directories(fs::u8path(own), x);
    std::vector<std::string> a = { base + "/" + e->program };
    if (engine == "mame") {
        write_once(own + "/ctrlr/arcadegames.cfg", mame_keys());
        write_once(own + "/picture.lua", mame_picture);
        write_once(own + "/ui.ini", "skip_warnings 1\n");   /* (its notices about a game that wait for a key) */
        fs::create_directories(fs::u8path(own + "/pictures/last"), x);
        const std::string state = own + "/states/" + set + "/auto.sta";
        if (!go_on) { fs::remove(fs::u8path(state + ".before"), x); fs::rename(fs::u8path(state), fs::u8path(state + ".before"), x); }   /* (a new start; what was kept stays beside it) */
        std::string roms = fs::u8path(file).parent_path().u8string();
        if (lower(fs::u8path(file).stem().u8string()) != set) {   /* MAME looks for the set's own name: a link to the player's file, or a copy */
            const fs::path to = fs::u8path(own + "/roms/" + set + ".zip");
            fs::create_directories(to.parent_path(), x);
            fs::remove(to, x);
            x.clear();
            fs::create_hard_link(fs::u8path(file), to, x);
            if (x) { x.clear(); fs::copy_file(fs::u8path(file), to, fs::copy_options::overwrite_existing, x); }
            roms = own + "/roms;" + roms;
        }
        a.insert(a.end(), { set, "-rompath", roms, "-ctrlrpath", own + "/ctrlr", "-ctrlr", "arcadegames", "-inipath", own, "-homepath", own, "-cfg_directory", own + "/settings",
                            "-nvram_directory", own + "/memory", "-state_directory", own + "/states", "-snapshot_directory", own + "/pictures", "-diff_directory", own + "/discs",
                            "-input_directory", own + "/inputs", "-comment_directory", own + "/comments", "-share_directory", own + "/share",
                            "-artpath", base + "/artwork", "-languagepath", base + "/language", "-samplepath", base + "/samples", "-pluginspath", base + "/plugins",
                            "-skip_gameinfo", fullscreen ? "-nowindow" : "-window", "-nomaximize", "-autosave", "-autoboot_script", own + "/picture.lua" });
    } else if (engine == "dolphin") {
        /* a controller in port 1, and the keys of this launcher for it; nothing is sent to anybody */
        write_once(own + "/Config/GCPadNew.ini", "[GCPad1]\nDevice = DInput/0/Keyboard Mouse\nButtons/A = `A`\nButtons/B = `S`\nButtons/X = `D`\nButtons/Y = `Z`\nButtons/Z = `C`\n"
            "Buttons/Start = `1` | `RETURN`\nMain Stick/Up = `UP`\nMain Stick/Down = `DOWN`\nMain Stick/Left = `LEFT`\nMain Stick/Right = `RIGHT`\nTriggers/L = `Q`\nTriggers/R = `W`\n"
            "C-Stick/Up = `I`\nC-Stick/Down = `K`\nC-Stick/Left = `J`\nC-Stick/Right = `L`\nD-Pad/Up = `T`\nD-Pad/Down = `G`\nD-Pad/Left = `F`\nD-Pad/Right = `H`\n");
        a.insert(a.end(), { "-u", own, "-b", "-e", file, "-C", "Dolphin.Analytics.PermissionAsked=True", "-C", "Dolphin.Analytics.Enabled=False", "-C", "Dolphin.Interface.ConfirmStop=False",
                            "-C", "Dolphin.Core.SIDevice0=6", "-C", "Dolphin.AutoUpdate.UpdateTrack=", "-C", std::string("Dolphin.Display.Fullscreen=") + (fullscreen ? "True" : "False") });
        if (lower(fs::u8path(file).extension().u8string()) == ".dol") a.insert(a.end(), { "-C", "Dolphin.Core.DSPHLE=False" });   /* (games players made themselves: their sound needs the exact way) */
    }
    return a;
}
std::string why(const std::string &engine, const std::string &log)
{
    std::ifstream f(fs::u8path(log));
    std::string line, first;
    if (!find(engine) && machines::find(engine)) {   /* (ag_core.cpp; what its engine said comes just before) */
        while (std::getline(f, line)) {
            if (line.rfind("The game does not load", 0) == 0) return "The game does not start. Its file is damaged, or of a kind that " + name(engine) + " does not know" + (first.empty() ? "." : ": " + first.substr(0, 160));
            if (line.rfind("The engine stopped by itself", 0) == 0) return name(engine) + " stopped by itself in this game. The game goes on from where it was last saved. Tell us which game it was.";
            if (line.rfind("The game cannot be read", 0) == 0) return "The game cannot be read from its file any more. Press Rescan, or get the file again.";
            if (!line.empty()) first = line;
        }
        return "";
    }
    while (engine == "mame" && std::getline(f, line)) {
        if (line.find("NOT FOUND") != std::string::npos && first.empty()) first = line.substr(0, line.find(' '));
        if (line.find("required files are missing") != std::string::npos) return "Files of the game are missing" + (first.empty() ? "" : ", first " + first) + ". Its ZIP is not the whole set for this MAME, or it needs a second ZIP beside it.";
    }
    return "";
}
std::string picture(const std::string &engine, const std::string &set)
{
    if (!find(engine) && machines::find(engine)) return home(engine) + "/" + set + "/picture.bmp";
    if (engine == "dc") return dc_picture(home(engine) + "/states/" + set);
    if (engine == "ps2") return ps2_picture(set);
    if (engine == "msx") { const std::string p = home(engine) + "/savestates/" + msx_name(set) + ".resume.png"; return there(p) ? p : ""; }   /* (openMSX puts one beside what it saves) */
    std::error_code x;
    if (engine == "n64") {   /* (the newest one the player took, with F3) */
        std::string best;
        for (const auto &p : fs::directory_iterator(fs::u8path(home(engine) + "/Screenshots"), x))
            if (const std::string n = p.path().filename().u8string(); n.rfind(set + "-", 0) == 0 && n > fs::u8path(best).filename().u8string()) best = p.path().u8string();
        return best;
    }
    if (engine != "mame") return "";
    std::string newest = home(engine) + "/pictures/last/" + set + ".png";
    if (there(newest)) return newest;
    newest.clear();
    fs::file_time_type at{};
    for (const auto &p : fs::directory_iterator(fs::u8path(home(engine) + "/pictures/" + set), x))
        if (p.path().extension() == ".png") { const auto t = p.last_write_time(x); if (newest.empty() || t > at) { newest = p.path().u8string(); at = t; } }
    return newest;
}
}
