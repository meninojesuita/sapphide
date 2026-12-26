#pragma once

#include <Geode/loader/Dirs.hpp>
#include <Geode/utils/file.hpp>
#include <atomic>
#include <cctype>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_set>

// Reads geode/config/geode.loader/hidden-mods.txt once per launch (one mod ID
// per line, lines starting with # are comments). Deliberately never logs, so
// it is safe to call from the logger and from the crash handler.
namespace geode::hidden_mods {
    // runtime switch: true = hide the mods in hidden-mods.txt (default on every
    // launch), false = show everything. Toggled by tapping the GD title.
    inline std::atomic<bool>& enabledFlag() {
        static std::atomic<bool> flag{true};
        return flag;
    }

    inline bool isEnabled() {
        return enabledFlag().load();
    }

    inline void setEnabled(bool on) {
        enabledFlag().store(on);
    }

    inline std::unordered_set<std::string> const& get() {
        static std::unordered_set<std::string> const ids = [] {
            std::unordered_set<std::string> out;
            try {
                auto path = dirs::getModConfigDir() / "geode.loader" / "hidden-mods.txt";
                auto content = utils::file::readString(path).unwrapOr(std::string());
                std::istringstream stream(content);
                std::string line;
                while (std::getline(stream, line)) {
                    while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) {
                        line.pop_back();
                    }
                    while (!line.empty() && std::isspace(static_cast<unsigned char>(line.front()))) {
                        line.erase(line.begin());
                    }
                    if (!line.empty() && line[0] != '#') {
                        out.insert(line);
                    }
                }
            }
            catch (...) {}
            return out;
        }();
        return ids;
    }

    inline bool contains(std::string const& id) {
        return isEnabled() && get().contains(id);
    }

    inline bool mentions(std::string_view text) {
        if (!isEnabled()) return false;
        for (auto const& id : get()) {
            if (!id.empty() && text.find(id) != std::string_view::npos) {
                return true;
            }
        }
        return false;
    }

    inline std::string scrub(std::string text) {
        if (!isEnabled()) return text;
        for (auto const& id : get()) {
            if (id.empty()) continue;
            size_t pos = 0;
            while ((pos = text.find(id, pos)) != std::string::npos) {
                text.replace(pos, id.size(), "<hidden>");
                pos += 8;
            }
        }
        return text;
    }
}
