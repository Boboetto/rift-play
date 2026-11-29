#ifndef RIFTPLAY_HEADTRACKER_H
#define RIFTPLAY_HEADTRACKER_H

#include <atomic>
#include <cstdint>
#include <memory>

class RiftViture;

// Rift Play: reads head orientation published by XRLinuxDriver (the open source
// driver behind Breezy Desktop / Breezy Gaming, supports VITURE, XREAL, Rokid,
// RayNeo on x86_64 and aarch64) and turns it into a screen offset, so the
// stream can be anchored in space on XR glasses.
//
// Sources, in order:
//   0. native VITURE over /dev/hidraw (RiftViture), no driver needed
//   1. /dev/shm/breezy_desktop_imu (Breezy Desktop data layout v5)
//   2. SysV shared memory keyed on /tmp/shader_runtime_pose_orientation
//      (the Breezy Gaming / Vulkan layer IPC, 16 floats)
// Only the render thread calls poll(); recenter() is safe from any thread.
class RiftHeadTracker
{
public:
    ~RiftHeadTracker();

    // returns true when fresh orientation is available; radians, relative to the
    // recentered origin. yaw > 0: head turned left (full 360 degrees, wrapped to
    // -pi..pi), pitch > 0: head tilted up, roll > 0: right ear down
    bool poll(float &yaw, float &pitch, float &roll);
    void recenter() { recenter_requested.store(true); }
    bool connected() const { return is_connected.load(); }
    // native VITURE glasses found but /dev/hidraw needs a udev rule
    bool needsPermission() const;

private:
    bool readQuaternion(float q[4]);
    bool readDriver(float &yaw, float &pitch, float &roll);
    std::unique_ptr<RiftViture> viture;
    bool openBreezyDesktop();
    bool openSombrero();
    void closeAll();

    int bd_fd = -1;
    const uint8_t *bd_map = nullptr;
    const float *sombrero = nullptr;
    int64_t next_open_attempt_ms = 0;
    uint64_t last_bd_stamp = 0;
    int64_t last_change_ms = 0;
    float last_q[4] = {0, 0, 0, 1};

    bool have_origin = false;
    float origin_yaw = 0.0f;
    float origin_pitch = 0.0f;
    float origin_roll = 0.0f;
    std::atomic<bool> recenter_requested{true};
    std::atomic<bool> is_connected{false};
};

#endif
