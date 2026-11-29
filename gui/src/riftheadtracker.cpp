#include "riftheadtracker.h"
#include "riftviture.h"

#include <QDateTime>
#include <QLoggingCategory>

#include <algorithm>
#include <cmath>
#include <cstring>

#if defined(__linux__)
#include <fcntl.h>
#include <sys/ipc.h>
#include <sys/mman.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <unistd.h>
#define RIFT_HEADTRACK_SUPPORTED 1
#endif

Q_LOGGING_CATEGORY(riftHead, "riftplay.headtracker");

namespace {
// Breezy Desktop shared memory layout, version 5 (XRLinuxDriver src/plugins/breezy_desktop.c)
constexpr int BD_VERSION = 5;
constexpr int BD_CONFIG_END = 1 + 1 + 4 * 4 + 4 * 2 + 4 + 4 + 1 + 1;          // 36
constexpr int BD_DATE_OFFSET = BD_CONFIG_END + 1 + 4 * 16 + 4 * 3;              // 113
constexpr int BD_ORIENTATION_OFFSET = BD_DATE_OFFSET + 8;                        // 121
constexpr int BD_SIZE = BD_ORIENTATION_OFFSET + 4 * 16 + 1;                      // 186
constexpr int64_t STALE_MS = 1500;

int64_t nowMs() { return QDateTime::currentMSecsSinceEpoch(); }

float wrapAngle(float a)
{
    while (a > float(M_PI)) a -= 2.0f * float(M_PI);
    while (a < -float(M_PI)) a += 2.0f * float(M_PI);
    return a;
}
}

RiftHeadTracker::~RiftHeadTracker()
{
    closeAll();
}

void RiftHeadTracker::closeAll()
{
#ifdef RIFT_HEADTRACK_SUPPORTED
    if (bd_map)
        munmap(const_cast<uint8_t *>(bd_map), BD_SIZE);
    if (bd_fd >= 0)
        close(bd_fd);
    if (sombrero)
        shmdt(sombrero);
#endif
    bd_map = nullptr;
    bd_fd = -1;
    sombrero = nullptr;
}

bool RiftHeadTracker::openBreezyDesktop()
{
#ifdef RIFT_HEADTRACK_SUPPORTED
    int fd = open("/dev/shm/breezy_desktop_imu", O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return false;
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size < BD_SIZE) {
        close(fd);
        return false;
    }
    void *map = mmap(nullptr, BD_SIZE, PROT_READ, MAP_SHARED, fd, 0);
    if (map == MAP_FAILED) {
        close(fd);
        return false;
    }
    bd_fd = fd;
    bd_map = static_cast<const uint8_t *>(map);
    qCInfo(riftHead) << "Using Breezy Desktop head tracking data";
    return true;
#else
    return false;
#endif
}

bool RiftHeadTracker::openSombrero()
{
#ifdef RIFT_HEADTRACK_SUPPORTED
    const char *path = "/tmp/shader_runtime_pose_orientation";
    if (access(path, F_OK) != 0)
        return false;
    key_t key = ftok(path, 0);
    if (key == -1)
        return false;
    int id = shmget(key, 0, 0);
    if (id == -1)
        return false;
    void *mem = shmat(id, nullptr, SHM_RDONLY);
    if (mem == reinterpret_cast<void *>(-1))
        return false;
    sombrero = static_cast<const float *>(mem);
    qCInfo(riftHead) << "Using XR driver (Breezy Gaming) head tracking data";
    return true;
#else
    return false;
#endif
}

