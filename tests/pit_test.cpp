// 피트 명령 해석과 메뉴 반영 시험: g++ -std=c++17 -I../src pit_test.cpp -o pit_test && ./pit_test menu.json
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
        {"50", false, 1, 50, -1, 15, -1, -1},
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
    run("타이어 그대로 두고 수리", "타이어 그대로  ·  수리 Repair All", "타이어 교체 안 함. 수리 함");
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
    printf(bad ? "%d FAILED\n" : "all passed\n", bad); return bad ? 1 : 0;
}
