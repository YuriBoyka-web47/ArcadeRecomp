// SPDX-License-Identifier: GPL-3.0-only
// No game data. Build in C++17 with the same miniz object the launcher uses.
#include "ag_cps_pilot.h"
#include <cassert>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;
using namespace ag::pilot;
static std::string root;
extern "C" const char *plat_exe_dir(void) { return root.c_str(); }
static const char data[] = "tiny fixture";
static const char other[] = "second fixture";
static Part part(const char *bytes, size_t n)
{
    return {static_cast<uint32_t>(n), static_cast<uint32_t>(mz_crc32(0, (const unsigned char *)bytes, n))};
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    root = fs::absolute(argv[1]).generic_u8string();
    assert(fs::create_directory(root));
    const std::string file = root + "/test ZIP.ZIP";
    mz_zip_archive z{};
    assert(mz_zip_writer_init_file(&z, file.c_str(), 0));
    assert(mz_zip_writer_add_mem(&z, "test/a", data, sizeof data, 0));
    assert(mz_zip_writer_add_mem(&z, "test/b", other, sizeof other, 6));
    assert(mz_zip_writer_add_mem(&z, "dino.exe", "ignored", 7, 0));
    assert(mz_zip_writer_finalize_archive(&z));
    assert(mz_zip_writer_end(&z));
    Part expected[] = {part(other, sizeof other), part(data, sizeof data)};
    // Each title by itself: a good ZIP of other files is not a complete set of either
    const Title fixture{"fixture", "Test 1", 1, expected, 2};
    assert(validate(file, fixture) == Result::ready);
    const auto *dino = find("dino"), *ffight = find("ffight");
    assert(dino && ffight && dino->count == 16 && ffight->count == 12);
    assert(!find("ffightj") && !find("") && !find("../dino") && !find("fixture"));
    assert(need(*dino, validate(file, *dino)) == "complete World 930201 ZIP");
    assert(need(*ffight, validate(file, *ffight)) == "complete World, set 1 ZIP");
    assert(need(*ffight, Result::unavailable) == "accessible ffight.zip" && need(*dino, Result::corrupt) == "undamaged dino.zip");
    assert(entry(*dino) == "ag_dino_run_v1" && entry(*ffight) == "ag_ffight_run_v1");
    assert(!fs::exists(root + "/dino.exe"));
    ++expected[1].size;
    assert(validate(file, expected, 2) == Result::incomplete);
    --expected[1].size;
    expected[1].crc ^= 1;
    assert(validate(file, expected, 2) == Result::incomplete);
    expected[1].crc ^= 1;
    assert(validate(root + "/missing.zip", expected, 2) == Result::unavailable);
    assert(validate(root + "/version 2/blocked.zip", expected, 2) == Result::unavailable);
    assert(module(*dino).empty() && module(*ffight).empty());
    assert(need(*ffight, Result::ready) == "Arcade Games runtime");
    fs::create_directory(root + "/runtime");
    std::ofstream(root + "/runtime/ag-dino-v1.dll") << "presence test only";
    // One title's module does not make the other one ready
    assert(!module(*dino).empty() && module(*ffight).empty());
    std::ofstream(root + "/runtime/ag-ffight-v1.dll") << "presence test only";
    assert(need(*ffight, Result::ready).empty());
#ifndef _WIN32
    fs::create_symlink(file, root + "/alias.zip");
    assert(validate(root + "/alias.zip", expected, 2) == Result::unavailable);
#endif
    // Preserve the directory checksum and change the stored payload.
    std::ifstream in(file, std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(in)), {});
    in.close();
    auto at = bytes.find(data);
    assert(at != std::string::npos);
    bytes[at] ^= 1;
    std::ofstream(file, std::ios::binary) << bytes;
    assert(validate(file, expected, 2) == Result::corrupt);
    std::ofstream(file) << "not an archive";
    assert(validate(file, expected, 2) == Result::corrupt);
    std::cout << "PASS: ZIP content, completeness, corruption, two titles, module paths, isolation\n";
}
