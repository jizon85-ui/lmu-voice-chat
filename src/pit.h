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

struct PitItem {                   // 숫자로 맞추는 항목
    int kind = 0;                  // 4 윙, 5 그릴, 6 타이어 압력, 7 브레이크 덕트
    int corners = 15;              // 해당하는 자리 (압력: 바퀴, 덕트와 윙: 앞뒤)
    bool hasNum = false; double num = 0;
    int step = 0;                  // +1 올려, -1 내려. 숫자가 같이 있으면 그만큼 올리거나 내린다
    bool open = false;             // 덕트 열기
};
struct PitAsk {
    int fuel = 0;                  // 0 말하지 않음, 1 숫자, 2 가득, 3 넣지 않음
    double fuelNum = 0; char fuelUnit = 0;   // 'L' 리터, '%' 퍼센트, 'p' 랩 수, 0 단위 없음
    int tyres = -1;                // -1 말하지 않음, 0 그대로, 1 교체
    int corners = 15;              // 교체할 자리. 1 앞 왼쪽, 2 앞 오른쪽, 4 뒤 왼쪽, 8 뒤 오른쪽
    int compound = -1;             // 0 소프트, 1 미디엄, 2 하드, 3 웻
    bool fresh = false;            // "새 타이어", "100%"처럼 새것을 분명히 말했는가
    int repair = -1;               // -1 말하지 않음, 0 수리 금지, 1 모두 수리, 2 차체만 수리
    int brakes = -1;               // 브레이크 교체. -1 말하지 않음, 0 안 함, 1 함
    double ratio = -1;             // 연료 비율. 0보다 작으면 말하지 않음
    std::vector<PitItem> items;
    bool any() const { return fuel || tyres >= 0 || repair >= 0 || brakes >= 0 || ratio >= 0 || !items.empty(); }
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
static const Keys BRAKE = {"브레이크", "brake"};
static const Keys WING = {"윙", "wing"};
static const Keys GRILLE = {"그릴", "라디에이터", "grill", "radiator"};
static const Keys PRESS = {"압력", "공기압", "프레셔", "pressure"};
static const Keys DUCT = {"덕트", "duct"};
static const Keys UP = {"올려", "올리", "올림", "높여", "높이", "증가", "플러스", "up", "increase", "raise", "more", "higher"};
static const Keys DOWN = {"내려", "내리", "내림", "낮춰", "낮추", "감소", "마이너스", "down", "decrease", "lower", "less"};
static const Keys REPAIR = {"수리", "리페어", "고쳐", "고치", "repair", "fix"};
// 그 낱말 뒤에 오는 부정 (한국어는 뒤에, 영어는 앞뒤에 온다)
static const Keys NOT_AFTER = {"그대로", "유지", "안 갈", "안갈", "갈지", "교체 안", "교체안", "교체하지", "교체 하지", "바꾸지", "안 바꿔", "안바꿔", "안 바꾸", "안바꾸", "안 바꿀", "안바꿀", "안 갈", "지 마", "지마", "지 말", "생략", "없음", "안 할", "안할", "안 하", "안하",
                               "말고", "빼고", "없이", "필요 없", "필요없", "놔둬", "놔두", "냅둬", "하지 마", "하지마", "안 해", "안해", "안 함", "안함", "안 넣", "안넣", "넣지",
                               "고치지", "금지", "변경 없", "변경없", "변경 안", "변경안", "변경하지", "변경 하지", "교환 안", "교환안", "교환하지", "노 체인지", "노체인지", "no change", "stay", "unchanged", "as is", "as they are", "don't change", "dont change", "not change"};
static const Keys NOT_BEFORE = {"no ", "not ", "don't ", "dont ", "keep ", "without ", "leave ", "skip ", "same "};
static const Keys CHANGE = {"교체", "변경", "교환", "체인지", "갈", "바꿔", "바꾸", "바꿀", "새 ", "새걸", "새거", "새로", "신품", "new", "change", "swap", "fresh", "replace", "put on"};

struct Hit { size_t pos, len; int cat; };   // cat: 0 연료, 1 타이어, 2 수리, 3 브레이크

// 숫자 하나: 값과 그 뒤의 단위
struct Num { double v; char unit; bool count; size_t pos = 0, end = 0; int owner = -1; bool fuelNext = false; };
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
    // 고유어 수사(다섯 랩, 열두 바퀴)는 긴 것부터 견준다
    static const struct { const char *w; int v; } NATIVE[] = {
        {"열아홉", 19}, {"열여덟", 18}, {"열일곱", 17}, {"열여섯", 16}, {"열다섯", 15}, {"열네", 14}, {"열넷", 14}, {"열세", 13}, {"열셋", 13}, {"열두", 12}, {"열둘", 12}, {"열한", 11}, {"열하나", 11},
        {"스무", 20}, {"스물", 20}, {"아홉", 9}, {"여덟", 8}, {"여덜", 8}, {"일곱", 7}, {"여섯", 6}, {"다섯", 5}, {"하나", 1}, {"열", 10}, {"네", 4}, {"넷", 4}, {"세", 3}, {"셋", 3}, {"두", 2}, {"둘", 2}, {"한", 1}};
    for (const char *u : {"리터", "퍼센트", "프로", "랩", "바퀴"}) {
        for (size_t p = s.find(u); p != std::string::npos; p = s.find(u, p + 1)) {
            size_t e = p; while (e > 0 && s[e - 1] == ' ') e--;
            if (e > 0 && isdigit((unsigned char)s[e - 1])) continue;   // 숫자로 적힌 것은 위에서 읽었다
            char unit = std::string(u) == "리터" ? 'L' : (std::string(u) == "랩" || std::string(u) == "바퀴") ? 'p' : '%';
            size_t b = e;
            while (b >= 3) { std::string c = s.substr(b - 3, 3); double d; if (!koNumber(c, d)) break; b -= 3; }
            double v = 0; bool ok = b < e && koNumber(s.substr(b, e - b), v) && v > 0;
            if (!ok && unit == 'p') for (auto &nv : NATIVE) { size_t l = strlen(nv.w); if (e >= l && s.compare(e - l, l, nv.w) == 0) { b = e - l; v = nv.v; ok = true; break; } }
            if (ok && unit == 'p' && b > 0 && s[b - 1] != ' ') {   // 다른 낱말의 끝 글자를 수로 읽지 않는다. 연료 낱말에 붙여 쓴 것("연료다섯랩")만 받는다
                std::string pre = s.substr(0, b); bool glued = false;
                for (const char *pt : {"", "는", "은", "를", "을", "만", "도"}) { std::string q = pre; size_t l = strlen(pt); if (l && (q.size() < l || q.compare(q.size() - l, l, pt) != 0)) continue; q.resize(q.size() - l); for (auto *k : FUEL) { size_t kl = strlen(k); if (q.size() >= kl && q.compare(q.size() - kl, kl, k) == 0) glued = true; } }
                if (!glued) ok = false;
            }
            if (ok) { Num n; n.v = v; n.unit = unit; n.count = false; n.pos = b; n.end = p + strlen(u); out.push_back(n); }
        }
    }
    return out;
}

