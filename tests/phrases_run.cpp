// 말투 시험: phrases.tsv의 문장을 하나씩 해석해서 기대한 결과와 견준다.
// 줄 형식: <mode>\t<문장>\t<기대 결과>   mode: p 피트 명령만, b 채팅과 함께(엄격), * 둘 다
// 만들기: python3 gen_phrases.py > phrases.tsv   실행: g++ -std=c++17 -I../src phrases_run.cpp -o /tmp/phr && /tmp/phr phrases.tsv
#include "../src/pit.h"
#include <fstream>
#include <cstdio>
static std::string sig(const PitAsk &a) {
    std::string s; char b[64];
    auto add = [&](const std::string &t) { if (!s.empty()) s += ' '; s += t; };
    if (a.fuel == 1) { snprintf(b, sizeof b, "F1:%g%c", a.fuelNum, a.fuelUnit ? a.fuelUnit : '-'); add(b); } else if (a.fuel) add("F" + std::to_string(a.fuel));
    if (a.tyres == 0) add("T0"); else if (a.tyres == 1) { snprintf(b, sizeof b, "T1:%d:%d:%d", a.corners, a.compound, a.fresh ? 1 : 0); add(b); }
    if (a.repair >= 0) add("R" + std::to_string(a.repair));
    if (a.brakes >= 0) add("B" + std::to_string(a.brakes));
    if (a.ratio >= 0) { snprintf(b, sizeof b, "Q%.2f", a.ratio); add(b); }
    std::vector<std::string> it;
    for (auto &i : a.items) { char n[24] = "-"; if (i.hasNum) snprintf(n, sizeof n, "%g", i.num); snprintf(b, sizeof b, "I%d:%d:%s:%d:%d", i.kind, i.corners, n, i.step, i.open ? 1 : 0); it.push_back(b); }
    std::sort(it.begin(), it.end()); for (auto &x : it) add(x);
    return s.empty() ? "-" : s;
}
int main(int argc, char **argv) {
    std::ifstream f(argc > 1 ? argv[1] : "phrases.tsv"); std::string line; int n = 0, bad = 0;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        size_t t1 = line.find('\t'), t2 = line.find('\t', t1 + 1); if (t1 == std::string::npos || t2 == std::string::npos) { printf("BAD LINE %s\n", line.c_str()); bad++; continue; }
        std::string mode = line.substr(0, t1), text = line.substr(t1 + 1, t2 - t1 - 1), want = line.substr(t2 + 1);
        for (bool strict : {false, true}) {
            if ((mode == "p" && strict) || (mode == "b" && !strict)) continue;
            n++; std::string got = sig(pit::parse(text, strict));
            if (got != want) { bad++; printf("FAIL %c\t%s\twant %s\tgot %s\n", strict ? 'b' : 'p', text.c_str(), want.c_str(), got.c_str()); }
        }
    }
    printf("%d checks, %d failed\n", n, bad); return bad ? 1 : 0;
}
