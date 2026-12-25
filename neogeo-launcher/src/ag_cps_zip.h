// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ag_discovery.h"
#include "miniz.h"
#include <cstdint>
#include <memory>
#include <vector>

namespace ag::pilot {
struct Part { uint32_t size, crc; const char *name = ""; };
// other: a good ZIP, but of a release no module plays
enum class Result { ready, unavailable, incomplete, corrupt, other };

// The ZIP of a game and those its other files may be in (a "split" set keeps what it shares in its parent's ZIP).
// Only catalogued entries are read, into a bounded scratch buffer. miniz verifies the actual payload CRCs; a
// filename or a central-directory match is not sufficient.
class Zips {
    struct One {
        mz_zip_archive z{};
        bool open = false;
        std::vector<Part> parts;       // (name unused)
        std::vector<mz_uint> index;
        ~One() { if (open) mz_zip_reader_end(&z); }
    };
    std::vector<std::unique_ptr<One>> zips;
    std::vector<unsigned char> bytes;
public:
    static constexpr uint32_t part_limit = 32u << 20;
    Result add(const std::string &path)
    {
        namespace fs = std::filesystem;
        const auto file = discovery::checked(path);
        if (file.empty()) return Result::unavailable;
        const auto p = fs::u8path(file);
        std::error_code ec;
        if (discovery::fold(p.extension().u8string()) != ".zip" ||
            !fs::is_regular_file(p, ec) || fs::file_size(p, ec) > (256u << 20) || ec)
            return Result::unavailable;
        auto one = std::make_unique<One>();
        if (!mz_zip_reader_init_file(&one->z, file.c_str(), 0)) return Result::corrupt;
        one->open = true;
        const mz_uint count = mz_zip_reader_get_num_files(&one->z);
        if (count > 4096) return Result::corrupt;
        for (mz_uint i = 0; i < count; ++i) {
            mz_zip_archive_file_stat info{};
            if (!mz_zip_reader_file_stat(&one->z, i, &info)) return Result::corrupt;
            if (info.m_is_directory || !info.m_uncomp_size || info.m_uncomp_size > part_limit) continue;
            one->parts.push_back({uint32_t(info.m_uncomp_size), info.m_crc32});
            one->index.push_back(i);
        }
        zips.push_back(std::move(one));
        return Result::ready;
    }
    // first: only in the game's own ZIP
    bool has(const Part &p, bool first = false) const
    {
        for (const auto &one : zips) {
            for (const auto &q : one->parts) if (q.crc == p.crc && q.size == p.size) return true;
            if (first) return false;
        }
        return false;
    }
    bool read(const Part &p)
    {
        for (const auto &one : zips)
            for (size_t i = 0; i < one->parts.size(); ++i) {
                if (one->parts[i].crc != p.crc || one->parts[i].size != p.size) continue;
                bytes.resize(p.size);
                if (mz_zip_reader_extract_to_mem(&one->z, one->index[i], bytes.data(), bytes.size(), 0)) return true;
            }
        return false;
    }
};

// One list of files, all of them in these ZIPs. missing: the first that is not
inline Result validate(Zips &zips, const Part *parts, size_t total, const Part **missing = nullptr)
{
    for (size_t n = 0; n < total; ++n)
        if (!zips.has(parts[n])) { if (missing) *missing = &parts[n]; return Result::incomplete; }
    for (size_t n = 0; n < total; ++n) if (!zips.read(parts[n])) return Result::corrupt;
    return Result::ready;
}
}
