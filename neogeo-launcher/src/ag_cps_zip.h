// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ag_discovery.h"
#include "miniz.h"
#include <cstdint>
#include <vector>

namespace ag::pilot {
struct Part { uint32_t size, crc; };
enum class Result { ready, unavailable, incomplete, corrupt };

// Read only catalogued entries into a bounded scratch buffer. miniz verifies
// actual payload CRCs; a filename or a central-directory match is not sufficient.
inline Result validate(const std::string &path, const Part *parts, size_t total)
{
    namespace fs = std::filesystem;
    auto file = discovery::checked(path);
    if (file.empty()) return Result::unavailable;
    const auto p = fs::u8path(file);
    std::error_code ec;
    if (discovery::fold(p.extension().u8string()) != ".zip" ||
        !fs::is_regular_file(p, ec) || fs::file_size(p, ec) > (64u << 20) || ec)
        return Result::unavailable;
    mz_zip_archive z{};
    if (!mz_zip_reader_init_file(&z, file.c_str(), 0)) return Result::corrupt;
    struct Close { mz_zip_archive *z; ~Close() { mz_zip_reader_end(z); } } close{&z};
    if (mz_zip_reader_get_num_files(&z) > 512) return Result::corrupt;
    std::vector<unsigned char> bytes;
    std::vector<bool> seen(total);
    size_t count = 0;
    for (mz_uint i = 0; i < mz_zip_reader_get_num_files(&z); ++i) {
        mz_zip_archive_file_stat info{};
        if (!mz_zip_reader_file_stat(&z, i, &info)) return Result::corrupt;
        if (info.m_is_directory) continue;
        for (size_t n = 0; n < total; ++n) {
            if (seen[n] || info.m_crc32 != parts[n].crc || info.m_uncomp_size != parts[n].size) continue;
            if (!parts[n].size || parts[n].size > 524288) return Result::corrupt;
            bytes.resize(parts[n].size);
            if (!mz_zip_reader_extract_to_mem(&z, i, bytes.data(), bytes.size(), 0)) return Result::corrupt;
            seen[n] = true;
            ++count;
            break;
        }
    }
    return count == total ? Result::ready : Result::incomplete;
}
}
