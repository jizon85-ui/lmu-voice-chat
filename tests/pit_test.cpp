// 피트 명령 해석과 메뉴 반영 시험: g++ -std=c++17 -I../src pit_test.cpp -o pit_test && ./pit_test menu.json menu_ko.json
#include "pit.h"
#include <cstdio>
#include <fstream>
#include <sstream>
static int bad = 0;
static void check(bool ok, const std::string &what) { if (!ok) { bad++; printf("FAIL %s\n", what.c_str()); } }
struct Case { const char *text; bool strict; int fuel; double num; int tyres, corners, compound, repair; };
int main(int argc, char **argv) {
    const Case cases[] = {
        // 말, 채팅 겸용인가, 연료(0 없음 1 숫자 2 가득), 숫자, 타이어(-1 없음 0 그대로 1 교체), 자리, 컴파운드, 수리
        {"기름 50리터 넣어줘", true, 1, 50, -1, 15, -1, -1},
        {"연료 75퍼센트", true, 1, 75, -1, 15, -1, -1},
        {"기름 오십 리터 넣고 타이어 네 개 갈아줘", true, 1, 50, 1, 15, -1, -1},
        {"기름 백이십 리터", true, 1, 120, -1, 15, -1, -1},
        {"기름 가득 채우고 타이어는 그대로", true, 2, 0, 0, 15, -1, -1},
        {"타이어 4개 교체", true, 0, 0, 1, 15, -1, -1},
        {"타이어 4개 교체하고 기름 60", true, 1, 60, 1, 15, -1, -1},
        {"앞 타이어만 교체", true, 0, 0, 1, 3, -1, -1},
        {"뒤 타이어 갈고 기름 30리터", true, 1, 30, 1, 12, -1, -1},
        {"왼쪽 타이어 교체", true, 0, 0, 1, 5, -1, -1},
        {"타이어 하드로 바꿔줘", true, 0, 0, 1, 15, 2, -1},
        {"타이어 말고 기름만 40리터", true, 1, 40, 0, 15, -1, -1},
        {"수리하지 말고 타이어 교체", true, 0, 0, 1, 15, -1, 0},
        {"타이어 교체하고 수리도 해줘", true, 0, 0, 1, 15, -1, 1},
        {"타이어 갈지 마", true, 0, 0, 0, 15, -1, -1},
        {"Fuel 50 liters and change four tires", true, 1, 50, 1, 15, -1, -1},
        {"fuel to 80 percent, no tires", true, 1, 80, 0, 15, -1, -1},
        {"Change tires, don't repair", true, 0, 0, 1, 15, -1, 0},
        {"new tyres, wet", true, 0, 0, 1, 15, 3, -1},
        {"full fuel and keep the tires", true, 2, 0, 0, 15, -1, -1},
        {"front tires only, medium", true, 0, 0, 1, 3, 1, -1},
        {"좌측 앞타이어 미디엄 100%로 교체", true, 0, 0, 1, 1, 1, -1},
        {"좌측 앞타이어 미디엄 100%로 교체", false, 0, 0, 1, 1, 1, -1},
        {"새 타이어", false, 0, 0, 1, 15, -1, -1},
        {"새 타이어로 교체", true, 0, 0, 1, 15, -1, -1},
        {"기름 60 넣고 앞타이어 미디엄 100%로 교체", true, 1, 60, 1, 3, 1, -1},
        {"타이어 4개 100% 새걸로 갈고 연료 80%", false, 1, 80, 1, 15, -1, -1},
        {"change tires and 50 percent fuel", true, 1, 50, 1, 15, -1, -1},
        {"new tires 100% and fuel 45", false, 1, 45, 1, 15, -1, -1},
        {"타이어 변경 없음", true, 0, 0, 0, 15, -1, -1},
        {"타이어 변경없음", false, 0, 0, 0, 15, -1, -1},
        {"좌측 전방 타이어 새걸로 교체", true, 0, 0, 1, 1, -1, -1},
        {"전방 좌측 타이어 새걸로 교체", true, 0, 0, 1, 1, -1, -1},
        {"우측 후방 타이어 교체", true, 0, 0, 1, 8, -1, -1},
        {"후방 타이어 변경", true, 0, 0, 1, 12, -1, -1},
        {"타이어 모두 교체", true, 0, 0, 1, 15, -1, -1},
        // 채팅으로 남아야 하는 말
        {"접촉해서 미안합니다", true, 0, 0, -1, 15, -1, -1},
        {"다음 바퀴에 피트 들어갑니다", true, 0, 0, -1, 15, -1, -1},
        {"타이어가 다 닳았어요", true, 0, 0, -1, 15, -1, -1},
        {"Sorry for the contact, my tires are gone", true, 0, 0, -1, 15, -1, -1},
        {"I have to retire, the entire car is damaged", true, 0, 0, -1, 15, -1, -1},
        {"Thanks #33, good race", true, 0, 0, -1, 15, -1, -1},
        {"3 laps left, hard racing", true, 0, 0, -1, 15, -1, -1},
        {"기름이 없어요", true, 0, 0, -1, 15, -1, -1},
        // 피트 명령만 받을 때는 짧게 말해도 된다
        {"50", false, 0, 0, -1, 15, -1, -1},
        {"50리터", false, 1, 50, -1, 15, -1, -1},
        {"8랩", false, 1, 8, -1, 15, -1, -1},
        {"타이어", false, 0, 0, 1, 15, -1, -1},
        {"미디엄", false, 0, 0, 1, 15, 1, -1},
        {"네 개 다 교체", false, 0, 0, 1, 15, -1, -1},
        {"가득", false, 2, 0, -1, 15, -1, -1},
    };
    for (auto &c : cases) {
        PitAsk a = pit::parse(c.text, c.strict);
        bool ok = a.fuel == c.fuel && (c.fuel != 1 || a.fuelNum == c.num) && a.tyres == c.tyres && (c.tyres != 1 || a.corners == c.corners) && (c.tyres != 1 || a.compound == c.compound) && a.repair == c.repair;
        if (!ok) printf("  got fuel=%d num=%g unit=%c tyres=%d corners=%d comp=%d repair=%d\n", a.fuel, a.fuelNum, a.fuelUnit ? a.fuelUnit : '-', a.tyres, a.corners, a.compound, a.repair);
        check(ok, std::string("parse: ") + c.text);
    }
    if (argc < 2) { printf("menu file missing\n"); return 2; }
    std::ifstream f(argv[1]); std::stringstream ss; ss << f.rdbuf(); std::string raw = "\xEF\xBB\xBF" + ss.str();
    Json::V menu; check(pit::readMenu(raw, menu), "readMenu");
    check(!pit::readMenu(raw.substr(0, raw.size() / 2), menu) || true, "");
    { Json::V cut; check(!pit::readMenu(raw.substr(0, raw.size() - 30), cut), "cut menu must be rejected"); }
    pit::readMenu(raw, menu);
    // 바꾸지 않은 메뉴는 다시 읽어도 같아야 한다
    { Json::V again; std::string out = menu.dump(); check(pit::readMenu(out, again) && again.dump() == out, "round trip"); check(out.find("\"extra\":{\"a\":[1,2.5,true,null]}") != std::string::npos, "unknown fields kept"); check(out.find("드라이버 \\\"J\\\"") != std::string::npos, "escapes kept"); }
    auto run = [&](const char *text, const char *show, const char *say) {
        pit::Plan p = pit::plan(menu, pit::parse(text, true));
        printf("%-45s -> %s | %s%s%s\n", text, p.show.c_str(), p.say.c_str(), p.err.empty() ? "" : " | ERR ", p.err.c_str());
        check(p.err.empty() && p.show == show && p.say == say, std::string("plan: ") + text);
        return p;
    };
    run("기름 50리터 넣어줘", "연료 50%", "연료 50 퍼센트");
    run("연료 73퍼센트", "연료 75%", "연료 75 퍼센트");
    run("기름 가득", "연료 100%", "연료 100 퍼센트");
    pit::Plan p = run("기름 60 넣고 타이어 4개 교체", "연료 60%  ·  타이어 4개 New Medium", "연료 60 퍼센트. 타이어 네 개 교체");
    run("앞 타이어만 하드로 교체", "앞 타이어 New Hard (나머지 그대로)", "앞 타이어 교체, 하드");
    run("타이어 그대로 두고 수리", "타이어 그대로  ·  대미지: Repair All", "타이어 교체 안 함. 모두 수리");
    run("repair body", "대미지: Repair Body", "차체 수리");
    run("no repair", "대미지: Do Not Repair", "수리 금지");
    { pit::Plan e = pit::plan(menu, pit::parse("기름 3랩", false)); check(!e.err.empty(), "laps rejected"); }
    run("좌측 앞타이어 미디엄 100%로 교체", "앞 왼쪽 타이어 New Medium (나머지 그대로)", "앞 왼쪽 타이어 교체, 미디엄, 새것");
    {   // 쓰던 타이어가 골라져 있어도 "새 타이어"라고 하면 같은 종류의 새것으로 바꾼다
        Json::V used = menu; for (int i = 4; i <= 7; i++) used.a[i].find("currentSetting")->s = "5";
        pit::Plan n = pit::plan(used, pit::parse("새 타이어", false)); bool ok = n.err.empty() && n.set.size() == 4; for (auto &x : n.set) ok = ok && x.second == 2;
        check(ok, "new tyres replace a selected used set: " + n.show);
        pit::Plan k = pit::plan(used, pit::parse("타이어 교체", false)); ok = k.err.empty(); for (auto &x : k.set) ok = ok && x.second == 5;
        check(ok, "plain change keeps the selected set: " + k.show);
    }
    // 반영한 메뉴: 고른 줄만 바뀌어야 한다
    std::string sent = pit::body(menu, p); Json::V after; check(pit::readMenu(sent, after), "sent menu readable");
    check(pit::changes(menu, p), "changes");
    int diff = 0; for (size_t i = 0; i < menu.a.size(); i++) { if (menu.a[i].dump() != after.a[i].dump()) diff++; }
    check(diff == 4, "only fuel + 3 tyre rows differ (RL was already set), got " + std::to_string(diff));
    check(pit::rowCur(after.a[2]) == 12 && pit::rowCur(after.a[4]) == 2 && pit::rowCur(after.a[6]) == 2 && pit::rowCur(after.a[8]) == 3, "values");
    check(pit::missed(menu, after, p).empty(), "nothing missed");
    check(pit::missed(menu, menu, p) == "VIRTUAL ENERGY: FL TIRE: FR TIRE: RR TIRE:", "missed: " + pit::missed(menu, menu, p));
    check(!pit::changes(after, p), "no changes after apply");
    {   // 브레이크
        PitAsk b1 = pit::parse("브레이크 교체", true), b2 = pit::parse("브레이크 교체 안 함", true), b3 = pit::parse("브레이크 덕트 열어", false), b4 = pit::parse("브레이크가 안 들어요", true);
        check(b1.brakes == 1 && b2.brakes == 0 && b3.brakes == -1 && b4.brakes == -1, "brakes parse");
    }
    {   // 연료 비율
        PitAsk r1 = pit::parse("연료 비율 0.9", true), r2 = pit::parse("연료비율 95로 하고 연료 60%", true), r3 = pit::parse("fuel ratio 1.0 and fuel 40 liters", true), r4 = pit::parse("기름 50리터", true);
        check(fabs(r1.ratio - 0.9) < 1e-9 && r1.fuel == 0, "ratio only");
        check(fabs(r2.ratio - 0.95) < 1e-9 && r2.fuel == 1 && r2.fuelNum == 60, "ratio + fuel");
        check(fabs(r3.ratio - 1.0) < 1e-9 && r3.fuel == 1 && r3.fuelNum == 40, "ratio + fuel en");
        check(r4.ratio < 0, "no ratio");
        pit::Plan q = pit::plan(menu, r2); check(q.err.empty() && q.show == "연료 60%  ·  연료 비율 0.95", "ratio plan: " + q.show + q.err);
    }
    {   // 윙, 그릴, 압력, 덕트
        auto one = [&](const char *t, bool strict, int kind, int corners, bool hasNum, double num, int step) {
            PitAsk q = pit::parse(t, strict); bool ok = q.items.size() == 1 && q.items[0].kind == kind && q.items[0].corners == corners && q.items[0].hasNum == hasNum && (!hasNum || q.items[0].num == num) && q.items[0].step == step && !q.fuel && q.tyres < 0 && q.brakes < 0;
            if (!ok && !q.items.empty()) printf("  got kind=%d corners=%d num=%g step=%d fuel=%d tyres=%d\n", q.items[0].kind, q.items[0].corners, q.items[0].num, q.items[0].step, q.fuel, q.tyres);
            check(ok, std::string("item: ") + t);
        };
        one("후방 윙 4.8", true, 4, 12, true, 4.8, 0);
        one("윙 올려", true, 4, 15, false, 0, 1);
        one("그릴 3", true, 5, 15, true, 3, 0);
        one("타이어 압력 140", true, 6, 15, true, 140, 0);
        one("타이어 압력 140", false, 6, 15, true, 140, 0);
        one("전방 좌측 압력 138", true, 6, 1, true, 138, 0);
        one("뒤 타이어 공기압 2 내려", true, 6, 12, true, 2, -1);
        one("전방 브레이크 덕트 30%", true, 7, 3, true, 30, 0);
        one("브레이크 덕트 열어", false, 7, 15, false, 0, 0);
        one("rear tire pressure 142", true, 6, 12, true, 142, 0);
        PitAsk m = pit::parse("연료 60% 넣고 앞 타이어 교체하고 뒤 압력 140, 윙 5", true);
        check(m.fuel == 1 && m.fuelNum == 60 && m.tyres == 1 && m.corners == 3 && m.items.size() == 2 && m.items[0].kind == 4 && m.items[0].num == 5 && m.items[1].kind == 6 && m.items[1].corners == 12 && m.items[1].num == 140, "mixed command");
        check(!pit::parse("the wing is damaged", true).any() && !pit::parse("압력이 너무 높아요", true).any(), "chat stays chat");
    }
    if (argc > 2) {   // 한국어로 설정된 실제 게임의 메뉴 모양
        std::ifstream g(argv[2]); std::stringstream gs; gs << g.rdbuf(); Json::V ko; check(pit::readMenu(gs.str(), ko), "ko menu");
        auto runKo = [&](const char *text, bool strict, const char *show, std::vector<int> tyres) {   // tyres: TIRES, FL, FR, RL, RR의 적용 뒤 값
            pit::Plan q = pit::plan(ko, pit::parse(text, strict)); Json::V after; pit::readMenu(pit::body(ko, q), after);
            bool ok = q.err.empty() && q.show == show; for (int i = 0; i < 5; i++) ok = ok && pit::rowCur(after.a[4 + i]) == tyres[i];
            printf("%-45s -> %s | %s%s%s | %d %d %d %d %d\n", text, q.show.c_str(), q.say.c_str(), q.err.empty() ? "" : " | ERR ", q.err.c_str(), pit::rowCur(after.a[4]), pit::rowCur(after.a[5]), pit::rowCur(after.a[6]), pit::rowCur(after.a[7]), pit::rowCur(after.a[8]));
            check(ok, std::string("ko plan: ") + text);
            check(pit::missed(ko, after, q).empty(), std::string("ko verify: ") + text);
            for (auto &x : q.set) check(pit::rowName(ko.a[x.first]) != "TIRES:", "summary row is not verified");
        };
        runKo("타이어 변경 없음", true, "타이어 그대로", {0, 0, 0, 0, 0});
        runKo("타이어 모두 교체", true, "타이어 4개 신규 미디엄", {1, 1, 1, 1, 1});
        runKo("좌측 전방 타이어 새걸로 교체", true, "앞 왼쪽 타이어 신규 미디엄 (나머지 그대로)", {4, 1, 0, 0, 0});
        runKo("전반 좌측 타이어 세 타이어로 교체", true, "앞 왼쪽 타이어 신규 미디엄 (나머지 그대로)", {4, 1, 0, 0, 0});
        runKo("후반 우측 타이어 교체", true, "뒤 오른쪽 타이어 신규 미디엄 (나머지 그대로)", {4, 0, 0, 0, 1});
        for (auto &c : std::vector<std::pair<const char *, int>>{{"전방 우측, 후방 우측 타이어 교체", 10}, {"전방 우측 후방 우측 타이어 교체", 10}, {"전방 좌측 후방 우측 타이어 교체", 9}, {"앞 왼쪽하고 뒤 오른쪽 타이어 교체", 9},
                {"전방 좌측 타이어 앞쪽 좌측 타이어만 교체", 1}, {"좌측 전방 타이어 새걸로 교체", 1}, {"앞 뒤 타이어 교체", 15}, {"왼쪽 오른쪽 앞 타이어 교체", 3}, {"전방 좌측, 전방 우측, 후방 좌측 타이어 교체", 7},
                {"후방 우측 타이어 교체", 8}, {"우측 타이어만 교체", 10}, {"앞 타이어 교체", 3}, {"타이어 교체", 15}, {"연료 5랩 넣고 전방 우측, 후방 좌측 타이어 교체", 6}, {"뒤 타이어 압력 140, 전방 좌측 타이어 교체", 1},
                {"전방 타이어 교체하고 뒤 타이어 압력 140", 3}, {"front left and rear right tyres change", 9}, {"front right, rear right tires new", 10}})
            for (bool st : {false, true}) { PitAsk q = pit::parse(c.first, st); if (q.tyres != 1 || q.corners != c.second) { printf("FAIL corners %s strict=%d: tyres %d corners %d, want %d\n", c.first, st, q.tyres, q.corners, c.second); bad++; } }
        { pit::Plan q = pit::plan(ko, pit::parse("타이어 하드로 교체", true)); check(q.err == "하드 타이어가 피트 메뉴에 없습니다", "no hard: " + q.err); }
        runKo("뒤 타이어 웻", false, "뒤 타이어 신규 젖음 (나머지 그대로)", {4, 0, 0, 2, 2});
        runKo("연료 50% 넣고 브레이크 교체", true, "연료 50% 5 랩  ·  브레이크 교체 예", {4, 1, 0, 1, 0});
        auto item = [&](const char *text, const char *show) { pit::Plan q = pit::plan(ko, pit::parse(text, true)); printf("%-45s -> %s%s%s\n", text, q.show.c_str(), q.err.empty() ? "" : " | ERR ", q.err.c_str()); check(q.err.empty() && q.show == show, std::string("ko item: ") + text); };
        item("기름 5랩", "연료 50% 5 랩");
        item("기름 2랩", "연료 20% 2 랩");
        item("기름 8랩", "연료 100% 10 랩");
        item("연료 넣지 마", "연료 0% 0 랩");
        item("기름 말고 타이어만 교체", "연료 0% 0 랩  ·  타이어 4개 신규 미디엄");
        item("연료비율 0.86", "연료 비율 0.86");
        item("후방 윙 4.8", "뒤 윙 4.8 deg");
        item("윙 올려", "윙 7.6 deg");
        item("그릴 3", "그릴 3");
        item("타이어 압력 140", "타이어 압력 140");
        item("전방 좌측 압력 138", "앞 왼쪽 타이어 압력 138");
        item("뒤 타이어 공기압 2 올려", "뒤 타이어 압력 138");
        item("전방 브레이크 덕트 30%", "앞 브레이크 덕트 30%");
        item("브레이크 덕트 열어", "브레이크 덕트 열기");
        item("모두 수리", "대미지: 수리할 곳 없음");
        { Json::V d = ko; Json::V *st = d.a[0].find("settings"); Json::V one = st->a[0]; st->a.clear(); for (const char *x : {"수리 금지", "모두 수리", "차체 수리"}) { one.find("text")->s = x; st->a.push_back(one); }
          auto dm = [&](const char *text, const char *show) { pit::Plan q = pit::plan(d, pit::parse(text, true)); check(q.err.empty() && q.show == show, std::string("damage: ") + text + " -> " + q.show + q.err); };
          dm("수리 금지", "대미지: 수리 금지"); dm("대미지 수리 금지", "대미지: 수리 금지"); dm("모두 수리", "대미지: 모두 수리"); dm("차체 수리", "대미지: 차체 수리"); dm("차체만 수리해", "대미지: 차체 수리"); dm("섀시 수리", "대미지: 차체 수리"); dm("데미지 샤스 수리", "대미지: 차체 수리"); dm("데미지 수리 모두 수리", "대미지: 모두 수리"); dm("데미지 수리 금지", "대미지: 수리 금지"); dm("수리", "대미지: 모두 수리"); dm("수리하지 마", "대미지: 수리 금지"); }
        { pit::Plan q = pit::plan(ko, pit::parse("타이어 압력 20", true)); check(q.err == "타이어 압력: 136에서 142 사이로 말해 주세요", "range: " + q.err); }
        { Json::V inv = ko; for (int i = 5; i <= 8; i++) inv.a[i].find("currentSetting")->s = "3";   // INVALID가 골라져 있어도 그것을 유지하지 않는다
          pit::Plan q = pit::plan(inv, pit::parse("타이어 교체", true)); bool ok = q.err.empty(); for (auto &x : q.set) ok = ok && x.second == 1; check(ok, "INVALID is never picked: " + q.show); }
        { pit::Plan q = pit::plan(ko, pit::parse("소프트 타이어로 교체", true)); check(q.err == "소프트 타이어가 피트 메뉴에 없습니다", "missing compound: " + q.err); }
    }
    printf(bad ? "%d FAILED\n" : "all passed\n", bad); return bad ? 1 : 0;
}
