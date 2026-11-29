// VITURE Gen1 HID protocol (packet framing, CRC, IMU enable command and IMU
// payload layout) adapted from viture_connection.c in
// https://github.com/mgschwan/viture_virtual_display
//   MIT License - Copyright (c) 2025 Michael Gschwandtner
//   Full license text: LICENSES/viture_virtual_display-MIT.txt

#include "riftviture.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLoggingCategory>

#include <cerrno>
#include <cstring>

#if defined(__linux__)
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#define RIFT_VITURE_SUPPORTED 1
#endif

Q_LOGGING_CATEGORY(riftViture, "riftplay.viture");

namespace {
constexpr uint16_t VITURE_VID = 0x35CA;
constexpr uint16_t XREAL_VID = 0x3318;
constexpr int MCU_INTERFACE = 1;
constexpr int IMU_INTERFACE = 0;
constexpr uint16_t CMD_IMU_ONOFF = 0x15;

int64_t nowMs() { return QDateTime::currentMSecsSinceEpoch(); }

uint16_t crc16(const uint8_t *data, size_t len)
{
    // CRC-16-CCITT, polynomial 0x1021, initial value 0
    uint16_t crc = 0;
    for (size_t i = 0; i < len; ++i) {
        crc ^= uint16_t(data[i]) << 8;
        for (int b = 0; b < 8; ++b)
            crc = (crc & 0x8000) ? uint16_t((crc << 1) ^ 0x1021) : uint16_t(crc << 1);
    }
    return crc;
}

float beFloat(const uint8_t *p)
{
    uint8_t tmp[4] = {p[3], p[2], p[1], p[0]};
    float f;
    std::memcpy(&f, tmp, 4);
    return f;
}

struct HidNode {
    QString dev;
    uint16_t vid = 0;
    int iface = -1;
};

// walk /sys/class/hidraw and find nodes with their vendor id and USB interface number
QList<HidNode> hidNodes()
{
    QList<HidNode> out;
    const QDir dir("/sys/class/hidraw");
    for (const QString &name : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString devdir = QDir(dir.filePath(name + "/device")).canonicalPath();
        QFile uevent(devdir + "/uevent");
        if (!uevent.open(QIODevice::ReadOnly))
            continue;
        HidNode node;
        node.dev = "/dev/" + name;
        for (const QByteArray &line : uevent.readAll().split('\n')) {
            if (line.startsWith("HID_ID=")) {
                // HID_ID=0003:000035CA:0000101D
                const QList<QByteArray> parts = line.mid(7).split(':');
                if (parts.size() == 3)
                    node.vid = uint16_t(parts[1].toUInt(nullptr, 16));
            }
        }
        QFile ifn(QDir(devdir).filePath("../bInterfaceNumber"));
        if (ifn.open(QIODevice::ReadOnly))
            node.iface = ifn.readAll().trimmed().toInt(nullptr, 16);
        out.append(node);
    }
    return out;
}
}

RiftViture::RiftViture()
{
#ifdef RIFT_VITURE_SUPPORTED
    worker = std::thread([this]() { run(); });
#endif
}

RiftViture::~RiftViture()
{
    stop.store(true);
    if (worker.joinable())
        worker.join();
    closeDevices();
}

bool RiftViture::glassesPresent()
{
    for (const HidNode &n : hidNodes())
        if (n.vid == VITURE_VID || n.vid == XREAL_VID)
            return true;
    return false;
}

bool RiftViture::needsUdevRule()
{
#ifdef RIFT_VITURE_SUPPORTED
    for (const HidNode &n : hidNodes()) {
        if (n.vid != VITURE_VID || (n.iface != MCU_INTERFACE && n.iface != IMU_INTERFACE))
            continue;
        const int fd = open(QFile::encodeName(n.dev).constData(), O_RDONLY | O_CLOEXEC | O_NONBLOCK);
        if (fd < 0)
            return errno == EACCES || errno == EPERM;
        close(fd);
    }
#endif
    return false;
}

bool RiftViture::read(float &roll, float &pitch, float &yaw) const
{
    if (!is_connected.load() || nowMs() - last_data_ms.load() > 1000)
        return false;
    // seqlock: retry if the reader thread updated in between
    for (int i = 0; i < 4; ++i) {
        const uint32_t s1 = seq.load(std::memory_order_acquire);
        if (s1 & 1)
            continue;
        roll = cur_roll.load(std::memory_order_relaxed);
        pitch = cur_pitch.load(std::memory_order_relaxed);
        yaw = cur_yaw.load(std::memory_order_relaxed);
        if (seq.load(std::memory_order_acquire) == s1)
            return true;
    }
    return false;
}

