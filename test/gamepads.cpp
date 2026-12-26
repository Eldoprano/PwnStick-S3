#include "../src/GamePads.h"
#include <cassert>
#include <set>

struct Keyboard {
    std::set<char> keys;
    void press(char c) { assert(keys.size() < 6 && keys.insert(c).second); }
    void release(char c) { assert(keys.erase(c)); }
};

int main() {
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
