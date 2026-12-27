#include "USBHID.h"

// Four top-level collections on the existing HID interface, one per phone.
static const uint8_t descriptors[] = {
    TUD_HID_REPORT_DESC_GAMEPAD(HID_REPORT_ID(7)),
    TUD_HID_REPORT_DESC_GAMEPAD(HID_REPORT_ID(8)),
    TUD_HID_REPORT_DESC_GAMEPAD(HID_REPORT_ID(9)),
    TUD_HID_REPORT_DESC_GAMEPAD(HID_REPORT_ID(10))
};

class UsbPads : public USBHIDDevice {
public:
    USBHID hid;
    UsbPads() { hid.addDevice(this, sizeof(descriptors)); }
    uint16_t _onGetDescriptor(uint8_t* dst) override {
        memcpy(dst, descriptors, sizeof(descriptors));
        return sizeof(descriptors);
    }
};

static UsbPads gamepads;

bool sendStick(int player, int8_t x, int8_t y, uint8_t buttons, uint8_t hat) {
    hid_gamepad_report_t report = {};
    report.x = x;
    report.y = y;
    report.hat = hat;
    report.buttons = buttons;
    return gamepads.hid.SendReport(7 + player, &report, sizeof(report), 20);
}
