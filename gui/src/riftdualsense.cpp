// Direct DualSense access for Rift Play: HD haptics over Bluetooth (report
// 0x32, protocol facts from SAxense by egormanga, https://apps.sdore.me/SAxense,
// MPL-2.0, implemented independently) and adaptive triggers (effect report
// layout as in SDL's HIDAPI PS5 driver).

#include "riftdualsense.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLoggingCategory>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <unistd.h>

Q_LOGGING_CATEGORY(riftDs, "chiaki.dualsense", QtInfoMsg)

namespace {

constexpr int HAPTICS_REPORT_LEN = 142; // report id + 137 payload + crc32
constexpr int SAMPLE_BYTES = 64;        // 32 stereo frames
constexpr int SAMPLE_RATE = 3000;
constexpr long PERIOD_NS = 1000000000L * SAMPLE_BYTES / (SAMPLE_RATE * 2); // ~10.67 ms
constexpr size_t MAX_QUEUE = SAMPLE_BYTES * 6; // ~64 ms, keeps haptics in sync with the picture
constexpr int IDLE_REPORTS = 50;        // keep sending silence ~0.5 s, then pause

// CRC-32 of a Bluetooth output report; the 0xA2 HIDP header is part of it
uint32_t crc32Bt(const uint8_t *data, size_t size)
{
    uint32_t crc = ~0xEADA2D49u; // state after feeding 0xA2
    while (size--) {
        crc ^= *data++;
        for (int i = 0; i < 8; i++)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

void putCrc(uint8_t *report, size_t len)
{
    const uint32_t crc = crc32Bt(report, len - 4);
    report[len - 4] = uint8_t(crc);
    report[len - 3] = uint8_t(crc >> 8);
    report[len - 2] = uint8_t(crc >> 16);
    report[len - 1] = uint8_t(crc >> 24);
}

struct Node { QString path; bool bt = false; };

// DualSense 054C:0CE6 or Edge 054C:0DF2; Bluetooth (bus 0005) first
Node findHidraw()
{
    Node usb;
    const QDir dir(QStringLiteral("/sys/class/hidraw"));
    for (const QString &node : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QFile uevent(dir.filePath(node) + QStringLiteral("/device/uevent"));
        if (!uevent.open(QIODevice::ReadOnly))
            continue;
        const QString text = QString::fromLatin1(uevent.readAll()).toUpper();
        const bool ds = text.contains(QStringLiteral(":0000054C:00000CE6")) || text.contains(QStringLiteral(":0000054C:00000DF2"));
        if (!ds)
            continue;
        // a handheld's built-in pad emulated as a DualSense (ArmadaOS / HHD /
        // InputPlumber "DualSense" mode) is a virtual USB device: not the real one.
        // (Bluetooth controllers are virtual too, via uhid, so only USB is checked.)
        const QString real = QFileInfo(dir.filePath(node) + QStringLiteral("/device")).canonicalFilePath();
        if (text.contains(QStringLiteral("HID_ID=0003:")) && real.contains(QStringLiteral("/virtual/")))
            continue;
        if (text.contains(QStringLiteral("HID_ID=0005:")))
            return {QStringLiteral("/dev/") + node, true};
        if (text.contains(QStringLiteral("HID_ID=0003:")) && usb.path.isEmpty())
            usb = {QStringLiteral("/dev/") + node, false};
    }
    return usb;
}

}

RiftDualSense::~RiftDualSense()
{
    close();
}

QString RiftDualSense::connection()
{
    const Node n = findHidraw();
    if (n.path.isEmpty())
        return {};
    return n.bt ? QStringLiteral("bt") : QStringLiteral("usb");
}

bool RiftDualSense::open()
{
    if (fd >= 0)
        return true;
    const Node n = findHidraw();
    if (n.path.isEmpty())
        return false;
    fd = ::open(n.path.toLocal8Bit().constData(), O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        qCWarning(riftDs) << "DualSense found at" << n.path << "but it can't be opened:" << strerror(errno);
        return false;
    }
    is_bt = n.bt;
    qCInfo(riftDs) << "DualSense opened directly on" << n.path << (is_bt ? "(Bluetooth)" : "(USB)");
    return true;
}

void RiftDualSense::close()
{
    if (running.exchange(false) && worker.joinable())
        worker.join();
    if (worker.joinable())
        worker.join();
    if (fd >= 0) {
        ::close(fd);
        fd = -1;
    }
}

bool RiftDualSense::writeReport(const uint8_t *data, size_t len)
{
    std::lock_guard<std::mutex> guard(write_lock);
    return fd >= 0 && ::write(fd, data, len) == ssize_t(len);
}

bool RiftDualSense::setTriggers(uint8_t type_left, const uint8_t *data_left, uint8_t type_right, const uint8_t *data_right, uint8_t intensity)
{
    if (fd < 0)
        return false;
    // effect block (47 bytes), same layout as SDL's DS5EffectsState_t
    uint8_t fx[47] = {};
    fx[0] = 0x04 | 0x08;     // enable both trigger effects
    fx[1] = 0x40;            // apply the effect intensity below
    fx[10] = type_right;
    memcpy(fx + 11, data_right, 10);
    fx[21] = type_left;
    memcpy(fx + 22, data_left, 10);
    fx[36] = intensity;
    return sendEffects(fx);
}

bool RiftDualSense::setLightbar(uint8_t red, uint8_t green, uint8_t blue)
{
    if (fd < 0)
        return false;
    uint8_t fx[47] = {};
    fx[1] = 0x04;            // enable LED colour
    fx[44] = red;
    fx[45] = green;
    fx[46] = blue;
    return sendEffects(fx);
}

// effect block of 47 bytes (SDL's DS5EffectsState_t) in a 0x31 (Bluetooth) or 0x02 (USB) report
bool RiftDualSense::sendEffects(const uint8_t *fx)
{
    if (is_bt) {
        uint8_t r[78] = {};
        r[0] = 0x31;
        r[1] = 0x00;  // tag and sequence
        r[2] = 0x10;
        memcpy(r + 3, fx, 47);
        putCrc(r, sizeof(r));
        return writeReport(r, sizeof(r));
    }
    uint8_t r[48] = {};
    r[0] = 0x02;
    memcpy(r + 1, fx, 47);
    return writeReport(r, sizeof(r));
}

bool RiftDualSense::startHaptics()
{
    if (running.load())
        return true;
    if (fd < 0 || !is_bt)
        return false;
    if (worker.joinable())
        worker.join(); // a previous sender that stopped on errors
    {
        std::lock_guard<std::mutex> guard(queue_lock);
        queue.clear();
    }
    running.store(true);
    worker = std::thread(&RiftDualSense::run, this);
    qCInfo(riftDs) << "DualSense HD haptics over Bluetooth started";
    return true;
}

void RiftDualSense::pushHaptics(const int16_t *samples, size_t frames, float gain)
{
    if (!running.load())
        return;
    std::lock_guard<std::mutex> guard(queue_lock);
    for (size_t i = 0; i < frames * 2; i++) {
        const int v = int(samples[i] * gain) >> 8;
        queue.push_back(int8_t(std::clamp(v, -128, 127)));
    }
    if (queue.size() > MAX_QUEUE) // fell behind (network stall): drop the oldest
        queue.erase(queue.begin(), queue.begin() + (queue.size() - MAX_QUEUE));
}

bool RiftDualSense::sendHaptics(const uint8_t *samples64)
{
    uint8_t r[HAPTICS_REPORT_LEN] = {};
    r[0] = 0x32;        // report id
    r[1] = 0x00;        // tag and sequence
    // sub-packet 0x11 (sized), 7 bytes; the last one is a running counter
    r[2] = 0x80 | 0x11;
    r[3] = 7;
    r[4] = 0xFE;
    r[9] = 0xFF;
    r[10] = counter++;
    // sub-packet 0x12 (sized): 64 bytes of 8-bit stereo haptic samples at 3 kHz
    r[11] = 0x80 | 0x12;
    r[12] = SAMPLE_BYTES;
    memcpy(r + 13, samples64, SAMPLE_BYTES);
    putCrc(r, sizeof(r));
    return writeReport(r, sizeof(r));
}

void RiftDualSense::run()
{
    timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);
    int idle = IDLE_REPORTS;
    int failures = 0;
    while (running.load()) {
        next.tv_nsec += PERIOD_NS;
        while (next.tv_nsec >= 1000000000L) {
            next.tv_nsec -= 1000000000L;
            next.tv_sec++;
        }
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, nullptr);

        uint8_t chunk[SAMPLE_BYTES] = {};
        bool have = false;
        {
            std::lock_guard<std::mutex> guard(queue_lock);
            if (!queue.empty()) {
                const size_t n = std::min(queue.size(), size_t(SAMPLE_BYTES));
                memcpy(chunk, queue.data(), n);
                queue.erase(queue.begin(), queue.begin() + n);
                have = true;
            }
        }
        if (have)
            idle = 0;
        else if (idle >= IDLE_REPORTS)
            continue; // nothing playing: don't flood the Bluetooth link
        else
            idle++;

        if (sendHaptics(chunk)) {
            failures = 0;
        } else if (++failures > 100) {
            qCWarning(riftDs) << "Bluetooth haptics stopped, controller not responding:" << strerror(errno);
            running.store(false);
        }
    }
}
