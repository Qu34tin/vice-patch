#include "json.h"
#include <cctype>
#include <cstdlib>

namespace vp::update {
namespace {
constexpr int kDepth = 16;
constexpr size_t kMax = 64 * 1024;

struct Reader {
    const std::string& s;
    size_t i = 0;
    void space() { while (i < s.size() && isspace((unsigned char)s[i])) i++; }
    bool lit(const char* w) { size_t n = strlen(w); if (s.compare(i, n, w)) return false; i += n; return true; }

    bool string(std::string& out) {
        if (i >= s.size() || s[i] != '"') return false;
        for (i++; i < s.size(); i++) {
            char c = s[i];
            if (c == '"') { i++; return true; }
            if ((unsigned char)c < 0x20) return false;
            if (c != '\\') { out += c; continue; }
            if (++i >= s.size()) return false;
            switch (s[i]) {
            case '"': case '\\': case '/': out += s[i]; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u': {   // the manifest is plain ASCII; anything else is kept as a question mark
                if (i + 4 >= s.size()) return false;
                for (int k = 1; k <= 4; k++) if (!isxdigit((unsigned char)s[i + k])) return false;
                long cp = strtol(s.substr(i + 1, 4).c_str(), nullptr, 16);
                out += cp < 0x80 ? (char)cp : '?';
                i += 4;
                break;
            }
            default: return false;
            }
        }
        return false;
    }

    bool value(Json& v, int depth) {
        if (depth > kDepth) return false;
        space();
        if (i >= s.size()) return false;
        char c = s[i];
        if (c == '{') {
            v.kind = Json::Obj;
            i++; space();
            if (i < s.size() && s[i] == '}') { i++; return true; }
            for (;;) {
                space();
                std::string key;
                Json member;
                if (!string(key)) return false;
                space();
                if (i >= s.size() || s[i++] != ':' || !value(member, depth + 1)) return false;
                v.obj.emplace_back(std::move(key), std::move(member));
                space();
                if (i >= s.size()) return false;
                if (s[i] == ',') { i++; continue; }
                return s[i++] == '}';
            }
        }
        if (c == '[') {
            v.kind = Json::Arr;
            i++; space();
            if (i < s.size() && s[i] == ']') { i++; return true; }
            for (;;) {
                Json item;
                if (!value(item, depth + 1)) return false;
                v.arr.push_back(std::move(item));
                space();
                if (i >= s.size()) return false;
                if (s[i] == ',') { i++; continue; }
                return s[i++] == ']';
            }
        }
        if (c == '"') { v.kind = Json::Str; return string(v.str); }
        if (lit("true")) { v.kind = Json::Bool; v.b = true; return true; }
        if (lit("false")) { v.kind = Json::Bool; return true; }
        if (lit("null")) return true;
        if (c == '-' || isdigit((unsigned char)c)) {
            char* end = nullptr;
            v.num = strtod(s.c_str() + i, &end);
            if (end == s.c_str() + i) return false;
            v.kind = Json::Num;
            i = end - s.c_str();
            return true;
        }
        return false;
    }
};
}  // namespace

const Json* Json::get(const char* key) const {
    if (kind != Obj) return nullptr;
    for (const auto& m : obj) if (m.first == key) return &m.second;
    return nullptr;
}

bool parseJson(const std::string& text, Json& out) {
    if (text.size() > kMax) return false;
    Reader r{text};
    if (!r.value(out, 0)) return false;
    r.space();
    return r.i == text.size();
}
}  // namespace vp::update
