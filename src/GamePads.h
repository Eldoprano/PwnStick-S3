#pragma once
#include <stdint.h>
#include <string.h>

// Mouse actions work with either transport. Only USB has a separate keyboard.
inline bool allowGameRemote(const uint8_t* data, size_t len, bool ble) {
    if (len < 2 || !data[0] || data[1] != ':') return false;
    if (strchr("MDCUW", data[0])) return true;
    if (ble) return false;
    if (strchr("KEHP", data[0])) return true;
    static const char* const actions[] = {
        "B:1", "A:arrowup", "A:arrowdown", "A:arrowleft", "A:arrowright", "A:cb"
    };
    for (const char* action : actions)
        if (len == strlen(action) && !memcmp(data, action, len)) return true;
    return false;
}

bool sendStick(int player, int8_t x, int8_t y, uint8_t buttons, uint8_t hat);

// HID hat values run clockwise from north. Opposing directions cancel.
inline uint8_t hatDirection(uint16_t mask) {
    int x = !!(mask & 8) - !!(mask & 4);
    int y = !!(mask & 2) - !!(mask & 1);
    static const uint8_t hats[3][3] = {{8,1,2}, {7,0,3}, {6,5,4}};
    return hats[y + 1][x + 1];
}

// Bit order: up down left right A B X Y L R Select Start.
class GamePads {
    struct Seat {
        uint32_t id = 0, seen = 0;
        bool needsCenter = false;
        uint16_t held = 0, sent = 0;
    } seats[4];

    // Only the first two seats can use the BLE keyboard. Release before filling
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
    bool active() const {
        for (const auto& seat : seats) if (seat.id) return true;
        return false;
    }

    int join(uint32_t id, uint32_t now, bool usb = false, int requested = 0) {
        int limit = usb ? 4 : 2;
        if (!id || requested < 0 || requested > limit) return 0;
        for (int p = 0; p < limit; ++p)
            if (seats[p].id == id) return p + 1;
        for (int p = 0; p < limit; ++p) {
            if (seats[p].id || (requested && requested != p + 1)) continue;
            seats[p].id = id;
            seats[p].seen = now;
            return p + 1;
        }
        return 0;
    }

    template<class Keyboard>
    bool update(uint32_t id, uint16_t mask, uint32_t now, Keyboard& keyboard,
                bool usb = false, int8_t x = 0, int8_t y = 0) {
        for (auto& seat : seats) {
            if (seat.id != id) continue;
            seat.seen = now;
            uint8_t buttons = mask >> 4;
            uint8_t hat = hatDirection(mask);
            if (usb) mask = 0;
            if (seat.held != mask) {
                seat.held = mask;
                sync(keyboard);
            }
            if (usb) {
                sendStick(&seat - seats, x, y, buttons, hat);
                seat.needsCenter = true;
            } else if (seat.needsCenter) {
                seat.needsCenter = !sendStick(&seat - seats, 0, 0, 0, 0);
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
                seat.needsCenter = !sendStick(&seat - seats, 0, 0, 0, 0);
                seat.seen = now;
            }
        }
        if (changed) sync(keyboard);
    }
};