bool RiftHeadTracker::readQuaternion(float q[4])
{
    if (bd_map) {
        if (bd_map[0] == BD_VERSION && bd_map[1]) {
            uint8_t rec[BD_SIZE - BD_DATE_OFFSET];
            // the driver writes in place; retry until the parity byte matches
            for (int attempt = 0; attempt < 3; ++attempt) {
                std::memcpy(rec, bd_map + BD_DATE_OFFSET, sizeof(rec));
                uint8_t parity = 0;
                for (size_t i = 0; i < 8 + 4 * 16; ++i)
                    parity ^= rec[i];
                if (parity != rec[8 + 4 * 16])
                    continue;
                uint64_t stamp;
                std::memcpy(&stamp, rec, sizeof(stamp));
                std::memcpy(q, rec + 8, sizeof(float) * 4);
                if (stamp != last_bd_stamp) {
                    last_bd_stamp = stamp;
                    last_change_ms = nowMs();
                }
                return nowMs() - last_change_ms < STALE_MS;
            }
            return false;
        }
        return false;
    }
    if (sombrero) {
        std::memcpy(q, sombrero, sizeof(float) * 4);
        if (std::memcmp(q, last_q, sizeof(last_q)) != 0) {
            std::memcpy(last_q, q, sizeof(last_q));
            last_change_ms = nowMs();
        }
        // the identity quaternion means "reset / not calibrated"
        if (q[0] == 0.0f && q[1] == 0.0f && q[2] == 0.0f)
            return false;
        return nowMs() - last_change_ms < STALE_MS * 4;
    }
    return false;
}

bool RiftHeadTracker::needsPermission() const
{
    return viture && viture->permissionDenied();
}

// XRLinuxDriver sources (Breezy Desktop / Breezy Gaming IPC)
bool RiftHeadTracker::readDriver(float &cur_yaw, float &cur_pitch, float &cur_roll)
{
    const int64_t now = nowMs();
    if (!bd_map && !sombrero) {
        if (now < next_open_attempt_ms)
            return false;
        next_open_attempt_ms = now + 2000;
        if (!openBreezyDesktop() && !openSombrero())
            return false;
        last_change_ms = now;
    }

    float q[4];
    if (!readQuaternion(q)) {
        // fall back to the other source if this one went quiet
        if (now - last_change_ms > STALE_MS * 4) {
            closeAll();
            next_open_attempt_ms = now + 2000;
        }
        return false;
    }

    // quaternion x, y, z, w in NWU (x forward, y left, z up)
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    cur_yaw = std::atan2(2.0f * (w * z + x * y), 1.0f - 2.0f * (y * y + z * z));
    const float sinp = std::clamp(2.0f * (w * y - z * x), -1.0f, 1.0f);
    cur_pitch = -std::asin(sinp); // NWU: positive rotation about y tilts down
    // positive rotation about x (forward) lifts the left side: right ear down
    cur_roll = std::atan2(2.0f * (w * x + y * z), 1.0f - 2.0f * (x * x + y * y));
    return true;
}

bool RiftHeadTracker::poll(float &yaw, float &pitch, float &roll)
{
    // native VITURE first: lowest latency, nothing to install
    if (!viture)
        viture = std::make_unique<RiftViture>();

    float cur_yaw = 0.0f, cur_pitch = 0.0f, cur_roll = 0.0f;
    float roll_deg, pitch_deg, yaw_deg;
    bool ok = false;
    if (viture->read(roll_deg, pitch_deg, yaw_deg)) {
        // VITURE reports fused euler angles in degrees
        cur_yaw = yaw_deg * float(M_PI) / 180.0f;
        cur_pitch = -pitch_deg * float(M_PI) / 180.0f;
        cur_roll = roll_deg * float(M_PI) / 180.0f;
        ok = true;
    } else {
        ok = readDriver(cur_yaw, cur_pitch, cur_roll);
    }
    if (!ok) {
        if (is_connected.exchange(false))
            have_origin = false;
        return false;
    }
    is_connected.store(true);

    if (recenter_requested.exchange(false) || !have_origin) {
        origin_yaw = cur_yaw;
        origin_pitch = cur_pitch;
        origin_roll = cur_roll;
        have_origin = true;
    }
    yaw = wrapAngle(cur_yaw - origin_yaw);
    pitch = cur_pitch - origin_pitch;
    roll = wrapAngle(cur_roll - origin_roll);
    return true;
}
