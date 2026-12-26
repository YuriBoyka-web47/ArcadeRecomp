// SPDX-License-Identifier: GPL-3.0-only
#include "ag_bios.h"
#include "ag_paths.h"
#include "miniz.h"
#include <cstring>
#include <filesystem>
#include <fstream>

namespace ag::bios {
namespace fs = std::filesystem;
/* The sizes and checksums are the ones the engines themselves know their files by (the place is named at each). */
const std::vector<File> all = {
    /* Gearcoleco, src/Adam.cpp: "OS-7" */
    { "coleco", "colecovision.rom", 8192, 0x3aa93ef3, true, "ColecoVision BIOS" },
    /* a free one that takes its place (ColecoJam BIOS 4, MIT licence): the engine takes any, and says so in its log.
       Of several lines with one name the upper one is the better file: it is not given up for a lower one */
    { "coleco", "colecovision.rom", 8192, 0x5b26d420, true, "ColecoJam BIOS, a free one for the ColecoVision" },
    /* vecx: the three it was built with before (bios/system.bin, fast.bin, skip.bin); scripts/cores/vecx */
    { "vectrex", "vectrex.bin", 8192, 0xba13fb57, true, "Vectrex system ROM" },
    { "vectrex", "vectrex.bin", 8192, 0xa6e4dac4, true, "Vectrex system ROM" },
    { "vectrex", "vectrex.bin", 8192, 0x9bfab37d, true, "Vectrex system ROM" },
    /* Handy, lynx/system.cpp: without it the engine starts the game itself */
    { "lynx", "lynxboot.img", 512, 0x0d973c9d, false, "Atari Lynx boot ROM" },
    /* BlastEm, 32x.c and libblastem.c: the three of the 32X (MAME 0.289 knows them by the same sizes and checksums) */
    { "32x", "32X_M_BIOS.bin", 2048, 0xdd9c46b8, true, "32X BIOS" },
    { "32x", "32X_S_BIOS.bin", 1024, 0xbfda1fe5, true, "32X BIOS" },
    { "32x", "32X_G_BIOS.bin", 256, 0x5c12eae8, true, "32X BIOS" },
    /* Beetle PCE: the System Card 3, of Japan or of the USA (MAME 0.289, hash/pce.xml and tg16.xml: scdsys) */
    { "pcecd", "syscard3.pce", 262144, 0x6d9a73ef, true, "PC Engine Super System Card 3" },
    { "pcecd", "syscard3.pce", 262144, 0x2b5b75fe, true, "PC Engine Super System Card 3" },
    /* Yabause, libretro.c: with one the games start as on the machine, without it the engine starts them itself
       (MAME 0.289: saturn, saturnjp) */
    { "saturn", "saturn_bios.bin", 524288, 0x224b752c, false, "Saturn BIOS" },
    { "saturn", "saturn_bios.bin", 524288, 0x4afcf0fa, false, "Saturn BIOS" },
    { "saturn", "saturn_bios.bin", 524288, 0xf90f0089, false, "Saturn BIOS" },
    { "saturn", "saturn_bios.bin", 524288, 0x2aba43c2, false, "Saturn BIOS" },
    { "saturn", "saturn_bios.bin", 524288, 0xb3c63c25, false, "Saturn BIOS" },
};

std::string folder() { return paths::data() + "/engines/system"; }
static std::string place(const File &f) { return folder() + "/" + f.name; }
static bool there(const File &f)
{
    std::error_code x;
    const auto n = fs::file_size(fs::u8path(place(f)), x);
    if (x) return false;
    for (const auto &o : all) if (!strcmp(o.machine, f.machine) && !strcmp(o.name, f.name) && o.size == n) return true;
    return false;
}
static const File *known(uint64_t size, uint32_t crc)
{
    for (const auto &f : all) if (f.size == size && f.crc == crc) return &f;
    return nullptr;
}
static bool keep(const File &f, const void *data, size_t n)
{
    if (there(f)) {   /* (one is kept already: it stays, unless this one is the better file) */
        std::ifstream in(fs::u8path(place(f)), std::ios::binary);
        const std::vector<char> b((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        const File *has = known(b.size(), (uint32_t)mz_crc32(MZ_CRC32_INIT, (const unsigned char *)b.data(), b.size()));
        if (!has || strcmp(has->machine, f.machine) || has <= &f) return true;
    }
    std::error_code x;
    const fs::path to = fs::u8path(place(f)), part = fs::u8path(place(f) + ".part");
    fs::create_directories(to.parent_path(), x);
    { std::ofstream o(part, std::ios::binary); if (!o.write((const char *)data, (std::streamsize)n)) return false; }
    fs::remove(to, x);
    x.clear();
    fs::rename(part, to, x);
    if (x) { fs::remove(part, x); return false; }
    return true;
}

bool take(const std::string &file, uint64_t size, std::string *what)
{
    const std::string name = fs::u8path(file).filename().u8string();
    const size_t dot = name.rfind('.');
    std::string x = dot == name.npos ? "" : name.substr(dot + 1);
    for (auto &c : x) c = (char)tolower((unsigned char)c);
    if (x == "zip") {
        if (size > 24u << 20) return false;      /* (the biggest of them is 4 MB) */
        mz_zip_archive z;
        memset(&z, 0, sizeof z);
        if (!mz_zip_reader_init_file(&z, file.c_str(), 0)) return false;
        const mz_uint files = mz_zip_reader_get_num_files(&z);
        int kept = 0, others = 0;
        for (mz_uint i = 0; i < files && files <= 64; i++) {
            mz_zip_archive_file_stat s;
            if (!mz_zip_reader_file_stat(&z, i, &s) || s.m_is_directory) continue;
            const File *f = known(s.m_uncomp_size, s.m_crc32);   /* (as the ZIP's own list says: nothing is unpacked to find out) */
            if (!f) { others++; continue; }
            std::vector<uint8_t> b((size_t)s.m_uncomp_size);
            if (!mz_zip_reader_extract_to_mem(&z, i, b.data(), b.size(), 0) || (uint32_t)mz_crc32(MZ_CRC32_INIT, b.data(), b.size()) != f->crc || !keep(*f, b.data(), b.size())) { others++; continue; }
            if (what && !kept) *what = f->what;
            kept++;
        }
        mz_zip_reader_end(&z);
        return kept && !others;                  /* (with other files in it, it may be a game as well: the list goes on with it) */
    }
    bool may = false;
    for (const auto &f : all) may = may || f.size == size;
    if (!may) return false;
    std::ifstream in(fs::u8path(file), std::ios::binary);
    std::vector<uint8_t> b((size_t)size);
    if (!in.read((char *)b.data(), (std::streamsize)b.size())) return false;
    const File *f = known(size, (uint32_t)mz_crc32(MZ_CRC32_INIT, b.data(), b.size()));
    if (!f || !keep(*f, b.data(), b.size())) return false;
    if (what) *what = f->what;
    return true;
}

std::string lack(const std::string &machine)
{
    std::string what, names;   /* "32X BIOS (32X_M_BIOS.bin, 32X_G_BIOS.bin)": every file that is still missing, each name once */
    for (const auto &f : all) {
        if (!f.needed || machine != f.machine || there(f) || (", " + names + ",").find(std::string(", ") + f.name + ",") != std::string::npos) continue;
        if (what.empty()) what = f.what;
        names += (names.empty() ? "" : ", ") + std::string(f.name);
    }
    return what.empty() ? "" : what + " (" + names + ")";
}
void mark(const std::string &machine, std::string &need)
{
    for (const auto &f : all) if (f.needed && machine == f.machine) { need = lack(machine); return; }
}
}
