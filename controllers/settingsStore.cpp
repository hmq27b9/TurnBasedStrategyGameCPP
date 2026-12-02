//controllers/settingsStore.cpp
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

// Reads  "id": [a, b]
static bool readIntPair(const std::string& s, const std::string& key, int& a, int& b) {
    size_t p;
    if (!findValueStart(s, key, p) || s[p] != '[') return false;
    const char* c = s.c_str() + p + 1;
    char* end = nullptr;
    long va = std::strtol(c, &end, 10);
    if (end == c) return false;
    c = end;
    while (*c && (std::isspace((unsigned char)*c) || *c == ',')) ++c;
    long vb = std::strtol(c, &end, 10);
    if (end == c) return false;
    a = (int)va; b = (int)vb;
    return true;
}

bool settingsStore::load(ScreenSettings& out, KeyBindings& keys, const std::string& path) {
    std::ifstream f(path);
    if (!f) return false;
    std::stringstream ss; ss << f.rdbuf();
    const std::string text = ss.str();

    bool any = false;

    ScreenSettings tmp = out;
    int idx = tmp.presetIndex;
    if (readInt(text, "presetIndex", idx)) any = true;
    if (readBool(text, "fullscreen", tmp.fullscreen)) any = true;
    int rot = tmp.viewRotation;
    if (readInt(text, "viewRotation", rot)) { any = true; tmp.viewRotation = ((rot % 4) + 4) % 4; }
    int n = (int)resolutionPresets().size();
    tmp.presetIndex = std::clamp(idx, 0, n - 1);
    out = tmp;

    for (int i = 0; i < (int)Action::Count; ++i) {
        int a, b;
        if (!readIntPair(text, KeyBindings::actionId((Action)i), a, b)) continue;
        if (a < 0 || a > 400 || b < 0 || b > 400) continue;   // reject garbage
        keys.setRaw((Action)i, 0, a);
        keys.setRaw((Action)i, 1, b);
        any = true;
    }
    return any;
}

bool settingsStore::save(const ScreenSettings& s, const KeyBindings& keys,
                         const std::string& path) {
    std::ofstream f(path, std::ios::trunc);
    if (!f) return false;
    const auto& presets = resolutionPresets();
    int idx = std::clamp(s.presetIndex, 0, (int)presets.size() - 1);
    f << "{\n"
      << "  \"presetIndex\": " << idx << ",\n"
      << "  \"resolution\": \"" << presets[idx].w << "x" << presets[idx].h << "\",\n"
      << "  \"fullscreen\": " << (s.fullscreen ? "true" : "false") << ",\n"
      << "  \"viewRotation\": " << (((s.viewRotation % 4) + 4) % 4) << ",\n"
      << "  \"keys\": {\n";
    for (int i = 0; i < (int)Action::Count; ++i) {
        f << "    \"" << KeyBindings::actionId((Action)i) << "\": ["
          << keys.get((Action)i, 0) << ", " << keys.get((Action)i, 1) << "]"
          << (i + 1 < (int)Action::Count ? "," : "") << "\n";
    }
    f << "  }\n}\n";
    return (bool)f;
}
