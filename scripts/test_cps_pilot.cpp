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
    assert(validate(file, expected) == Result::ready);
    assert(need(validate(file, dino)) == "complete World 930201 ZIP");
    assert(!fs::exists(root + "/dino.exe"));
    ++expected[1].size;
    assert(validate(file, expected) == Result::incomplete);
    --expected[1].size;
    expected[1].crc ^= 1;
    assert(validate(file, expected) == Result::incomplete);
    expected[1].crc ^= 1;
    assert(validate(root + "/missing.zip", expected) == Result::unavailable);
    assert(validate(root + "/version 2/blocked.zip", expected) == Result::unavailable);
    assert(module().empty());
    fs::create_directory(root + "/runtime");
    std::ofstream(root + "/runtime/ag-dino-v1.dll") << "presence test only";
    assert(!module().empty());
#ifndef _WIN32
    fs::create_symlink(file, root + "/alias.zip");
    assert(validate(root + "/alias.zip", expected) == Result::unavailable);
#endif
    // Preserve the directory checksum and change the stored payload.
    std::ifstream in(file, std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(in)), {});
    in.close();
    auto at = bytes.find(data);
    assert(at != std::string::npos);
    bytes[at] ^= 1;
    std::ofstream(file, std::ios::binary) << bytes;
    assert(validate(file, expected) == Result::corrupt);
    std::ofstream(file) << "not an archive";
    assert(validate(file, expected) == Result::corrupt);
    std::cout << "PASS: ZIP content, completeness, corruption, module path, isolation\n";
}
