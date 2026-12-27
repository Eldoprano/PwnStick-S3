#include "../src/GamePads.h"
#include <cassert>
#include <set>

struct Report { int x, y, buttons, hat; } reports[4];
bool sendStick(int player, int8_t x, int8_t y, uint8_t buttons, uint8_t hat) {
    reports[player] = {x,y,buttons,hat};
    return true;
}

struct Keyboard {
    std::set<char> keys;
    void press(char c) { assert(keys.size() < 6 && keys.insert(c).second); }
    void release(char c) { assert(keys.erase(c)); }
};

int main() {
    auto remote = [](const char* msg, bool ble) {
        return allowGameRemote(reinterpret_cast<const uint8_t*>(msg), strlen(msg), ble);
    };
    for (auto msg : {"M:1,2", "C:l", "D:r", "U:r", "W:1"})
        assert(remote(msg, false) && remote(msg, true));
    for (auto msg : {"K:q", "B:1", "E:1", "H:ctrl,1", "P:shift", "A:arrowup"})
        assert(remote(msg, false) && !remote(msg, true));
    for (auto msg : {"A:macro", "T:ble", "I:img", "B:list", "V:paste", "A:arrowupx"})
        assert(!remote(msg, false) && !remote(msg, true));
    Keyboard k;
    GamePads pads;
    assert(!pads.active());
    assert(pads.join(10, 0) == 1 && pads.join(20, 0) == 2);
    assert(pads.join(10, 0) == 1 && !pads.join(30, 0));
    assert(!pads.update(30, 1, 0, k));
    pads.update(10, 25, 0, k);
    pads.update(20, 25, 0, k);
    assert(k.keys == std::set<char>({'w','d','k','8','6','h'}));
    pads.update(20, 57, 800, k);
    assert(k.keys.size() == 6);
    pads.cleanup(1500, k);
    assert(k.keys == std::set<char>({'8','6','h','g'}));
    assert(pads.join(30, 1500) == 1);
    pads.update(30, 2048, 1500, k);
    pads.cleanup(1501, k, 20);
    assert(k.keys == std::set<char>({'2'}));
    pads.cleanup(3000, k);
    assert(!pads.active() && k.keys.empty());
    k.press('w'); // held on the independent remote
    assert(pads.join(14, 0, true, 4) == 4);
    assert(!pads.join(15, 0, true, 4));
    for (int i = 1; i <= 3; ++i) assert(pads.join(10+i, 0, true) == i);
    assert(!pads.join(15, 0, true));
    pads.update(13, 25, 0, k, true);
    pads.update(14, 4090, 0, k, true);
    assert(reports[2].hat == 2 && reports[2].buttons == 1);
    assert(reports[3].hat == 4 && reports[3].buttons == 255);
    assert(hatDirection(15) == 0);
    pads.update(11, 16, 0, k, true, -89, 0);
    pads.update(12, 32, 0, k, true, 0, 127);
    assert(k.keys == std::set<char>({'w'}) && reports[0].x == -89 && reports[0].buttons == 1);
    pads.cleanup(1, k, 11);
    assert(!reports[0].x && !reports[0].buttons && reports[1].y == 127);
    assert(reports[2].hat == 2 && reports[3].buttons == 255);
    assert(pads.join(15, 1, true) == 1);
    pads.cleanup(1501, k);
    assert(!pads.active() && !reports[2].hat && !reports[3].buttons);
    assert(k.keys == std::set<char>({'w'}));
    k.release('w');
    assert(!reports[1].y && !reports[1].buttons);
    std::set<char> all;
    for (int p = 1; p <= 2; ++p) {
        pads.join(p, 0);
        for (int i = 0; i < 12; ++i) {
            pads.update(p, 1 << i, 0, k);
            assert(k.keys.size() == 1 && all.insert(*k.keys.begin()).second);
        }
        pads.update(p, 0, 0, k);
    }
}
