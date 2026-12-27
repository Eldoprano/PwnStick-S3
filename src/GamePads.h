#pragma once
#include <stdint.h>

bool sendStick(int player, int8_t x, int8_t y, uint8_t buttons);

// Bit order: up down left right A B X Y L R Select Start.
class GamePads {
    struct Seat {
        uint32_t id = 0, seen = 0;
        bool needsCenter = false;
        uint16_t held = 0, sent = 0;
    } seats[2];

    // Both transports use six-key keyboard reports. Release before filling
    // free positions so held inputs that didn't fit get another chance.
    template<class Keyboard>
    void sync(Keyboard& keyboard) {
        static const char keys[][13] = {"wsadkjiumn12", "8546hgytfr90"};
        int available = 6;
        for (int p = 0; p < 2; ++p) {
            auto& seat = seats[p];
            for (int i = 0; i < 12; ++i) {
                uint16_t bit = 1 << i;
                if (!(seat.sent & bit)) continue;
                if (seat.held & bit) --available;
                else {
                    keyboard.release(keys[p][i]);
                    seat.sent &= ~bit;
                }
            }
        }
        for (int p = 0; p < 2; ++p) {
            auto& seat = seats[p];
            for (int i = 0; i < 12 && available; ++i) {
                uint16_t bit = 1 << i;
                if (seat.held & ~seat.sent & bit) {
                    keyboard.press(keys[p][i]);
                    seat.sent |= bit;
                    --available;
                }
            }
        }
    }

public:
    bool active() const { return seats[0].id || seats[1].id; }

    int join(uint32_t id, uint32_t now) {
        for (int p = 0; p < 2; ++p)
            if (seats[p].id == id) return p + 1;
        for (int p = 0; p < 2; ++p) {
            if (seats[p].id) continue;
            seats[p].id = id;
            seats[p].seen = now;
            return p + 1;
        }
        return 0;
    }

    template<class Keyboard>
    bool update(uint32_t id, uint16_t mask, uint32_t now, Keyboard& keyboard,
                bool analog = false, int8_t x = 0, int8_t y = 0) {
        for (auto& seat : seats) {
            if (seat.id != id) continue;
            seat.seen = now;
            uint8_t buttons = mask >> 4;
            if (analog) mask = 0;
            if (seat.held != mask) {
                seat.held = mask;
                sync(keyboard);
            }
            if (analog) {
                sendStick(&seat - seats, x, y, buttons);
                seat.needsCenter = true;
            } else if (seat.needsCenter) {
                seat.needsCenter = !sendStick(&seat - seats, 0, 0, 0);
            }
            return true;
        }
        return false;
    }

    template<class Keyboard>
    void cleanup(uint32_t now, Keyboard& keyboard, uint32_t disconnected = 0) {
        bool changed = false;
        for (auto& seat : seats) {
            if (seat.id && (seat.id == disconnected || now - seat.seen >= 1500)) {
                seat.id = seat.held = 0;
                seat.seen = now - 30;
                changed = true;
            }
            if (!seat.id && seat.needsCenter && now - seat.seen >= 30) {
                seat.needsCenter = !sendStick(&seat - seats, 0, 0, 0);
                seat.seen = now;
            }
        }
        if (changed) sync(keyboard);
    }
};