void RiftViture::closeDevices()
{
#ifdef RIFT_VITURE_SUPPORTED
    if (mcu_fd >= 0) {
        sendCommand(CMD_IMU_ONOFF, 0);
        close(mcu_fd);
    }
    if (imu_fd >= 0)
        close(imu_fd);
#endif
    mcu_fd = imu_fd = -1;
    is_connected.store(false);
}

bool RiftViture::sendCommand(uint16_t cmd, uint8_t value)
{
#ifdef RIFT_VITURE_SUPPORTED
    uint8_t buf[64] = {};
    buf[0] = 0xFF;
    buf[1] = 0xFE;
    const uint16_t len = 0x0C + 1;
    std::memcpy(buf + 4, &len, 2);
    std::memcpy(buf + 0x0E, &cmd, 2);
    buf[0x12] = value;
    const uint16_t crc = crc16(buf + 4, len + 2);
    std::memcpy(buf + 2, &crc, 2);
    return write(mcu_fd, buf, sizeof(buf)) == ssize_t(sizeof(buf));
#else
    return false;
#endif
}

bool RiftViture::openDevices()
{
#ifdef RIFT_VITURE_SUPPORTED
    QString mcu, imu;
    for (const HidNode &n : hidNodes()) {
        if (n.vid != VITURE_VID)
            continue;
        if (n.iface == MCU_INTERFACE)
            mcu = n.dev;
        else if (n.iface == IMU_INTERFACE)
            imu = n.dev;
    }
    if (mcu.isEmpty() || imu.isEmpty()) {
        permission_denied.store(false);
        return false;
    }
    mcu_fd = open(QFile::encodeName(mcu).constData(), O_RDWR | O_CLOEXEC);
    imu_fd = open(QFile::encodeName(imu).constData(), O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    if (mcu_fd < 0 || imu_fd < 0) {
        const bool denied = errno == EACCES || errno == EPERM;
        if (denied && !permission_denied.load())
            qCWarning(riftViture) << "VITURE glasses found but /dev/hidraw is not accessible; a udev rule is needed";
        permission_denied.store(denied);
        if (mcu_fd >= 0) close(mcu_fd);
        if (imu_fd >= 0) close(imu_fd);
        mcu_fd = imu_fd = -1;
        return false;
    }
    permission_denied.store(false);
    if (!sendCommand(CMD_IMU_ONOFF, 1)) {
        qCWarning(riftViture) << "Could not enable the VITURE IMU";
        closeDevices();
        return false;
    }
    qCInfo(riftViture) << "VITURE head tracking connected (" << mcu << imu << ")";
    last_data_ms.store(nowMs());
    is_connected.store(true);
    return true;
#else
    return false;
#endif
}

void RiftViture::run()
{
#ifdef RIFT_VITURE_SUPPORTED
    int64_t next_scan = 0;
    while (!stop.load()) {
        if (imu_fd < 0) {
            if (nowMs() < next_scan) {
                usleep(200 * 1000);
                continue;
            }
            next_scan = nowMs() + 2000;
            if (!openDevices())
                continue;
        }
        struct pollfd pfds[2] = {{imu_fd, POLLIN, 0}, {mcu_fd, POLLIN, 0}};
        const int r = ::poll(pfds, 2, 250);
        if (r < 0 && errno != EINTR) {
            closeDevices();
            continue;
        }
        if (pfds[1].revents & POLLIN) {
            uint8_t drain[64];
            if (::read(mcu_fd, drain, sizeof(drain)) < 0 && errno != EAGAIN)
                closeDevices();
        }
        if ((pfds[0].revents & (POLLERR | POLLHUP)) || (pfds[1].revents & (POLLERR | POLLHUP))) {
            qCInfo(riftViture) << "VITURE glasses disconnected";
            closeDevices();
            continue;
        }
        if (!(pfds[0].revents & POLLIN))
            continue;
        uint8_t pkt[64];
        const ssize_t n = ::read(imu_fd, pkt, sizeof(pkt));
        if (n < 0) {
            if (errno != EAGAIN && errno != EINTR)
                closeDevices();
            continue;
        }
        if (n < 0x12 + 12 || pkt[0] != 0xFF || pkt[1] != 0xFC)
            continue;
        uint16_t len;
        std::memcpy(&len, pkt + 4, 2);
        if (len < 0x0C + 12 || 0x12 + (len - 0x0C) > n)
            continue;
        const uint8_t *payload = pkt + 0x12;
        seq.fetch_add(1, std::memory_order_acq_rel);
        cur_roll.store(beFloat(payload), std::memory_order_relaxed);
        cur_pitch.store(beFloat(payload + 4), std::memory_order_relaxed);
        cur_yaw.store(beFloat(payload + 8), std::memory_order_relaxed);
        seq.fetch_add(1, std::memory_order_acq_rel);
        last_data_ms.store(nowMs());
    }
#endif
}