// 타이어 자리를 여러 개 말했을 때("전방 우측, 후방 우측")의 자리 묶음. 자리 말이 없으면 0
// 앞뒤와 좌우가 다 정해진 뒤에 또 자리 말이 나오거나, 쉼표나 "하고" 같은 말이 나오면 새 자리로 본다
static inline int cornerGroups(const std::string &t) {
    struct W { const char *w; int f; };   // f: 1 앞, 2 뒤, 4 왼쪽, 8 오른쪽, 0 나눔
    static const W words[] = {
        {"좌전", 5}, {"전좌", 5}, {"우전", 9}, {"전우", 9}, {"좌후", 6}, {"후좌", 6}, {"우후", 10}, {"후우", 10},
        {"프론트", 1}, {"전방", 1}, {"전반", 1}, {"전륜", 1}, {"전면", 1}, {"front", 1}, {"앞", 1},
        {"리어", 2}, {"후방", 2}, {"후반", 2}, {"후륜", 2}, {"후면", 2}, {"rear", 2}, {"back", 2}, {"뒤", 2}, {"뒷", 2},
        {"좌측", 4}, {"레프트", 4}, {"left", 4}, {"왼", 4}, {"좌 ", 4},
        {"우측", 8}, {"라이트", 8}, {"right", 8}, {"오른", 8}, {"우 ", 8},
        {",", 0}, {"그리고", 0}, {"하고", 0}, {"이랑", 0}, {"랑 ", 0}, {"및", 0}, {" and ", 0}, {"&", 0}, {"타이어", 0}, {"tire", 0}, {"tyre", 0}};
    auto mask = [](int g) { bool fr = g & 1, re = g & 2, le = g & 4, ri = g & 8; return ((fr == re ? 15 : fr ? 3 : 12) & (le == ri ? 15 : le ? 5 : 10)); };
    int out = 0, g = 0;
    for (size_t i = 0; i < t.size();) {
        const W *m = nullptr; for (auto &w : words) if (t.compare(i, strlen(w.w), w.w) == 0) { m = &w; break; }
        if (!m) { i++; continue; }
        i += strlen(m->w);
        if (!m->f) { if (g) { out |= mask(g); g = 0; } continue; }
        bool full = (g & 3) && (g & 12);
        if (full) { out |= mask(g); g = 0; }   // 자리 하나가 끝났으니 다음 자리 말은 다른 바퀴다
        g |= m->f;
    }
    if (g) out |= mask(g);
    return out;
}

