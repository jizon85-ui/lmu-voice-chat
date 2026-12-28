// 말로 한 피트 명령을 해석해서 게임의 피트 메뉴(JSON)에 반영한다.
// Windows에 의존하지 않으므로 tests/pit_test.cpp로 따로 시험할 수 있다. 글자는 모두 UTF-8이다.
//
// 게임의 피트 메뉴는 줄의 목록이다: [{"name":"FL TIRE:","currentSetting":0,"settings":[{"text":"No Change"},...]},...]
// 읽은 목록에서 currentSetting만 바꿔서 통째로 돌려보낸다. 다른 줄과 모르는 항목은 읽은 그대로 둔다.
#pragma once
#include "json.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>

struct PitAsk {
    int fuel = 0;                  // 0 말하지 않음, 1 숫자, 2 가득
    double fuelNum = 0; char fuelUnit = 0;   // 'L' 리터, '%' 퍼센트, 'p' 랩 수(지원하지 않음), 0 단위 없음
    int tyres = -1;                // -1 말하지 않음, 0 그대로, 1 교체
    int corners = 15;              // 교체할 자리. 1 앞 왼쪽, 2 앞 오른쪽, 4 뒤 왼쪽, 8 뒤 오른쪽
    int compound = -1;             // 0 소프트, 1 미디엄, 2 하드, 3 웻
    bool fresh = false;            // "새 타이어", "100%"처럼 새것을 분명히 말했는가
    int repair = -1;               // -1 말하지 않음, 0 안 함, 1 함
    bool any() const { return fuel || tyres >= 0 || repair >= 0; }
};

