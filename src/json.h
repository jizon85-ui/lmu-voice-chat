// 작은 JSON 읽기/쓰기. 읽은 값을 그대로 다시 쓸 수 있도록 숫자, true, false, null은 원문 그대로 보관한다.
#pragma once
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

static inline std::string jstr(const std::string &t) {
    std::string o = "\"";
    for (unsigned char c : t) { if (c == '"' || c == '\\') { o += '\\'; o += (char)c; } else if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; } else o += (char)c; }
    return o + "\"";
}

struct Json {
    const std::string &s; size_t i = 0;
    explicit Json(const std::string &t) : s(t) {}
    void ws() { while (i < s.size() && isspace((unsigned char)s[i])) i++; }
    bool eat(char c) { ws(); if (i < s.size() && s[i] == c) { i++; return true; } return false; }
    unsigned hex4() { unsigned v = 0; for (int k = 0; k < 4 && i < s.size(); k++) v = v * 16 + (unsigned)strtol(std::string(1, s[i++]).c_str(), nullptr, 16); return v; }
    static void utf8(std::string &o, unsigned c) {
        if (c < 0x80) o += (char)c;
        else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
        else { o += (char)(0xF0 | c >> 18); o += (char)(0x80 | (c >> 12 & 63)); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
    }
    std::string str() {   // 여는 따옴표는 이미 읽은 상태
        std::string o;
        while (i < s.size() && s[i] != '"') {
            if (s[i] != '\\') { o += s[i++]; continue; }
            if (++i >= s.size()) break;
            char c = s[i++];
            if (c == 'n') o += '\n'; else if (c == 't') o += '\t'; else if (c == 'r') o += '\r';
            else if (c == 'b' || c == 'f') o += ' ';
            else if (c == 'u') {
                unsigned u = hex4();
                if (u >= 0xD800 && u < 0xDC00 && i + 1 < s.size() && s[i] == '\\' && s[i + 1] == 'u') { i += 2; unsigned lo = hex4(); u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00); }
                utf8(o, u);
            } else o += c;
        }
        i++; return o;
    }
    struct V {
        char t = 0; std::string s; std::vector<V> a; std::vector<std::pair<std::string, V>> o;
        const V &get(const char *k) const { static const V none; for (auto &p : o) if (p.first == k) return p.second; return none; }
        V *find(const char *k) { for (auto &p : o) if (p.first == k) return &p.second; return nullptr; }
        std::string dump() const {   // 다시 JSON 글자로
            if (t == 's') return jstr(s);
            if (t == 'n') return s.empty() ? "null" : s;
            if (t == 'a') { std::string r = "["; for (size_t k = 0; k < a.size(); k++) { if (k) r += ','; r += a[k].dump(); } return r + "]"; }
            if (t == 'o') { std::string r = "{"; for (size_t k = 0; k < o.size(); k++) { if (k) r += ','; r += jstr(o[k].first) + ":" + o[k].second.dump(); } return r + "}"; }
            return "null";
        }
    };
    V val(int depth = 0) {
        V v; ws(); if (i >= s.size() || depth > 40) return v;
        char c = s[i];
        if (c == '"') { i++; v.t = 's'; v.s = str(); }
        else if (c == '[') { i++; v.t = 'a'; if (!eat(']')) { do v.a.push_back(val(depth + 1)); while (eat(',')); eat(']'); } }
        else if (c == '{') {
            i++; v.t = 'o';
            if (!eat('}')) { do { if (!eat('"')) break; std::string k = str(); eat(':'); v.o.push_back({k, val(depth + 1)}); } while (eat(',')); eat('}'); }
        } else { v.t = 'n'; size_t b = i; while (i < s.size() && !strchr(",]} \t\r\n", s[i])) i++; v.s = s.substr(b, i - b); }
        return v;
    }
    void skip() {
        ws(); if (i >= s.size()) return;
        if (s[i] == '"') { i++; str(); return; }
        if (s[i] == '[' || s[i] == '{') {
            int depth = 0;
            while (i < s.size()) {
                char c = s[i++];
                if (c == '"') str(); else if (c == '[' || c == '{') depth++; else if ((c == ']' || c == '}') && --depth == 0) return;
            }
            return;
        }
        while (i < s.size() && s[i] != ',' && s[i] != ']' && s[i] != '}') i++;
    }
};
