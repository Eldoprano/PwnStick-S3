# PwnStick-S3

Built specifically for the **LILYGO® T-Dongle-S3** (ESP32-S3). It lets you control the keyboard and mouse via an Access Point created by the dongle. It can also act as a bluetooth keyboard and mouse.

**Hardware:** [Buy LILYGO® T-Dongle-S3 (With LCD) on AliExpress](https://ja.aliexpress.com/item/1005004860003638.html)

<p align="center">
  <img src=".github/PwnStick.png" width="600">
</p>
<!-- <p align="center">
  <img src=".github/gui_main.png" height="420">
  <img src=".github/gui_macros.png" height="420">
</p> -->


## Features

### 1. Dual-Mode Wireless HID Control (USB & BLE)
*   **Keyboard Injection:** Low-latency keystroke streaming via WebSockets. Supports international character sets, paste-streaming, and custom macros for Windows, Linux, and Media controls.
*   **Dual Transport Layers:** Switch between injecting payloads over the physical USB connection or wirelessly over Bluetooth (BLE) with the click of a button in the Web UI.

### 2. Precision Trackpad & Gestures
*   **Two-Finger Scroll:** The mobile-friendly web trackpad natively supports two-finger scrolling—drag two fingers to scroll up and down.
*   **Multi-touch Clicks:** Supports one-finger tap for left-click and two-finger tap for right-click.

### 3. Media Beaming Engine
*   **Image & GIF Uploader:** Upload, crop, and beam static images or animated GIFs directly from your browser to the dongle's LCD screen. Full support for zooming, rotating, and panning before uploading.

### 4. Phone gamepads for up to four players

Connect each phone to **PwnStick** over Wi-Fi. Open **http://192.168.4.1/game** in a regular browser or tap **Gamepad** on the remote. USB is the default PC connection. For Bluetooth, pair the PC and select BLE Mode before anyone joins. Both phones still use Wi-Fi.

**USB supports four independent gamepads.** Tap the gear to open **Controller settings**. Leave the player menu on Auto for the first free slot, or select P1–P4. A busy slot stays with its current player. Choosing a new slot releases your previous one. A hidden page gives up its slot and a silent connection times out after 1.5 seconds.

In your emulator, assign a generic USB HID gamepad to each player. Press A on one phone at a time to identify each device. Bind the D-pad (hat switch) for Classic or Retro, and X/Y for Analog. If you previously used keyboard bindings for Classic or Retro over USB, switch those profiles to gamepad input.

Your physical keyboard and mouse remain available. For the dongle's web keyboard and trackpad, open **http://192.168.4.1/** on another device while playing over USB. The access point allows six clients. Macros, paste, uploads and transport switching stay paused until all players leave.

Rotate to landscape and choose **Fullscreen** in settings where supported. In Classic and Retro, slide your thumb between directions without lifting it. The center is neutral and the corners give diagonals. You can hold an action button with your other thumb.

Tap the gear, then **Haptics** to turn haptics off or back on. The browser remembers your choice when local storage is available. **N/A** means the browser has no vibration API. Supported phones give a short pulse on each new button press.

During fullscreen play the controller requests landscape orientation and keeps the screen awake where supported. The dongle uses HTTP, so most browsers block the native screen wake lock. A small, silent looping video beside the player number may keep the screen on instead. If your phone still dims, adjust its display timeout. Exit fullscreen to stop the wake request and release the orientation lock.

Choose a layout in settings on each phone. Opening settings releases held controls and keeps your player slot. Tap **Done** to resume.

- **Classic** uses the D-pad, A/B/X/Y, shoulders, Select and Start.
- **Retro** keeps the D-pad, two larger A/B buttons, Select and Start.
- **Analog · USB** sends a real stick and eight buttons through the player's USB HID gamepad. Choose a generic gamepad in your emulator and bind X/Y and buttons 1–8 (A, B, X, Y, L, R, Select, Start). Some systems number buttons from 0. Move from the center toward the rim for progressively stronger input. The center has a small dead zone and releasing the stick returns it to neutral. Each axis spans −127 to +127. The Bluetooth driver supports only the digital layouts.

**Bluetooth supports two players** using Classic or Retro. The web trackpad stays available, and web typing pauses while players share the keyboard. Select keyboard input in your emulator and bind the buttons below. Numbers use the top row. The PC sees one keyboard with six simultaneous keys total. Additional held buttons take effect as keys free up.

| Control | Player 1 | Player 2 |
| --- | --- | --- |
| Up / Down / Left / Right | W / S / A / D | 8 / 5 / 4 / 6 |
| A / B / X / Y | K / J / I / U | H / G / Y / T |
| L / R | M / N | F / R |
| Select / Start | 1 / 2 | 9 / 0 |

**Security:** The existing access point has no password. Anyone nearby can join and use the remote, including during USB games. Use only in a trusted setting.

---

## Installation

This project is built using **PlatformIO**. You can upload the firmware using either the VS Code GUI or the Command Line Interface (CLI).

### ⚠️ Important: Bootloader Mode
Before uploading the firmware, you must put the T-Dongle-S3 into **Bootloader Mode**. 
1. Press and **hold** the button on the back of the dongle.
2. While holding the button, plug the dongle into your computer's USB port.
3. Once inserted, you can release the button. The device is now ready to be flashed.

### Option A: VS Code (GUI)
1.  Clone this repository.
2.  Open the project folder in VS Code with the [PlatformIO extension](https://marketplace.visualstudio.com/items?itemName=platformio.platformio-ide) installed.
3.  Put the dongle into Bootloader Mode and connect it.
4.  Click the **Upload** icon (arrow) in the bottom PlatformIO toolbar.

### Option B: Command Line (CLI)
1.  Ensure you have **Python** installed, then install the **PlatformIO Core**:
    ```bash
    pip install platformio
    ```
2.  Put the dongle into Bootloader Mode and connect it.
3.  Navigate to the project directory in your terminal.
4.  Run the compile and upload command:
    ```bash
    pio run -t upload
    ```
    *If you have multiple devices connected, you may need to specify the port: `pio run -t upload --upload-port /dev/ttyACM0`.*

**After Upload:** The device will reboot and host a WiFi AP named **`PwnStick`**. Connect to it and access the interface at `http://192.168.4.1/`.

---

## Where is what

*   **Logic & UI:** The core application, including the embedded HTML/JavaScript dashboard and the WebSocket logic, is located in `src/main.cpp`.
*   **HID Drivers:** The transport layer is abstracted in `src/HidDriver.h`, with specific implementations for USB (`src/UsbHidDriver.cpp`) and Bluetooth (`src/BleHidDriver.cpp`).
*   **Hardware Drivers:** Low-level display handling is managed by `src/esp_lcd_st7735.c` and `src/esp_lcd_st7735.h`.
