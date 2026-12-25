// SPDX-License-Identifier: GPL-3.0-only
#include "ag_engines.h"
#include "ag_paths.h"
#include "miniz.h"
#include <libchdr/chd.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include <unordered_map>
#ifdef _WIN32
#include <windows.h>
#endif

namespace ag::engines {
namespace fs = std::filesystem;
const std::vector<Engine> all = {
    { "mame", "MAME", "0.289", "arcade games of other boards",
      "https://github.com/mamedev/mame/releases/download/mame0289/mame0289b_x64.exe",
      "a1aa7912168c9d1b05e611906bc21b8b9be3935822aead36d12a1da363150b7d", "mame.exe", 84 },
    { "dolphin", "Dolphin", "2612", "Wii and GameCube games",
      "https://dl.dolphin-emu.org/releases/2612/dolphin-2612-x64.7z",
      "fc5a702ef369a822cd29c61e114ee36499ad747fe7acdc439bc2a907e890f5ad", "Dolphin-x64/Dolphin.exe", 20 },
};
const Engine *find(const std::string &id)
{
    for (const auto &e : all) if (id == e.id) return &e;
    return nullptr;
}
static std::string root() { return paths::data() + "/engines"; }
std::string folder(const Engine &e) { return root() + "/" + e.id + "-" + e.version; }
std::string saves(const Engine &e) { return root() + "/" + e.id + "-saves"; }
static bool there(const std::string &p) { std::error_code x; return fs::exists(fs::u8path(p), x); }
static std::string list_file(const Engine &e) { return folder(e) + "/arcade-games.tsv"; }
bool installed(const Engine &e) { return there(folder(e) + "/" + e.program) && (strcmp(e.id, "mame") || there(list_file(e))); }

static std::string core() { return paths::package() + "/cores/pcsx_rearmed_libretro.dll"; }
bool ready(const std::string &id) { const auto *e = find(id); return e ? installed(*e) : id == "ps1" && there(core()); }
std::string name(const std::string &id) { const auto *e = find(id); return e ? e->name : id == "ps1" ? "PCSX ReARMed" : id; }
bool remove(const Engine &e)
{
    std::error_code x;
    fs::rename(fs::u8path(folder(e)), fs::u8path(folder(e) + ".old"), x);   /* (not while one of its files is in use) */
    if (x) return false;
    fs::remove_all(fs::u8path(folder(e) + ".old"), x);
    return true;
}
static std::string home(const std::string &id) { return root() + "/" + id + "-saves"; }
std::string log(const std::string &id) { std::error_code x; fs::create_directories(fs::u8path(home(id)), x); return home(id) + "/last game.log"; }
bool kept(const std::string &id, const std::string &set)
{
    return id == "mame" ? there(home(id) + "/states/" + set + "/auto.sta") : id == "ps1" && there(home(id) + "/" + set + "/auto.state");
}

/* ---- SHA-256 (FIPS 180-4) ---- */
struct Sha {
    uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    uint8_t left[64];
    size_t n = 0;
    uint64_t bytes = 0;
    static uint32_t r(uint32_t x, int k) { return x >> k | x << (32 - k); }
    void block(const uint8_t *p)
    {
        static const uint32_t K[64] = {
            0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
            0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
            0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
            0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
        uint32_t w[64], v[8];
        for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[i * 4] << 24 | p[i * 4 + 1] << 16 | p[i * 4 + 2] << 8 | p[i * 4 + 3];
        for (int i = 16; i < 64; i++) w[i] = w[i - 16] + w[i - 7] + (r(w[i - 15], 7) ^ r(w[i - 15], 18) ^ w[i - 15] >> 3) + (r(w[i - 2], 17) ^ r(w[i - 2], 19) ^ w[i - 2] >> 10);
        memcpy(v, h, sizeof v);
        for (int i = 0; i < 64; i++) {
            const uint32_t a = v[7] + (r(v[4], 6) ^ r(v[4], 11) ^ r(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
            const uint32_t b = (r(v[0], 2) ^ r(v[0], 13) ^ r(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
            memmove(v + 1, v, 7 * sizeof *v);
            v[4] += a; v[0] = a + b;
        }
        for (int i = 0; i < 8; i++) h[i] += v[i];
    }
    void add(const uint8_t *p, size_t k)
    {
        bytes += k;
        while (k) {
            const size_t c = std::min(k, sizeof left - n);
            memcpy(left + n, p, c); n += c; p += c; k -= c;
            if (n == sizeof left) { block(left); n = 0; }
        }
    }
    std::string end()
    {
        const uint64_t bits = bytes * 8;
        const uint8_t one = 0x80, zero = 0;
        add(&one, 1);
        while (n != 56) add(&zero, 1);
        uint8_t len[8];
        for (int i = 0; i < 8; i++) len[i] = (uint8_t)(bits >> (56 - i * 8));
        add(len, 8);
        char out[65];
        for (int i = 0; i < 8; i++) snprintf(out + i * 8, 9, "%08x", h[i]);
        return out;
    }
};
static std::string sha_of(const std::string &file)
{
    std::ifstream f(fs::u8path(file), std::ios::binary);
    if (!f) return "";
    Sha s;
    std::vector<char> b(1 << 20);
    while (f.read(b.data(), (std::streamsize)b.size()) || f.gcount()) s.add((const uint8_t *)b.data(), (size_t)f.gcount());
    return s.end();
}

/* ---- MAME's own list, made short: one line for each arcade game ----
   set, title, year, maker, players, state, the set whose files it also uses, the checksums of its own files and of those,
   and 1 when MAME can save the game where it is */
static std::string attribute(const std::string &line, const char *name)
{
    const std::string key = std::string(" ") + name + "=\"";
    const size_t a = line.find(key);
    if (a == std::string::npos) return "";
    const size_t b = line.find('"', a + key.size());
    return b == std::string::npos ? "" : line.substr(a + key.size(), b - a - key.size());
}
static std::string plain(std::string s)
{
    static const std::pair<const char *, const char *> marks[] = { { "&lt;", "<" }, { "&gt;", ">" }, { "&quot;", "\"" }, { "&apos;", "'" }, { "&amp;", "&" } };
    for (auto &m : marks) for (size_t p; (p = s.find(m.first)) != std::string::npos;) s.replace(p, strlen(m.first), m.second);
    std::replace(s.begin(), s.end(), '\t', ' ');
    return s;
}
static std::string between(const std::string &line)
{
    const size_t a = line.find('>'), b = line.rfind("</");
    return a == std::string::npos || b == std::string::npos || b <= a ? "" : plain(line.substr(a + 1, b - a - 1));
}
static bool make_list(const std::string &xml, const std::string &to)
{
    std::ifstream in(fs::u8path(xml));
    std::ofstream out(fs::u8path(to + ".new"), std::ios::binary);
    if (!in || !out) return false;
    std::string line, set, title, year, maker, players, state, also, own, others;
    bool take = false, coins = false, keeps = false;
    int games = 0;
    while (std::getline(in, line)) {
        const size_t t = line.find('<');
        if (t == std::string::npos) continue;
        const char *tag = line.c_str() + t;
        if (!strncmp(tag, "<machine ", 9)) {
            set = attribute(line, "name"); also = attribute(line, "romof");
            take = attribute(line, "isdevice") != "yes" && attribute(line, "isbios") != "yes" && attribute(line, "runnable") != "no" && attribute(line, "ismechanical") != "yes";
            title = year = maker = players = state = own = others = "";
            coins = false;
        } else if (!take) continue;
        else if (!strncmp(tag, "<description>", 13)) title = between(line);
        else if (!strncmp(tag, "<year>", 6)) year = between(line);
        else if (!strncmp(tag, "<manufacturer>", 14)) maker = between(line);
        else if (!strncmp(tag, "<rom ", 5)) {
            const std::string crc = attribute(line, "crc");
            if (crc.empty() || attribute(line, "status") == "nodump" || attribute(line, "optional") == "yes" || !attribute(line, "bios").empty()) continue;
            auto &where = attribute(line, "merge").empty() ? own : others;
            where += (where.empty() ? "" : ",") + crc;
        } else if (!strncmp(tag, "<input ", 7)) { players = attribute(line, "players"); coins = !attribute(line, "coins").empty(); }
        else if (!strncmp(tag, "<driver ", 8)) { state = attribute(line, "status"); keeps = attribute(line, "savestate") == "supported"; }
        else if (!strncmp(tag, "</machine>", 10)) {
            if (coins && !own.empty()) {   /* (one with no files of its own is a board without a game, or the same game in another cabinet) */
                out << set << '\t' << title << '\t' << year << '\t' << maker << '\t' << players << '\t' << state << '\t' << also << '\t' << own << '\t' << others << '\t' << keeps << '\n';
                games++;
            }
            take = false;
        }
    }
    out.close();
    if (games < 1000) { std::error_code x; fs::remove(fs::u8path(to + ".new"), x); return false; }
    return !plat_rename((to + ".new").c_str(), to.c_str());
}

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
    /* how much of each set is in the ZIP: all of its own files first, then the most files, then the ZIP's name */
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
        const double score = (part >= 1 ? 1000 : part * 100) + n + (s->first == called ? 2000 : 0) + (s->second.also.empty() ? 0.5 : 0);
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
        if (x != ".iso" && there(fs::path(p).replace_extension(".cue").u8string())) return false;   /* (its .cue is the game) */
        is = playstation_track(file);
    }
    if (!is) return false;
    m = {};
    m.engine = "ps1";
    m.title = p.stem().u8string();
    std::replace(m.title.begin(), m.title.end(), '_', ' ');
    for (unsigned char c : m.title) m.set += isalnum(c) || c >= 0x80 ? (char)c : '_';
    m.players = 2;
    return true;
}
bool disc(const std::string &file, Match &m)
{
    const std::string x = lower(fs::u8path(file).extension().u8string());
    static const std::set<std::string> wii = { ".iso", ".gcm", ".rvz", ".wia", ".wbfs", ".ciso", ".dol" }, ps = { ".cue", ".bin", ".img", ".iso", ".chd", ".pbp" };
    return (wii.count(x) && nintendo_disc(file, m)) || (ps.count(x) && playstation_disc(file, m));
}

/* ---- fetching ---- */
static std::thread g_worker;
static std::atomic<bool> g_busy{false}, g_stop{false}, g_done{false};
static std::mutex g_said;
static std::string g_now, g_error, g_id;
static void say(const std::string &s) { const std::lock_guard<std::mutex> l(g_said); g_now = s; }
std::string progress() { const std::lock_guard<std::mutex> l(g_said); return g_busy ? g_now : ""; }
static int run(const std::vector<std::string> &words, const std::string &log, const std::function<void()> &meanwhile = nullptr)
{
    std::vector<const char *> a;
    for (const auto &w : words) a.push_back(w.c_str());
    a.push_back(nullptr);
    plat_proc *p = plat_spawn(a.data(), log.empty() ? nullptr : log.c_str(), PLAT_NO_WINDOW | (log.empty() ? PLAT_OUT_NULL : 0));
    if (!p) return -1;
    int code = -1;
    while (!plat_poll(p, &code)) {
        if (g_stop) { plat_stop(p); code = -2; break; }
        if (meanwhile) meanwhile();
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
    }
    plat_free(p);
    return code;
}
static std::string windows_tool(const char *name)
{
#ifdef _WIN32
    char dir[MAX_PATH];
    if (const UINT n = GetSystemDirectoryA(dir, sizeof dir); n && n < sizeof dir) return std::string(dir) + "/" + name + ".exe";
#endif
    return name;
}
static std::string fetch(const Engine &e)
{
    std::error_code x;
    const std::string to = folder(e), part = root() + "/" + e.id + ".download", fresh = to + ".new";
    fs::create_directories(fs::u8path(root()), x);
    if (const auto room = fs::space(fs::u8path(root()), x); !x && room.available < (uint64_t)1500 << 20) return "There is not enough room on the drive (1.5 GB is needed while it is unpacked).";
    if (sha_of(part) != e.sha256) {
        const int code = run({ windows_tool("curl"), "-sSfL", "--proto", "=https", "--proto-redir", "=https", "--retry", "2", "--connect-timeout", "20", "-o", part, e.url }, "", [&]() {
            std::error_code y;
            const auto n = fs::file_size(fs::u8path(part), y);
            if (!y) say("Getting " + std::string(e.name) + ": " + std::to_string(n >> 20) + " of " + std::to_string(e.megabytes) + " MB");
        });
        if (g_stop) return "stopped";
        if (code) { fs::remove(fs::u8path(part), x); return std::string(e.name) + " could not be fetched. Is this PC on the internet?"; }
        say("Checking " + std::string(e.name));
        if (sha_of(part) != e.sha256) { fs::remove(fs::u8path(part), x); return "What came is not the " + std::string(e.name) + " its makers published. It was thrown away. Try again."; }
    }
    say("Unpacking " + std::string(e.name));
    fs::remove_all(fs::u8path(fresh), x);
    fs::create_directories(fs::u8path(fresh), x);
    std::vector<std::string> words = { windows_tool("tar"), "-xf", part, "-C", fresh };
    if (!strcmp(e.id, "mame"))   /* (what only its developers use) */
        for (const char *no : { "mame.sym", "castool.exe", "chdman.exe", "floptool.exe", "imgtool.exe", "jedutil.exe", "ldresample.exe", "ldverify.exe", "nltool.exe", "nlwav.exe", "romcmp.exe", "unidasm.exe", "docs", "hash" })
            words.insert(words.end(), { "--exclude", no });
    if (run(words, "") || !there(fresh + "/" + e.program)) { fs::remove_all(fs::u8path(fresh), x); return g_stop ? "stopped" : std::string(e.name) + " could not be unpacked."; }
    if (!strcmp(e.id, "mame")) {
        say("Reading MAME's list of games");
        const std::string xml = fresh + "/list.xml";
        const bool ok = !run({ fresh + "/" + e.program, "-listxml" }, xml) && make_list(xml, fresh + "/arcade-games.tsv");
        fs::remove(fs::u8path(xml), x);
        if (!ok) { fs::remove_all(fs::u8path(fresh), x); return g_stop ? "stopped" : "MAME does not start on this PC."; }
    }
    fs::remove_all(fs::u8path(to), x);
    fs::rename(fs::u8path(fresh), fs::u8path(to), x);
    if (x) return std::string(e.name) + " could not be put in its folder.";
    fs::remove(fs::u8path(part), x);
    return "";
}
bool get(const Engine &e)
{
    if (g_busy) return false;
    if (g_worker.joinable()) g_worker.join();
    g_busy = true; g_stop = false; g_done = false; g_id = e.id;
    say("Getting " + std::string(e.name));
    g_worker = std::thread([&e]() {
        const std::string error = fetch(e);
        { const std::lock_guard<std::mutex> l(g_said); g_error = error; }
        g_busy = false; g_done = true;
    });
    return true;
}
bool finished(std::string &error, std::string &id)
{
    if (!g_done.exchange(false)) return false;
    if (g_worker.joinable()) g_worker.join();
    const std::lock_guard<std::mutex> l(g_said);
    error = g_error; id = g_id;
    return true;
}
void stop() { g_stop = true; if (g_worker.joinable()) g_worker.join(); }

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
/* the game's last screen is its picture in the library: taken a while after the start, and when the game is closed */
static const char mame_picture[] =
    "local function take()\n"
    "    for _, s in pairs(manager.machine.screens) do s:snapshot(\"last/\" .. manager.machine.system.name .. \".png\") return end\n"
    "end\n"
    "at_the_end = emu.add_machine_stop_notifier(take)\n"
    "emu.wait(20)\n"
    "take()\n";
std::vector<std::string> command(const std::string &engine, const std::string &set, const std::string &file, bool fullscreen, bool go_on)
{
    if (!ready(engine)) return {};
    if (engine == "ps1") {
        std::vector<std::string> a = { plat_exe_path(), "--ag-core", core(), file, home(engine), set };
        if (fullscreen) a.push_back("--fullscreen");
        if (go_on) a.push_back("--continue");
        return a;
    }
    const auto *e = find(engine);
    const std::string own = saves(*e), base = folder(*e);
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
    while (engine == "mame" && std::getline(f, line)) {
        if (line.find("NOT FOUND") != std::string::npos && first.empty()) first = line.substr(0, line.find(' '));
        if (line.find("required files are missing") != std::string::npos) return "Files of the game are missing" + (first.empty() ? "" : ", first " + first) + ". Its ZIP is not the whole set for this MAME, or it needs a second ZIP beside it.";
    }
    return "";
}
std::string picture(const std::string &engine, const std::string &set)
{
    if (engine == "ps1") return home(engine) + "/" + set + "/picture.bmp";
    if (engine != "mame") return "";
    std::error_code x;
    std::string newest = home(engine) + "/pictures/last/" + set + ".png";
    if (there(newest)) return newest;
    newest.clear();
    fs::file_time_type at{};
    for (const auto &p : fs::directory_iterator(fs::u8path(home(engine) + "/pictures/" + set), x))
        if (p.path().extension() == ".png") { const auto t = p.last_write_time(x); if (newest.empty() || t > at) { newest = p.path().u8string(); at = t; } }
    return newest;
}
}