namespace pit {
typedef std::initializer_list<const char *> Keys;
static inline bool alpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
static inline std::string lower(std::string s) { for (char &c : s) if (c >= 'A' && c <= 'Z') c = (char)(c + 32); return s; }
// 영어 낱말은 낱말의 첫머리에서만 찾는다 ("entire"의 tire는 찾지 않는다)
static inline size_t find(const std::string &s, const char *k, size_t from = 0) {
    for (size_t p = s.find(k, from); p != std::string::npos; p = s.find(k, p + 1))
        if (!alpha(k[0]) || p == 0 || !alpha(s[p - 1])) return p;
    return std::string::npos;
}
static inline bool has(const std::string &s, Keys keys) { for (auto *k : keys) if (find(s, k) != std::string::npos) return true; return false; }

static const Keys FUEL = {"기름", "연료", "주유", "급유", "휘발유", "에너지", "fuel", "energy", "petrol"};
static const Keys TYRE = {"타이어", "타이아", "tire", "tyre"};
static const Keys REPAIR = {"수리", "리페어", "고쳐", "고치", "repair", "fix"};
// 그 낱말 뒤에 오는 부정 (한국어는 뒤에, 영어는 앞뒤에 온다)
static const Keys NOT_AFTER = {"그대로", "유지", "안 갈", "안갈", "갈지", "교체 안", "교체안", "교체하지", "교체 하지", "바꾸지", "안 바꿔", "안바꿔", "안 바꾸", "안바꾸",
                               "말고", "빼고", "없이", "필요 없", "필요없", "놔둬", "놔두", "냅둬", "하지 마", "하지마", "안 해", "안해", "안 함", "안함", "안 넣", "안넣", "넣지",
                               "고치지", "no change", "stay", "unchanged", "as is", "as they are", "don't change", "dont change", "not change"};
static const Keys NOT_BEFORE = {"no ", "not ", "don't ", "dont ", "keep ", "without ", "leave ", "skip ", "same "};
static const Keys CHANGE = {"교체", "갈", "바꿔", "바꾸", "바꿀", "새 ", "새걸", "새거", "새로", "신품", "new", "change", "swap", "fresh", "replace", "put on"};

struct Hit { size_t pos, len; int cat; };   // cat: 0 연료, 1 타이어, 2 수리

// 숫자 하나: 값과 그 뒤의 단위
struct Num { double v; char unit; bool count; size_t pos = 0, end = 0; };
static inline char unitAt(const std::string &s, size_t p, bool &count, size_t *end = nullptr) {
    while (p < s.size() && s[p] == ' ') p++;
    const char *hit = nullptr;
    auto at = [&](const char *k) { if (s.compare(p, strlen(k), k) == 0) { hit = k; return true; } return false; };
    struct Done { size_t *e; size_t &p; const char *&h; ~Done() { if (e && h) *e = p + strlen(h); } } done{end, p, hit};
    count = false;
    if (at("%") || at("퍼센트") || at("퍼") || at("프로") || at("percent")) return '%';
    if (at("리터") || at("liter") || at("litre") || ((at("l") || at("ℓ")) && (p + 1 >= s.size() || !alpha(s[p + 1])))) return 'L';
    if (at("랩") || at("바퀴") || at("lap")) return 'p';
    hit = nullptr;
    if (at("개") || at("짝") || at("본") || at("번") || at("tire") || at("tyre") || at("new t")) count = true;
    return 0;
}
// 한자어 수사(오십, 백이십 등)를 숫자로. 단위 바로 앞에 있을 때만 쓴다
static inline bool koNumber(const std::string &w, double &out) {
    static const char *D[] = {"영", "일", "이", "삼", "사", "오", "육", "칠", "팔", "구"};
    int total = 0, cur = 0; bool any = false;
    if (w.empty() || w.size() % 3) return false;
    for (size_t i = 0; i < w.size(); i += 3) {
        std::string c = w.substr(i, 3); int d = -1;
        for (int k = 0; k < 10; k++) if (c == D[k]) d = k;
        if (c == "공") d = 0;
        if (d >= 0) { cur = d; any = true; }
        else if (c == "십") { total += (cur ? cur : 1) * 10; cur = 0; any = true; }
        else if (c == "백") { total += (cur ? cur : 1) * 100; cur = 0; any = true; }
        else return false;
    }
    out = total + cur; return any;
}
static inline std::vector<Num> numbers(const std::string &s) {
    std::vector<Num> out;
    for (size_t i = 0; i < s.size();) {
        if (isdigit((unsigned char)s[i])) {
            if (i > 0 && s[i - 1] == '#') { while (i < s.size() && isdigit((unsigned char)s[i])) i++; continue; }   // 차 번호
            size_t b = i; while (i < s.size() && (isdigit((unsigned char)s[i]) || ((s[i] == '.' || s[i] == ',') && i + 1 < s.size() && isdigit((unsigned char)s[i + 1])))) i++;
            std::string t = s.substr(b, i - b); for (char &c : t) if (c == ',') c = '.';
            Num n; n.v = atof(t.c_str()); n.pos = b; n.end = i; n.unit = unitAt(s, i, n.count, &n.end); out.push_back(n);
        } else i++;
    }
    // "오십 리터"처럼 글자로 적힌 수: 단위를 찾아 그 앞의 수사를 읽는다
    for (const char *u : {"리터", "퍼센트", "프로"}) {
        for (size_t p = s.find(u); p != std::string::npos; p = s.find(u, p + 1)) {
            size_t e = p; while (e > 0 && s[e - 1] == ' ') e--;
            size_t b = e;
            while (b >= 3) { std::string c = s.substr(b - 3, 3); double d; if (!koNumber(c, d)) break; b -= 3; }
            double v;
            if (b < e && koNumber(s.substr(b, e - b), v) && v > 0) { Num n; n.v = v; n.unit = std::string(u) == "리터" ? 'L' : '%'; n.count = false; n.pos = b; n.end = p + strlen(u); out.push_back(n); }
        }
    }
    return out;
}

// strict: 채팅과 함께 쓸 때. 무엇을 하라는 말이 분명할 때만 피트 명령으로 본다
static inline PitAsk parse(const std::string &heard, bool strict) {
    PitAsk a; std::string s = lower(heard);
    for (const char *drop : {"right now", "all right", "alright"}) for (size_t p; (p = s.find(drop)) != std::string::npos;) s.erase(p, strlen(drop));
    std::vector<Hit> hits;
    const Keys *cats[3] = {&FUEL, &TYRE, &REPAIR};
    for (int c = 0; c < 3; c++) for (auto *k : *cats[c]) for (size_t p = find(s, k); p != std::string::npos; p = find(s, k, p + 1)) hits.push_back({p, strlen(k), c});
    std::sort(hits.begin(), hits.end(), [](const Hit &x, const Hit &y) { return x.pos < y.pos; });
    bool said[3] = {false, false, false}, neg[3] = {false, false, false}; std::string after[3];
    for (size_t i = 0; i < hits.size(); i++) {
        const Hit &h = hits[i]; size_t end = s.size();
        for (size_t j = i + 1; j < hits.size(); j++) if (hits[j].cat != h.cat) { end = hits[j].pos; break; }
        size_t prevEnd = 0; for (size_t j = 0; j < i; j++) if (hits[j].cat != h.cat) prevEnd = hits[j].pos + hits[j].len;
        size_t b = h.pos > 18 ? h.pos - 18 : 0; if (b < prevEnd) b = std::min(prevEnd, h.pos);
        std::string before = s.substr(b, h.pos - b), aft = s.substr(h.pos + h.len, end - h.pos - h.len);
        said[h.cat] = true; after[h.cat] += aft + " ";
        if (has(aft, NOT_AFTER) || has(before, NOT_BEFORE)) neg[h.cat] = true;
    }

    // 숫자가 어느 낱말에 딸린 것인지 본다. 타이어 쪽에 붙은 숫자("앞 타이어 미디엄 100%로")는 연료가 아니다.
    // 리터로 말한 숫자와, 바로 뒤에 연료 낱말이 오는 숫자("50 percent fuel")는 언제나 연료다.
    std::vector<Num> nums = numbers(s); bool worn100 = false;
    for (auto &n : nums) {
        if (n.count || n.unit == 'L') continue;
        size_t q = n.end; while (q < s.size() && s[q] == ' ') q++;
        if (s.compare(q, 3, "of ") == 0) q += 3;
        bool fuelNext = false; for (auto *k : FUEL) if (s.compare(q, strlen(k), k) == 0) fuelNext = true;
        if (fuelNext) continue;
        int owner = -1; size_t best = std::string::npos;
        for (auto &h : hits) { size_t d = h.pos >= n.end ? h.pos - n.end : n.pos >= h.pos + h.len ? n.pos - (h.pos + h.len) : 0; if (d < best) { best = d; owner = h.cat; } }
        if (owner == 1) { n.count = true; if (n.unit == '%' && n.v >= 99.5) worn100 = true; }
    }
    // 연료: 숫자나 "가득"
    if (!neg[0]) {
        const Num *pick = nullptr;
        for (auto &n : nums) if (!n.count && n.unit) { pick = &n; break; }
        if (!pick && (said[0] || !strict)) for (auto &n : nums) if (!n.count) { pick = &n; break; }
        bool full = has(s, {"가득", "만땅", "꽉", "fill it up", "fill up"}) || (said[0] && has(s, {"풀", "최대", "full", "max", "다 채", "끝까지"}));
        if (pick && (said[0] || !strict || pick->unit == 'L')) { a.fuel = 1; a.fuelNum = pick->v; a.fuelUnit = pick->unit; }
        else if (full && (said[0] || !strict)) a.fuel = 2;
    }

    // 타이어
    int comp = has(s, {"소프트", "soft"}) ? 0 : has(s, {"미디엄", "미디움", "medium"}) ? 1 : has(s, {"하드", "hard"}) ? 2 : has(s, {"웻", "웨트", "레인", "우천", "wet", "rain"}) ? 3 : -1;
    if (!said[1] && !strict && (comp >= 0 || has(s, {"교체", "갈아", "change", "swap"}))) { said[1] = true; after[1] = s; neg[1] = has(s, NOT_AFTER); }   // 피트 명령만 받을 때는 "교체"만 말해도 타이어로 본다
    if (said[1]) {
        bool fr = has(s, {"앞", "프론트", "전륜", "front"}), re = has(s, {"뒤", "뒷", "리어", "후륜", "rear", "back"});
        bool le = has(s, {"왼", "좌측", "left"}), ri = has(s, {"오른", "우측", "right"});
        bool pos = fr || re || le || ri;
        if (neg[1]) a.tyres = 0;
        else if (!strict || comp >= 0 || pos || has(after[1], CHANGE) || has(s, {"new ", "change ", "swap ", "fresh ", "replace ", "새 타이", "four t", "4 t"})) {
            a.tyres = 1; a.compound = comp; a.fresh = worn100 || has(s, {"새 ", "새타이", "새걸", "새거", "새것", "새로", "신품", "new", "fresh"});
            int rows = fr == re ? 15 : fr ? 3 : 12, cols = le == ri ? 15 : le ? 5 : 10;
            a.corners = rows & cols;
        }
    }

    // 수리
    if (said[2]) a.repair = neg[2] ? 0 : 1;
    return a;
}

// ------------------------------------------------------------------ 메뉴에 반영
struct Plan {
    std::vector<std::pair<size_t, int>> set;   // 줄 번호, 고를 설정 번호
    std::string show, say, err;                // 화면에 보일 요약(게임의 글자 그대로), 읽어 줄 요약, 할 수 없는 이유
};
static inline bool isMenu(const Json::V &m) {
    if (m.t != 'a' || m.a.empty()) return false;
    for (auto &r : m.a) if (r.t != 'o' || r.get("name").t != 's' || r.get("currentSetting").t != 'n' || r.get("settings").t != 'a') return false;
    return true;
}
// 받은 글자를 메뉴로. 끝까지 제대로 읽은 경우에만 참 (잘린 메뉴를 돌려보내지 않기 위해서)
static inline bool readMenu(const std::string &body, Json::V &menu) {
    size_t b = body.find('['); if (b == std::string::npos) return false;
    std::string t = body.substr(b); Json j(t); menu = j.val(); j.ws();
    return j.i == t.size() && isMenu(menu);
}
static inline std::string upper(std::string s) { for (char &c : s) if (c >= 'a' && c <= 'z') c = (char)(c - 32); return s; }
static inline std::string rowName(const Json::V &r) { return upper(r.get("name").s); }
static inline int rowCur(const Json::V &r) { return atoi(r.get("currentSetting").s.c_str()); }
static inline std::string rowText(const Json::V &r, int k) { auto &s = r.get("settings").a; return k >= 0 && k < (int)s.size() ? s[k].get("text").s : ""; }
static inline bool firstNumber(const std::string &t, double &v) {
    for (size_t i = 0; i < t.size(); i++) if (isdigit((unsigned char)t[i])) {
        std::string n = t.substr(i); for (char &c : n) if (c == ',') c = '.';
        v = atof(n.c_str()); return true;
    }
    return false;
}
static inline std::string numText(double v) { char b[32]; if (fabs(v - round(v)) < 0.05) snprintf(b, sizeof b, "%d", (int)round(v)); else snprintf(b, sizeof b, "%.1f", v); return b; }
static inline void add(std::string &s, const std::string &t, const char *sep) { if (!s.empty()) s += sep; s += t; }

static inline Plan plan(const Json::V &menu, const PitAsk &a) {
    Plan p; const auto &rows = menu.a;
    if (a.fuel) {
        int ve = -1, fu = -1;
        for (size_t i = 0; i < rows.size(); i++) {
            std::string n = rowName(rows[i]);
            if (n.find("ENERGY") != std::string::npos) { if (ve < 0) ve = (int)i; }
            else if (n.rfind("FUEL", 0) == 0 && n.find("RATIO") == std::string::npos) { if (fu < 0) fu = (int)i; }
        }
        int ri = (a.fuelUnit == 'L' && fu >= 0) ? fu : ve >= 0 ? ve : fu;
        if (a.fuelUnit == 'p') { p.err = "랩 수로는 넣을 수 없습니다. 리터나 퍼센트로 말해 주세요"; return p; }
        if (ri < 0) { p.err = "피트 메뉴에 연료 항목이 없습니다"; return p; }
        const Json::V &r = rows[ri]; int n = (int)r.get("settings").a.size();
        if (n < 2) { p.err = "지금은 연료를 바꿀 수 없습니다"; return p; }
        int best = -1; double bestV = 0; bool numeric = false;
        for (int k = 0; k < n; k++) {
            double v; if (!firstNumber(rowText(r, k), v)) continue;
            numeric = true;
            if (a.fuel == 2 ? (best < 0 || v > bestV) : (best < 0 || fabs(v - a.fuelNum) < fabs(bestV - a.fuelNum) - 1e-9 || (fabs(fabs(v - a.fuelNum) - fabs(bestV - a.fuelNum)) < 1e-9 && v > bestV))) { best = k; bestV = v; }
        }
        if (!numeric) { best = a.fuel == 2 ? n - 1 : std::max(0, std::min(n - 1, (int)round(a.fuelNum))); bestV = best; }
        p.set.push_back({(size_t)ri, best});
        std::string text = rowText(r, best), low = lower(text);
        add(p.show, "연료 " + (text.empty() ? numText(bestV) : text), "  ·  ");
        bool pct = text.find('%') != std::string::npos, lit = !pct && (low.find('l') != std::string::npos || low.find("리터") != std::string::npos);
        add(p.say, "연료 " + numText(bestV) + (pct ? " 퍼센트" : lit ? " 리터" : ve == ri ? " 퍼센트" : ""), ". ");
    }
    if (a.tyres >= 0) {
        static const char *COMP[] = {"soft", "medium", "hard", "wet"}, *COMP_KO[] = {"소프트", "미디엄", "하드", "웻"};
        int want = a.tyres ? a.corners : 0, found = 0; std::string chosen, prefer;
        auto isTyre = [](const std::string &n) { return (n.find("TIRE") != std::string::npos || n.find("TYRE") != std::string::npos) && n.find("PRESS") == std::string::npos; };
        auto noneOf = [](const Json::V &r) {
            int cnt = (int)r.get("settings").a.size();
            for (int k = 0; k < cnt; k++) { std::string t = lower(rowText(r, k)); if (t.find("no change") != std::string::npos || t.find("no tire") != std::string::npos || t.find("no tyre") != std::string::npos || t == "none") return k; }
            return 0;
        };
        // 종류를 말하지 않았으면, 이미 골라 둔 타이어가 있을 때 그것과 같은 것으로 맞춘다
        for (auto &r : rows) if (prefer.empty() && isTyre(rowName(r)) && rowCur(r) != noneOf(r)) prefer = rowText(r, rowCur(r));
        for (size_t i = 0; i < rows.size(); i++) {
            std::string n = rowName(rows[i]);
            if (!isTyre(n)) continue;
            int m = n.rfind("FL", 0) == 0 ? 1 : n.rfind("FR", 0) == 0 && n.rfind("FRONT", 0) != 0 ? 2 : n.rfind("RL", 0) == 0 ? 4 : n.rfind("RR", 0) == 0 ? 8
                  : n.rfind("F ", 0) == 0 || n.rfind("FRONT", 0) == 0 ? 3 : n.rfind("R ", 0) == 0 || n.rfind("REAR", 0) == 0 ? 12 : 15;
            const Json::V &r = rows[i]; int cnt = (int)r.get("settings").a.size(); found++;
            int none = noneOf(r);
            if ((m & want) == 0) { p.set.push_back({i, none}); continue; }
            if ((m & want) != m) continue;   // 일부만 해당하는 줄은 건드리지 않는다
            int pick = -1, comp = a.compound;
            if (comp < 0 && a.fresh) {   // 새것을 달라고 했으면, 골라져 있던 것과 같은 종류의 새 타이어로 한다
                std::string base = lower(rowCur(r) != none ? rowText(r, rowCur(r)) : prefer);
                for (int c = 0; c < 4; c++) if (base.find(COMP[c]) != std::string::npos) comp = c;
            }
            if (comp >= 0) {
                int rank = 0;
                for (int k = 0; k < cnt; k++) {
                    std::string t = lower(rowText(r, k)); if (k == none || t.find(COMP[comp]) == std::string::npos) continue;
                    int sc = t.find("new") != std::string::npos ? 3 : t.find("used") == std::string::npos ? 2 : 1;
                    if (sc > rank) { rank = sc; pick = k; }
                }
                if (pick < 0) { p.err = std::string(COMP_KO[comp]) + " 타이어가 피트 메뉴에 없습니다"; return p; }
            } else if (!a.fresh && rowCur(r) != none && rowCur(r) < cnt) pick = rowCur(r);
            else {
                for (int k = 0; k < cnt && pick < 0 && !prefer.empty() && !a.fresh; k++) if (k != none && rowText(r, k) == prefer) pick = k;
                for (int k = 0; k < cnt && pick < 0; k++) if (k != none && lower(rowText(r, k)).find("new") != std::string::npos) pick = k;
                for (int k = 0; k < cnt && pick < 0; k++) if (k != none) pick = k;
                if (pick < 0) { p.err = "지금은 타이어를 바꿀 수 없습니다"; return p; }
            }
            p.set.push_back({i, pick});
            std::string t = rowText(r, pick); if (chosen.find(t) == std::string::npos) add(chosen, t, ", ");
        }
        if (!found) { p.err = "피트 메뉴에 타이어 항목이 없습니다"; return p; }
        const char *where = want == 15 ? "타이어 4개" : want == 3 ? "앞 타이어" : want == 12 ? "뒤 타이어" : want == 5 ? "왼쪽 타이어" : want == 10 ? "오른쪽 타이어"
                          : want == 1 ? "앞 왼쪽 타이어" : want == 2 ? "앞 오른쪽 타이어" : want == 4 ? "뒤 왼쪽 타이어" : "뒤 오른쪽 타이어";
        if (!want) { add(p.show, "타이어 그대로", "  ·  "); add(p.say, "타이어 교체 안 함", ". "); }
        else {
            add(p.show, std::string(where) + " " + chosen + (want == 15 ? "" : " (나머지 그대로)"), "  ·  ");
            add(p.say, std::string(want == 15 ? "타이어 네 개" : where) + " 교체" + (a.compound >= 0 ? std::string(", ") + COMP_KO[a.compound] : "") + (a.fresh ? ", 새것" : ""), ". ");
        }
    }
    if (a.repair >= 0) {
        int ri = -1;
        for (size_t i = 0; i < rows.size() && ri < 0; i++) { std::string n = rowName(rows[i]); if (n.find("DAMAGE") != std::string::npos || n.find("REPAIR") != std::string::npos) ri = (int)i; }
        if (ri < 0) { p.err = "피트 메뉴에 수리 항목이 없습니다"; return p; }
        int n = (int)rows[ri].get("settings").a.size();
        if (n < 2) { add(p.show, "수리할 곳 없음", "  ·  "); add(p.say, "수리할 곳 없음", ". "); }
        else {
            int k = a.repair ? n - 1 : 0; p.set.push_back({(size_t)ri, k});
            add(p.show, "수리 " + rowText(rows[ri], k), "  ·  "); add(p.say, a.repair ? "수리 함" : "수리 안 함", ". ");
        }
    }
    return p;
}
static inline bool changes(const Json::V &menu, const Plan &p) { for (auto &s : p.set) if (rowCur(menu.a[s.first]) != s.second) return true; return false; }
// 고른 설정을 넣은 메뉴 전체. 게임으로 그대로 보낸다
static inline std::string body(Json::V menu, const Plan &p) {
    for (auto &s : p.set) if (Json::V *c = menu.a[s.first].find("currentSetting")) c->s = std::to_string(s.second);
    return menu.dump();
}
// 보낸 뒤 다시 읽은 메뉴와 비교해서, 게임이 받아들이지 않은 줄의 이름을 돌려준다
static inline std::string missed(const Json::V &sent, const Json::V &after, const Plan &p) {
    std::string out;
    for (auto &s : p.set) {
        std::string name = sent.a[s.first].get("name").s; bool ok = false, seen = false;
        for (auto &r : after.a) if (r.get("name").s == name) { seen = true; ok = rowCur(r) == s.second; break; }
        if (seen && !ok) add(out, name, " ");
    }
    return out;
}
static inline std::string summary(const Json::V &menu) {   // 기록용
    std::string o;
    for (auto &r : menu.a) { o += r.get("name").s + "[" + r.get("currentSetting").s + "/" + std::to_string(r.get("settings").a.size()) + "]" + rowText(r, rowCur(r)) + " | "; }
    return o;
}
}   // namespace pit
