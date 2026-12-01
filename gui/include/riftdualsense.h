#ifndef RIFTPLAY_DUALSENSE_H
#define RIFTPLAY_DUALSENSE_H

#include <atomic>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>
#include <QString>

// Direct DualSense / DualSense Edge access over /dev/hidraw, for what SDL
// can't do on a handheld:
//  - HD haptics over Bluetooth: the console sends the voice-coil haptics as
//    3 kHz stereo audio; over USB that goes to the controller's audio device,
//    over Bluetooth it travels inside HID output report 0x32. Report layout
//    from the reverse engineering in SAxense by egormanga
//    (https://apps.sdore.me/SAxense, MPL-2.0), implemented independently.
//  - adaptive triggers when Steam Input hides the real controller behind a
//    virtual pad (Game Mode): the effect report (0x31 Bluetooth, 0x02 USB)
//    is written directly, with the same layout SDL uses.
class RiftDualSense
{
public:
    RiftDualSense() = default;
    ~RiftDualSense();

    // open the first DualSense found (Bluetooth preferred); false if none or no permission
    bool open();
    void close();
    bool isOpen() const { return fd >= 0; }
    bool bluetooth() const { return is_bt; }

    // HD haptics (Bluetooth only; over USB the audio device is used)
    bool startHaptics();
    bool hapticsActive() const { return running.load(); }
    // interleaved stereo S16 at 3000 Hz, as received from the console
    void pushHaptics(const int16_t *samples, size_t frames, float gain);

    // adaptive trigger effects as sent by the console (type + 10 parameters)
    bool setTriggers(uint8_t type_left, const uint8_t *data_left, uint8_t type_right, const uint8_t *data_right, uint8_t intensity);

    // lightbar colour as sent by the console (police lights, health, ...)
    bool setLightbar(uint8_t r, uint8_t g, uint8_t b);

    // "bt", "usb" or empty: a DualSense on this machine, regardless of permissions
    static QString connection();

private:
    void run();
    bool sendHaptics(const uint8_t *samples64);
    bool writeReport(const uint8_t *data, size_t len);
    bool sendEffects(const uint8_t *fx47);

    int fd = -1;
    bool is_bt = false;
    std::mutex write_lock;
    std::atomic<bool> running{false};
    std::thread worker;
    std::mutex queue_lock;
    std::vector<int8_t> queue; // interleaved L/R, 8 bit
    uint8_t counter = 0;
};

#endif
