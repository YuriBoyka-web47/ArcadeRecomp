// SPDX-License-Identifier: GPL-3.0-only
// The words of a match that may reach a game played from its ZIP.
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace ag::pilot {

// What the launcher may add for a match, each word checked: a game gets nothing else. false: not one of these
inline bool match_words(int count, const char *const *words, std::vector<std::string> &out)
{
    auto only = [](const std::string &s, size_t least, size_t most, const char *more) {
        if (s.size() < least || s.size() > most) return false;
        for (unsigned char c : s) if (c >= 0x80 || (!isalnum(c) && !strchr(more, c))) return false;
        return true;
    };
    auto fits = [&](const std::string &name, const std::string &v) {
        if (name == "--host") return v.find_first_not_of("0123456789") == std::string::npos && v.size() >= 4 && v.size() <= 5 && atoi(v.c_str()) >= 1024 && atoi(v.c_str()) <= 65535;
        if (name == "--join") return only(v, 4, 16, "-") && v[0] != '-';
        if (name == "--net-service") return v == "off" || ((!v.rfind("https://", 0) || !v.rfind("http://", 0)) && only(v, 10, 200, ".:/_-"));
        if (name == "--net-relay") return v == "off";
        if (name == "--net-forward") return v == "on" || v == "off";
        if (name == "--net-name") {
            for (unsigned char c : v) if (c < 0x20 || c == 0x7f) return false;
            return !v.empty() && v.size() <= 64 && v[0] != '-';
        }
        if (name == "--features") {
            const std::string plain = v.substr(0, v.find(','));
            return plain.size() == 16 && !plain.rfind("online_players=", 0) && plain[15] >= '0' && plain[15] <= '2' && (v == plain || v == plain + ",-online_unlisted");
        }
        return false;
    };
    int sides = 0;
    for (int i = 0; i < count; ++i) {
        const std::string name = words[i];
        if (std::find(out.begin(), out.end(), name) != out.end()) return false;
        if (name == "--net-list") { out.push_back(name); continue; }
        if (i + 1 >= count || !fits(name, words[i + 1])) return false;
        sides += name == "--host" || name == "--join";
        out.insert(out.end(), {name, words[++i]});
    }
    return sides == 1;
}

} // namespace ag::pilot