// strict: 채팅과 함께 쓸 때. 무엇을 하라는 말이 분명할 때만 피트 명령으로 본다
static inline PitAsk parse(const std::string &heard, bool strict) {
    PitAsk a; std::string s = lower(heard);
    for (const char *drop : {"right now", "all right", "alright"}) for (size_t p; (p = s.find(drop)) != std::string::npos;) s.erase(p, strlen(drop));
    // 연료 비율("연료 비율 0.9")은 먼저 떼어 낸다. 그 숫자를 연료량으로 읽지 않기 위해서다
    for (const char *k : {"연료 비율", "연료비율", "연료비", "퓨얼 레이시오", "fuel ratio", "비율", "레이시오", "ratio"}) {
        size_t p0 = find(s, k); if (p0 == std::string::npos) continue;
        size_t q = p0 + strlen(k), lim = std::min(s.size(), q + 24), b = q;
        while (b < lim && !isdigit((unsigned char)s[b])) b++;
        size_t e = b; while (e < s.size() && (isdigit((unsigned char)s[e]) || ((s[e] == '.' || s[e] == ',') && e + 1 < s.size() && isdigit((unsigned char)s[e + 1])))) e++;
        if (b < lim && e > b) {
            std::string t = s.substr(b, e - b); for (char &c : t) if (c == ',') c = '.';
            double v = atof(t.c_str()); if (v > 2) v /= 100;   // "90"이라고 하면 0.90
            a.ratio = v; s.replace(p0, e - p0, " , ");
        } else s.replace(p0, strlen(k), " ");
        break;
    }
    std::vector<Hit> hits;
    const int NC = 8;
    const Keys *cats[NC] = {&FUEL, &TYRE, &REPAIR, &BRAKE, &WING, &GRILLE, &PRESS, &DUCT};
    for (int c = 0; c < NC; c++) for (auto *k : *cats[c]) for (size_t p = find(s, k); p != std::string::npos; p = find(s, k, p + 1)) {
        if (c == 3) { size_t q = p + strlen(k); while (q < s.size() && (s[q] == ' ' || s[q] == 's')) q++; if (s.compare(q, 4, "duct") == 0 || s.compare(q, strlen("덕트"), "덕트") == 0) continue; }   // 브레이크 덕트는 덕트로 본다
        if (c == 1) { size_t q = p + strlen(k); while (q < s.size() && (s[q] == ' ' || s[q] == 's')) q++; bool pr = false; for (auto *x : PRESS) pr |= s.compare(q, strlen(x), x) == 0; if (pr) continue; }   // "타이어 압력"은 압력으로 본다
        hits.push_back({p, strlen(k), c});
    }
    std::sort(hits.begin(), hits.end(), [](const Hit &x, const Hit &y) { return x.pos < y.pos; });
    bool said[NC] = {}, neg[NC] = {}; std::string after[NC], front[NC];
    for (size_t i = 0; i < hits.size(); i++) {
        const Hit &h = hits[i]; size_t end = s.size();
        for (size_t j = i + 1; j < hits.size(); j++) if (hits[j].cat != h.cat) { end = hits[j].pos; break; }
        size_t prevEnd = 0; for (size_t j = 0; j < i; j++) if (hits[j].cat != h.cat) prevEnd = hits[j].pos + hits[j].len;
        size_t b = h.pos > 24 ? h.pos - 24 : 0; if (b < prevEnd) b = std::min(prevEnd, h.pos);
        std::string before = s.substr(b, h.pos - b), aft = s.substr(h.pos + h.len, end - h.pos - h.len);
        said[h.cat] = true; after[h.cat] += aft + " "; front[h.cat] += before + " ";
        if (has(aft, NOT_AFTER) || has(before, NOT_BEFORE)) neg[h.cat] = true;
    }

    // 숫자가 어느 낱말에 딸린 것인지 본다. 타이어 쪽에 붙은 숫자("앞 타이어 미디엄 100%로")는 연료가 아니다.
    // 리터로 말한 숫자와, 바로 뒤에 연료 낱말이 오는 숫자("50 percent fuel")는 언제나 연료다.
    std::vector<Num> nums = numbers(s); bool worn100 = false;
    for (auto &n : nums) {
        if (n.unit == 'L') continue;
        size_t q = n.end; while (q < s.size() && s[q] == ' ') q++;
        if (s.compare(q, 3, "of ") == 0) q += 3;
        bool fuelNext = false; for (auto *k : FUEL) if (s.compare(q, strlen(k), k) == 0) fuelNext = true;
        if (fuelNext) { n.fuelNext = true; continue; }
        size_t best = std::string::npos;
        for (auto &h : hits) { size_t d = h.pos >= n.end ? h.pos - n.end : n.pos >= h.pos + h.len ? n.pos - (h.pos + h.len) : 0; if (d < best) { best = d; n.owner = h.cat; } }
        if (n.owner == 1) { n.count = true; if (n.unit == '%' && n.v >= 99.5) worn100 = true; }
    }
    auto mine = [](const Num &n) { return !n.count && (n.unit == 'L' || n.fuelNext || n.owner <= 0); };   // 연료로 볼 수 있는 숫자
    // 자리를 가리키는 말. 그 낱말 앞에서 먼저 찾고("좌측 전방 타이어"), 없으면 뒤에서 찾는다("타이어 앞만")
    auto placeIn = [&](const std::string &fr0, const std::string &af0, bool &pos) {
        int m = 15; pos = false;
        for (const std::string *t : {&fr0, &af0}) {
            bool fr = has(*t, {"앞", "프론트", "전방", "전반", "전륜", "전면", "좌전", "우전", "전좌", "전우", "front"}), re = has(*t, {"뒤", "뒷", "리어", "후방", "후반", "후륜", "후면", "좌후", "우후", "후좌", "후우", "rear", "back"});
            bool le = has(*t, {"왼", "좌측", "좌전", "좌후", "전좌", "후좌", "좌 ", "레프트", "left"}), ri = has(*t, {"오른", "우측", "우전", "우후", "전우", "후우", "우 ", "라이트", "right"});
            if (!(fr || re || le || ri)) continue;
            pos = true; m = (fr == re ? 15 : fr ? 3 : 12) & (le == ri ? 15 : le ? 5 : 10); break;
        }
        return m;
    };
    auto place = [&](int c, bool &pos) { return placeIn(front[c], after[c], pos); };
    // 연료: 숫자나 "가득". "넣지 마"는 가장 적은 값으로 한다
    if (neg[0]) { if (has(after[0], {"안 넣", "안넣", "넣지", "말고", "빼고", "없이", "필요 없", "필요없", "하지 마", "하지마", "안 해", "안해", "안 함", "안함", "안 할", "금지", "생략", "없음", "지 마", "지마"}) || has(front[0], {"no ", "without ", "skip "})) a.fuel = 3; }
    else {
        const Num *pick = nullptr;
        for (auto &n : nums) if (mine(n) && n.unit) { pick = &n; break; }
        if (!pick && said[0]) for (auto &n : nums) if (mine(n)) { pick = &n; break; }   // 단위 없는 숫자는 연료라고 말했을 때만 받는다 (잘못 들은 숫자만으로 바꾸지 않기 위해서)
        bool full = has(s, {"가득", "만땅", "꽉", "fill it up", "fill up"}) || (said[0] && has(s, {"풀", "최대", "full", "max", "다 채", "다채", "끝까지"}));
        if (pick && (said[0] || !strict || pick->unit == 'L')) { a.fuel = 1; a.fuelNum = pick->v; a.fuelUnit = pick->unit; }
        else if (full && (said[0] || !strict)) a.fuel = 2;
    }

    // 타이어
    int comp = has(s, {"소프트", "soft"}) ? 0 : has(s, {"미디엄", "미디움", "medium"}) ? 1 : has(s, {"하드", "hard"}) ? 2 : has(s, {"웻", "웨트", "레인", "우천", "wet", "rain"}) ? 3 : -1;
    bool wheel = has(s, {"앞바퀴", "뒷바퀴", "뒤바퀴"}) || (has(s, {"바퀴"}) && has(s, {"다 ", "전부", "모두", "모든", "개"}) && !has(s, {"랩", "남았", "돌"}));   // 타이어를 바퀴라고 말한 경우
    if (!said[1] && (!strict || wheel) && (comp >= 0 || has(s, {"교체", "갈아", "변경", "교환", "change", "swap"}) || (wheel && has(s, {"바꿔", "바꾸", "새걸", "새거"})))) { bool other = false; for (int c = 3; c < NC; c++) other |= said[c]; if (!other) { said[1] = true; after[1] = s; neg[1] = has(s, NOT_AFTER); } }   // 피트 명령만 받을 때는 "교체"만 말해도 타이어로 본다
    if (said[1]) {
        bool pos; int where = place(1, pos);
        {   // 타이어라는 말 앞에 자리를 여러 개 말했으면 그 자리들을 모두 고른다
            size_t last = std::string::npos, from = 0;
            for (auto &h : hits) if (h.cat == 1) last = h.pos;
            if (last != std::string::npos) {
                for (auto &h : hits) if (h.cat != 1 && h.pos < last) from = h.pos + h.len;
                int g = cornerGroups(s.substr(from, last - from));
                if (g) { where = g; pos = true; }
            }
        }
        if (neg[1]) a.tyres = 0;
        else if (!strict || comp >= 0 || pos || has(after[1], CHANGE) || has(s, {"new ", "change ", "swap ", "fresh ", "replace ", "새 타이", "four t", "4 t"})) {
            a.tyres = 1; a.compound = comp; a.fresh = worn100 || has(front[1] + " " + after[1], {"새 ", "새타이", "새걸", "새거", "새것", "새로", "세 타이", "세타이", "세걸", "세 걸", "세거", "세 거", "신품", "new", "fresh"});
            a.corners = where;
        }
    }

    // 수리
    const std::string rc = front[2] + " " + after[2];   // 수리라는 말의 앞뒤만 본다 ("타이어 전부 교체, 차체만 수리")
    if (said[2]) a.repair = neg[2] ? 0 : has(rc, {"차체", "차채", "자체", "차대", "섀시", "샤시", "샤스", "새시", "쉐시", "바디", "외관", "보디", "body", "chassis"}) && !has(rc, {"모두", "전부", "전체", "all", "everything"}) ? 2 : 1;
    // 브레이크 교체
    if (said[3]) { if (neg[3]) a.brakes = 0; else if (!strict || has(after[3], CHANGE) || has(s, {"new brake", "change brake", "replace brake", "swap brake"})) a.brakes = 1; }
    // 윙, 그릴, 타이어 압력, 브레이크 덕트: 숫자나 "올려/내려"가 있어야 명령으로 본다
    for (int c = 4; c < NC; c++) {
        if (!said[c]) continue;
        // 같은 항목을 자리별로 두 번 말한 경우("앞 타이어 압력 138 뒤 타이어 압력 142"): 숫자를 경계로 나눠서 따로 읽는다
        std::vector<const Hit *> hc; for (auto &h : hits) if (h.cat == c) hc.push_back(&h);
        if (hc.size() >= 2) {
            std::vector<PitItem> parts; size_t from = 0; for (auto &h : hits) if (h.cat != c && h.pos < hc[0]->pos) from = h.pos + h.len;
            bool ok = true;
            for (size_t i = 0; i < hc.size() && ok; i++) {
                size_t hEnd = hc[i]->pos + hc[i]->len, lim = i + 1 < hc.size() ? hc[i + 1]->pos : s.size();
                if (i + 1 == hc.size()) for (auto &h : hits) if (h.cat != c && h.pos >= hEnd) { lim = h.pos; break; }
                const Num *num = nullptr; for (auto &n : nums) if ((!n.count || c == 5) && n.unit != 'L' && n.pos >= hEnd && n.pos < lim && (!num || n.pos < num->pos)) num = &n;
                if (!num) { ok = false; break; }
                size_t segEnd = i + 1 < hc.size() ? num->end : lim;
                std::string fr0 = s.substr(from, hc[i]->pos - from), af0 = s.substr(hEnd, segEnd - hEnd);
                PitItem it; it.kind = c; bool pos; it.corners = placeIn(fr0, af0, pos); it.hasNum = true; it.num = num->v;
                it.step = has(af0, UP) ? 1 : has(af0, DOWN) ? -1 : 0;
                parts.push_back(it); from = num->end;
            }
            bool differ = ok; for (size_t i = 0; i < parts.size() && differ; i++) for (size_t j = i + 1; j < parts.size(); j++) if (parts[i].corners & parts[j].corners) differ = false;   // 자리가 겹치면 한 항목으로 본다
            if (differ) { for (auto &it : parts) a.items.push_back(it); continue; }
        }
        PitItem it; it.kind = c; bool pos; it.corners = place(c, pos);
        for (auto &n : nums) if ((!n.count || c == 5) && n.owner == c && n.unit != 'L') { it.hasNum = true; it.num = n.v; break; }
        it.step = has(after[c], UP) ? 1 : has(after[c], DOWN) ? -1 : 0;
        it.open = c == 7 && has(after[c], {"열", "오픈", "open"});
        if (it.hasNum || it.step || it.open) a.items.push_back(it);
    }
    return a;
}

