#ifndef RIFTPLAY_VITURE_H
#define RIFTPLAY_VITURE_H

#include <atomic>
#include <cstdint>
#include <thread>

// Native head tracking for VITURE glasses (One, One Lite, Pro, Luma family,
// Gen1 protocol) straight over /dev/hidraw: no driver, no SDK, no extra service.
// Protocol based on the MIT-licensed reverse engineering in
// github.com/mgschwan/viture_virtual_display (viture_connection.c).
class RiftViture
{
public:
    RiftViture();
    ~RiftViture();

    // latest orientation in degrees (fused on the glasses); false if no data
    bool read(float &roll, float &pitch, float &yaw) const;
    bool connected() const { return is_connected.load(); }
    // true when hidraw nodes exist but can't be opened (missing udev rule)
    bool permissionDenied() const { return permission_denied.load(); }

    // is any VITURE / XREAL device plugged in (sysfs scan, cheap)
    static bool glassesPresent();
    // VITURE glasses plugged in but their hidraw nodes can't be opened
    static bool needsUdevRule();

private:
    void run();
    bool openDevices();
    void closeDevices();
    bool sendCommand(uint16_t cmd, uint8_t value);

    int mcu_fd = -1;
    int imu_fd = -1;
    std::thread worker;
    std::atomic<bool> stop{false};
    std::atomic<bool> is_connected{false};
    std::atomic<bool> permission_denied{false};
    std::atomic<uint32_t> seq{0};
    std::atomic<float> cur_roll{0}, cur_pitch{0}, cur_yaw{0};
    std::atomic<int64_t> last_data_ms{0};
};

#endif
