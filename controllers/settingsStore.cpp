#include "controllers/settingsStore.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>

static bool findValueStart(const std::string& s, const std::string& key, size_t& pos) {
    size_t k = s.find("\"" + key + "\"");
    if (k == std::string::npos) return false;
    size_t c = s.find(':', k);
    if (c == std::string::npos) return false;
    pos = c + 1;
    while (pos < s.size() && std::isspace((unsigned char)s[pos])) ++pos;
    return pos < s.size();
}

static bool readInt(const std::string& s, const std::string& key, int& out) {
    size_t p;
    if (!findValueStart(s, key, p)) return false;
    char* end = nullptr;
    long v = std::strtol(s.c_str() + p, &end, 10);
    if (end == s.c_str() + p) return false;
    out = (int)v;
    return true;
}

static bool readBool(const std::string& s, const std::string& key, bool& out) {
    size_t p;
    if (!findValueStart(s, key, p)) return false;
    if (s.compare(p, 4, "true") == 0)  { out = true;  return true; }
    if (s.compare(p, 5, "false") == 0) { out = false; return true; }
    return false;
}

bool settingsStore::load(ScreenSettings& out, const std::string& path) {
    std::ifstream f(path);
    if (!f) return false;
    std::stringstream ss; ss << f.rdbuf();
    const std::string text = ss.str();

    ScreenSettings tmp = out;
    int idx = tmp.presetIndex;
    bool ok = readInt(text, "presetIndex", idx);
    ok = readBool(text, "fullscreen", tmp.fullscreen) || ok;
    if (!ok) return false;

    int n = (int)resolutionPresets().size();
    tmp.presetIndex = std::clamp(idx, 0, n - 1);
    out = tmp;
    return true;
}

bool settingsStore::save(const ScreenSettings& s, const std::string& path) {
    std::ofstream f(path, std::ios::trunc);
    if (!f) return false;
    const auto& presets = resolutionPresets();
    int idx = std::clamp(s.presetIndex, 0, (int)presets.size() - 1);
    f << "{\n"
      << "  \"presetIndex\": " << idx << ",\n"
      << "  \"resolution\": \"" << presets[idx].w << "x" << presets[idx].h << "\",\n"
      << "  \"fullscreen\": " << (s.fullscreen ? "true" : "false") << "\n"
      << "}\n";
    return (bool)f;
}