// ------------------------------------------------------------------ 메뉴에 반영
struct Plan {
    std::vector<std::pair<size_t, int>> set;   // 줄 번호, 고를 설정 번호
    std::vector<std::pair<size_t, int>> loose; // 함께 맞춰 보내지만, 게임이 스스로 정하는 줄이라 검증하지 않는 것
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
        if (ri < 0) { p.err = "피트 메뉴에 연료 항목이 없습니다"; return p; }
        const Json::V &r = rows[ri]; int n = (int)r.get("settings").a.size();
        if (n < 2) { p.err = "지금은 연료를 바꿀 수 없습니다"; return p; }
        int best = -1; double bestV = 0; bool numeric = false;
        if (a.fuel == 1 && a.fuelUnit == 'p') {   // 랩 수: 선택지에 적힌 랩 수("29% 7 랩")가 말한 만큼 되는 가장 적은 값
            auto laps = [](const std::string &t, double &v) {
                std::string low = lower(t);
                for (const char *u : {"랩", "lap"}) { size_t q = low.find(u); if (q == std::string::npos) continue; size_t e = q; while (e > 0 && low[e - 1] == ' ') e--; size_t b = e; while (b > 0 && (isdigit((unsigned char)low[b - 1]) || low[b - 1] == '.')) b--; if (b < e) { v = atof(low.substr(b, e - b).c_str()); return true; } }
                return false;
            };
            double v, top = -1; int topK = -1;
            for (int k = 0; k < n; k++) if (laps(rowText(r, k), v)) { numeric = true; if (v > top) { top = v; topK = k; } if (best < 0 && v >= a.fuelNum - 1e-9) best = k; }
            if (!numeric) { p.err = "이 차는 랩 수로 넣을 수 없습니다. 퍼센트나 리터로 말해 주세요"; return p; }
            if (best < 0) best = topK;
            firstNumber(rowText(r, best), bestV);
        } else {
            for (int k = 0; k < n; k++) {
                double v; if (!firstNumber(rowText(r, k), v)) continue;
                numeric = true;
                bool better = best < 0 || (a.fuel == 2 ? v > bestV : a.fuel == 3 ? v < bestV : (fabs(v - a.fuelNum) < fabs(bestV - a.fuelNum) - 1e-9 || (fabs(fabs(v - a.fuelNum) - fabs(bestV - a.fuelNum)) < 1e-9 && v > bestV)));
                if (better) { best = k; bestV = v; }
            }
            if (!numeric) { best = a.fuel == 2 ? n - 1 : a.fuel == 3 ? 0 : std::max(0, std::min(n - 1, (int)round(a.fuelNum))); bestV = best; }
        }
        p.set.push_back({(size_t)ri, best});
        std::string text = rowText(r, best), low = lower(text);
        add(p.show, "연료 " + (text.empty() ? numText(bestV) : text), "  ·  ");
        bool pct = text.find('%') != std::string::npos, lit = !pct && (low.find('l') != std::string::npos || low.find("리터") != std::string::npos);
        add(p.say, "연료 " + numText(bestV) + (pct ? " 퍼센트" : lit ? " 리터" : ve == ri ? " 퍼센트" : ""), ". ");
    }
    if (a.ratio >= 0) {
        int ri = -1;
        for (size_t i = 0; i < rows.size() && ri < 0; i++) if (rowName(rows[i]).find("RATIO") != std::string::npos) ri = (int)i;
        if (ri < 0) { p.err = "피트 메뉴에 연료 비율 항목이 없습니다"; return p; }
        const Json::V &r = rows[ri]; int n = (int)r.get("settings").a.size(), best = -1; double bestV = 0;
        for (int k = 0; k < n; k++) { double v; if (firstNumber(rowText(r, k), v) && (best < 0 || fabs(v - a.ratio) < fabs(bestV - a.ratio) - 1e-9)) { best = k; bestV = v; } }
        if (n < 2 || best < 0) { p.err = "지금은 연료 비율을 바꿀 수 없습니다"; return p; }
        p.set.push_back({(size_t)ri, best});
        char sp[32]; snprintf(sp, sizeof sp, "%.2f", bestV);
        add(p.show, "연료 비율 " + rowText(r, best), "  ·  "); add(p.say, std::string("연료 비율 ") + sp, ". ");
    }
    if (a.tyres >= 0) {
        // 게임 언어에 따라 글자가 다르다 (영어 "New Medium", 한국어 "신규 미디엄")
        static const Keys COMP[] = {{"soft", "소프트"}, {"medium", "미디엄", "미디움"}, {"hard", "하드"}, {"wet", "rain", "웨트", "웻", "레인", "젖음", "젖은", "우천"}};
        static const char *COMP_KO[] = {"소프트", "미디엄", "하드", "웻"};
        auto isComp = [](const std::string &t, int c) { for (auto *k : COMP[c]) if (t.find(k) != std::string::npos) return true; return false; };
        auto isNew = [](const std::string &t) { return t.find("new") != std::string::npos || t.find("신규") != std::string::npos || t.find("새 ") != std::string::npos || t.find("신품") != std::string::npos; };
        auto isUsed = [](const std::string &t) { return t.find("used") != std::string::npos || t.find("중고") != std::string::npos || t.find("사용") != std::string::npos; };
        // 고르면 안 되는 선택지: 요약 줄의 "혼합 타이어", 게임이 채워 둔 "INVALID"
        auto isMixed = [](const std::string &t) { return t.find("mixed") != std::string::npos || t.find("혼합") != std::string::npos || t.find("invalid") != std::string::npos || t.empty(); };
        int want = a.tyres ? a.corners : 0, found = 0; std::string chosen, prefer;
        auto isTyre = [](const std::string &n) { return (n.find("TIRE") != std::string::npos || n.find("TYRE") != std::string::npos) && n.find("PRESS") == std::string::npos; };
        auto maskOf = [](const std::string &n) {
            return n.rfind("FL", 0) == 0 ? 1 : n.rfind("FR", 0) == 0 && n.rfind("FRONT", 0) != 0 ? 2 : n.rfind("RL", 0) == 0 ? 4 : n.rfind("RR", 0) == 0 ? 8
                 : n.rfind("F ", 0) == 0 || n.rfind("FRONT", 0) == 0 ? 3 : n.rfind("R ", 0) == 0 || n.rfind("REAR", 0) == 0 ? 12 : 15;
        };
        auto noneOf = [](const Json::V &r) {
            int cnt = (int)r.get("settings").a.size();
            for (int k = 0; k < cnt; k++) {
                std::string t = lower(rowText(r, k));
                if (t.find("no change") != std::string::npos || t.find("no tire") != std::string::npos || t.find("no tyre") != std::string::npos || t == "none" || t.find("변경 없") != std::string::npos || t.find("변경없") != std::string::npos || t.find("교체 안") != std::string::npos) return k;
            }
            return 0;
        };
        int single = 0;   // 바퀴 하나짜리 줄이 맡는 자리
        for (auto &r : rows) { std::string n = rowName(r); if (isTyre(n)) { int m = maskOf(n); if (m == 1 || m == 2 || m == 4 || m == 8) single |= m; } }
        // 종류를 말하지 않았으면, 이미 골라 둔 타이어가 있을 때 그것과 같은 것으로 맞춘다
        for (auto &r : rows) if (prefer.empty() && isTyre(rowName(r)) && rowCur(r) != noneOf(r) && !isMixed(lower(rowText(r, rowCur(r))))) prefer = rowText(r, rowCur(r));
        for (int pass = 0; pass < 2; pass++) for (size_t i = 0; i < rows.size(); i++) {
            std::string n = rowName(rows[i]);
            if (!isTyre(n)) continue;
            int m = maskOf(n);
            // 바퀴마다 줄이 따로 있으면, 여러 바퀴를 묶은 줄("TIRES:")은 게임이 알아서 맞추는 요약이다. 나중에 같은 값으로만 맞춰 두고 검증하지 않는다
            bool summaryRow = (m & single) == m && m != 1 && m != 2 && m != 4 && m != 8;
            if (summaryRow != (pass == 1)) continue;
            const Json::V &r = rows[i]; int cnt = (int)r.get("settings").a.size(); found++;
            int none = noneOf(r);
            if (summaryRow) {
                if ((m & want) == 0) p.loose.push_back({i, none});
                else if ((m & want) == m && !chosen.empty() && chosen.find(", ") == std::string::npos) { for (int k = 0; k < cnt; k++) if (k != none && rowText(r, k) == chosen) { p.loose.push_back({i, k}); break; } }
                continue;
            }
            if ((m & want) == 0) { p.set.push_back({i, none}); continue; }
            if ((m & want) != m) continue;   // 일부만 해당하는 줄은 건드리지 않는다
            int pick = -1, comp = a.compound, cur = rowCur(r);
            bool curOk = cur != none && cur >= 0 && cur < cnt && !isMixed(lower(rowText(r, cur)));
            if (comp < 0 && a.fresh) {   // 새것을 달라고 했으면, 골라져 있던 것과 같은 종류의 새 타이어로 한다
                std::string base = lower(curOk ? rowText(r, cur) : prefer);
                for (int c = 0; c < 4; c++) if (isComp(base, c)) comp = c;
            }
            if (comp >= 0) {
                int rank = 0;
                for (int k = 0; k < cnt; k++) {
                    std::string t = lower(rowText(r, k)); if (k == none || isMixed(t) || !isComp(t, comp)) continue;
                    int sc = isNew(t) ? 3 : !isUsed(t) ? 2 : 1;
                    if (sc > rank) { rank = sc; pick = k; }
                }
                if (pick < 0) { p.err = std::string(COMP_KO[comp]) + " 타이어가 피트 메뉴에 없습니다"; return p; }
            } else if (!a.fresh && curOk) pick = cur;
            else {
                for (int k = 0; k < cnt && pick < 0 && !prefer.empty() && !a.fresh; k++) if (k != none && rowText(r, k) == prefer) pick = k;
                for (int k = 0; k < cnt && pick < 0; k++) if (k != none && isNew(lower(rowText(r, k)))) pick = k;
                for (int k = 0; k < cnt && pick < 0; k++) if (k != none && !isMixed(lower(rowText(r, k)))) pick = k;
                if (pick < 0) { p.err = "지금은 타이어를 바꿀 수 없습니다"; return p; }
            }
            p.set.push_back({i, pick});
            std::string t = rowText(r, pick); if (chosen.find(t) == std::string::npos) add(chosen, t, ", ");
        }
        if (!found) { p.err = "피트 메뉴에 타이어 항목이 없습니다"; return p; }
        std::string whereS;
        if (want == 15) whereS = "타이어 4개"; else if (want == 3) whereS = "앞 타이어"; else if (want == 12) whereS = "뒤 타이어"; else if (want == 5) whereS = "왼쪽 타이어"; else if (want == 10) whereS = "오른쪽 타이어";
        else { static const char *one[4] = {"앞 왼쪽", "앞 오른쪽", "뒤 왼쪽", "뒤 오른쪽"}; for (int c = 0; c < 4; c++) if (want & (1 << c)) add(whereS, one[c], ", "); whereS += " 타이어"; }   // 자리를 따로따로 말한 경우
        const char *where = whereS.c_str();
        if (!want) { add(p.show, "타이어 그대로", "  ·  "); add(p.say, "타이어 교체 안 함", ". "); }
        else {
            while (!chosen.empty() && chosen.back() == ' ') chosen.pop_back();
            add(p.show, std::string(where) + " " + chosen + (want == 15 ? "" : " (나머지 그대로)"), "  ·  ");
            add(p.say, std::string(want == 15 ? "타이어 네 개" : where) + " 교체" + (a.compound >= 0 ? std::string(", ") + COMP_KO[a.compound] : "") + (a.fresh ? ", 새것" : ""), ". ");
        }
    }
    if (a.repair >= 0) {
        int ri = -1;
        for (size_t i = 0; i < rows.size() && ri < 0; i++) { std::string n = rowName(rows[i]); if (n.find("DAMAGE") != std::string::npos || n.find("REPAIR") != std::string::npos) ri = (int)i; }
        if (ri < 0) { p.err = "피트 메뉴에 수리 항목이 없습니다"; return p; }
        int n = (int)rows[ri].get("settings").a.size();
        if (n < 2) { add(p.show, "대미지: 수리할 곳 없음", "  ·  "); add(p.say, "수리할 곳 없음", ". "); }
        else {
            // 선택지: 수리 금지 / 차체 수리 / 모두 수리 (영어: Do Not Repair / Repair Body / Repair All)
            int none = -1, body = -1, all = -1;
            for (int k = 0; k < n; k++) {
                std::string t = lower(rowText(rows[ri], k));
                if (none < 0 && (t.find("금지") != std::string::npos || t.find("안 함") != std::string::npos || t.find("not") != std::string::npos || t.find("no ") != std::string::npos || t.find("없") != std::string::npos)) none = k;
                else if (body < 0 && (t.find("차체") != std::string::npos || t.find("바디") != std::string::npos || t.find("body") != std::string::npos)) body = k;
                else if (all < 0 && (t.find("모두") != std::string::npos || t.find("전체") != std::string::npos || t.find("전부") != std::string::npos || t.find("all") != std::string::npos)) all = k;
            }
            if (none < 0) none = 0;
            if (all < 0) all = n - 1;
            if (a.repair == 2 && body < 0) { p.err = "피트 메뉴에 차체 수리 항목이 없습니다"; return p; }
            int k = a.repair == 0 ? none : a.repair == 2 ? body : all; p.set.push_back({(size_t)ri, k});
            add(p.show, "대미지: " + rowText(rows[ri], k), "  ·  "); add(p.say, a.repair == 0 ? "수리 금지" : a.repair == 2 ? "차체 수리" : "모두 수리", ". ");
        }
    }
    for (auto &it : a.items) {
        const char *label = it.kind == 4 ? "윙" : it.kind == 5 ? "그릴" : it.kind == 6 ? "타이어 압력" : "브레이크 덕트";
        const char *key = it.kind == 4 ? "WING" : it.kind == 5 ? "GRILLE" : it.kind == 6 ? "PRESS" : "DUCT";
        int found = 0, done = 0; std::string texts;
        for (size_t i = 0; i < rows.size(); i++) {
            std::string n = rowName(rows[i]); if (n.find(key) == std::string::npos) continue;
            found++;
            int m = n.rfind("FL", 0) == 0 ? 1 : n.rfind("FR", 0) == 0 && n.rfind("FRONT", 0) != 0 ? 2 : n.rfind("RL", 0) == 0 ? 4 : n.rfind("RR", 0) == 0 ? 8
                  : n.rfind("F ", 0) == 0 || n.rfind("FRONT", 0) == 0 ? 3 : n.rfind("R ", 0) == 0 || n.rfind("REAR", 0) == 0 ? 12 : 15;
            if (it.kind != 5 && (m & it.corners) != m) continue;
            const Json::V &r = rows[i]; int cnt = (int)r.get("settings").a.size(), cur = std::max(0, std::min(cnt - 1, rowCur(r))), pick = -1;
            if (cnt < 2) continue;
            double lo = 0, hi = 0, curV = 0, v; bool numeric = false, curNum = firstNumber(rowText(r, cur), curV);
            for (int k = 0; k < cnt; k++) if (firstNumber(rowText(r, k), v)) { if (!numeric || v < lo) lo = v; if (!numeric || v > hi) hi = v; numeric = true; }
            if (it.open) { for (int k = 0; k < cnt && pick < 0; k++) if (!firstNumber(rowText(r, k), v)) pick = k; if (pick < 0) pick = 0; }
            else if (it.hasNum && numeric) {
                double want = it.step ? (curNum ? curV : lo) + it.step * it.num : it.num;
                if (!it.step && (want < lo - 1e-9 || want > hi + 1e-9)) { p.err = std::string(label) + ": " + numText(lo) + "에서 " + numText(hi) + " 사이로 말해 주세요"; return p; }
                double bestV = 0;
                for (int k = 0; k < cnt; k++) if (firstNumber(rowText(r, k), v) && (pick < 0 || fabs(v - want) < fabs(bestV - want) - 1e-9)) { pick = k; bestV = v; }
            }
            else if (it.hasNum) pick = std::max(0, std::min(cnt - 1, (int)round(it.step ? cur + it.step * it.num : it.num)));
            else pick = std::max(0, std::min(cnt - 1, cur + it.step));
            p.set.push_back({i, pick}); done++;
            std::string t = rowText(r, pick); if (texts.find(t) == std::string::npos) add(texts, t, ", ");
        }
        if (!found) { p.err = std::string("피트 메뉴에 ") + label + " 항목이 없습니다"; return p; }
        if (!done) { p.err = std::string("지금은 ") + label + " 값을 바꿀 수 없습니다"; return p; }
        int w = it.corners; std::string where = (it.kind == 5 || w == 15) ? "" : w == 3 ? "앞 " : w == 12 ? "뒤 " : w == 5 ? "왼쪽 " : w == 10 ? "오른쪽 " : w == 1 ? "앞 왼쪽 " : w == 2 ? "앞 오른쪽 " : w == 4 ? "뒤 왼쪽 " : "뒤 오른쪽 ";
        add(p.show, where + label + " " + texts, "  ·  "); add(p.say, where + label + " " + texts, ". ");
    }
    if (a.brakes >= 0) {
        int ri = -1;
        for (size_t i = 0; i < rows.size() && ri < 0; i++) { std::string n = rowName(rows[i]); if (n.find("BRAKE") != std::string::npos && n.find("DUCT") == std::string::npos) ri = (int)i; }
        if (ri < 0) { p.err = "피트 메뉴에 브레이크 교체 항목이 없습니다"; return p; }
        int n = (int)rows[ri].get("settings").a.size();
        if (n < 2) { p.err = "지금은 브레이크를 바꿀 수 없습니다"; return p; }
        int k = a.brakes ? n - 1 : 0; p.set.push_back({(size_t)ri, k});
        add(p.show, std::string("브레이크 교체 ") + rowText(rows[ri], k), "  ·  "); add(p.say, a.brakes ? "브레이크 교체" : "브레이크 교체 안 함", ". ");
    }
    return p;
}
static inline bool changes(const Json::V &menu, const Plan &p) { for (auto &s : p.set) if (rowCur(menu.a[s.first]) != s.second) return true; return false; }
// 고른 설정을 넣은 메뉴 전체. 게임으로 그대로 보낸다
static inline std::string body(Json::V menu, const Plan &p) {
    for (auto *v : {&p.loose, &p.set}) for (auto &s : *v) if (Json::V *c = menu.a[s.first].find("currentSetting")) c->s = std::to_string(s.second);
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
static inline std::string choices(const Json::V &menu) {   // 기록용: 고를 것이 몇 개 안 되는 줄의 선택지 전부
    std::string o;
    for (auto &r : menu.a) { int n = (int)r.get("settings").a.size(); if (n < 2 || n > 12) continue; o += r.get("name").s; for (int k = 0; k < n; k++) o += (k ? "/" : " ") + rowText(r, k); o += " | "; }
    return o;
}
}   // namespace pit
