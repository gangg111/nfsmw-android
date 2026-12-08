// Automatic GPU turbo on Adreno. The kernel's msm-adreno-tz governor picks the GPU clock from how busy the
// GPU is, not from the frame deadline, so with the frame generator it stayed at 443-607 MHz while the GPU
// was 91-97% busy and the game missed 60 (telemetry, Galaxy phone, December 2026). KGSL_PROP_PWRCTRL 0 on
// /dev/kgsl-3d0 (the kernel UAPI msm_kgsl.h, also adrenotools_set_turbo) turns its power control off, so
// the GPU runs at its highest clock (thermal limits still apply); 1 gives it back to the governor. No root.
//
// Done as the Mario Wonder port (nx2android perf_android.c turbo_set), which works on the same phone: the
// device is opened, set and closed again for each switch. Keeping the descriptor open while turbo was on
// (the first version here) held the clock at 443 MHz with the GPU reported 0% busy and real 46 fps.
// The property is device-wide and outlives the app, so it goes back to the governor when the game pauses
// (release) and is set off explicitly at start.
//
// Turbo comes on when 4 of the last 64 frames were late and goes off after a hold time with no late frame;
// the hold (20 s) doubles up to 5 min when turbo returns within 30 s of going off, so a scene on the edge
// does not switch it on and off.
#pragma once
#include "host_performance.h"
#include "runtime_log.h"
#include <atomic>
#include <bitset>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <fcntl.h>
#include <mutex>
#include <sys/ioctl.h>
#include <unistd.h>

class GpuTurbo {
    struct Property { unsigned int type; void* value; size_t sizebytes; };   // struct kgsl_device_getproperty
    static constexpr unsigned kPropPwrctrl = 0xE;                             // KGSL_PROP_PWRCTRL
    static constexpr unsigned long kSetProperty = _IOW(0x09, 0x32, Property); // IOCTL_KGSL_SETPROPERTY
    using Clock = std::chrono::steady_clock;

    std::mutex mutex_;
    bool on_ = false, started_ = false, unavailable_ = false;
    std::bitset<64> late_;
    unsigned slot_ = 0, frames_ = 0;
    Clock::time_point since_{}, offAt_{};
    Clock::duration hold_ = std::chrono::seconds(20);

    bool set(bool turbo) {   // called with mutex_ held
        if (unavailable_) return false;
        int fd = open("/dev/kgsl-3d0", O_RDWR | O_CLOEXEC);
        if (fd < 0) { unavailable_ = true; NFS_RUNTIME_LOG(ANDROID_LOG_INFO, "NFSMW", "GPU turbo: no /dev/kgsl-3d0 (not Adreno?)"); return false; }
        unsigned int powerControl = turbo ? 0u : 1u;
        Property property{kPropPwrctrl, &powerControl, sizeof powerControl};
        int result = ioctl(fd, kSetProperty, &property);
        int error = errno;
        close(fd);
        if (result != 0) {
            unavailable_ = true;
            NFS_RUNTIME_LOG(ANDROID_LOG_INFO, "NFSMW", "GPU turbo: the kernel refused KGSL_PROP_PWRCTRL (errno %d)", error);
            return false;
        }
        return true;
    }
    // The GPU's load over the governor's last window, %; -1 when the kernel does not say.
    static long busyPercent() {
        int fd = open("/sys/class/kgsl/kgsl-3d0/gpu_busy_percentage", O_RDONLY | O_CLOEXEC);
        if (fd < 0) return -1;
        char text[16] = {};
        ssize_t n = read(fd, text, sizeof text - 1);
        close(fd);
        long busy = n > 0 ? std::strtol(text, nullptr, 10) : -1;
        // The kernel sometimes reports nonsense (2054% on a Galaxy Z Fold7, December 2026), which
        // switched turbo on: such a reading counts as unknown.
        return busy <= 100 ? busy : -1;
    }
    unsigned idleChecks_ = 0;
public:
    std::atomic<bool> enabled{true};   // the overlay's setting: automatic, or never

    /** Once per presented game frame: its interval and the target frame rate. */
    void frame(int64_t intervalMicroseconds, unsigned targetFps) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!started_) { started_ = true; set(false); }
        if (unavailable_) return;
        auto now = Clock::now();
        if (!enabled.load(std::memory_order_relaxed)) {
            if (on_ && set(false)) { on_ = false; NFS_RUNTIME_LOG(ANDROID_LOG_INFO, "NFSMW", "GPU turbo off (switched off in the overlay)"); }
            return;
        }
        int64_t period = 1000000 / (targetFps ? targetFps : 60);
        late_[slot_++ % 64] = intervalMicroseconds > period + period / 4;   // more than 25% over its slot
        if (++frames_ % 60) return;
        size_t lateFrames = late_.count();
        // Late frames with a lightly loaded GPU come from the CPU: the top GPU clock does not help them and
        // its heat lowers the CPU's ceiling. On a Galaxy Z Fold7 turbo held 1200 MHz with the GPU 18-27%
        // busy while the render core's ceiling fell to 1689-3283 MHz (thermal status 2) and frames came
        // 30-50 ms late (NFSMW game.log, December 2026). So turbo needs the GPU busy, and goes off after
        // three checks (~3 s) with the GPU below 30% busy at the top clock.
        long busy = busyPercent();
        int thermal = androidThermalStatus();
        if (on_ && busy >= 0 && busy < 30) ++idleChecks_; else idleChecks_ = 0;
        if (on_ && idleChecks_ >= 3) {
            if (set(false)) {
                on_ = false; offAt_ = now; idleChecks_ = 0;
                NFS_RUNTIME_LOG(ANDROID_LOG_INFO, "NFSMW", "GPU turbo off: the GPU %ld%% busy at its top clock, %zu of 64 frames late (the CPU limits)",
                    busy, lateFrames);
            }
        } else if (on_ && thermal >= 2) {
            // Moderate thermal status caps the CPU cores, and the render thread is then the limit:
            // in pl.16 the core fell to 1401 MHz while turbo was on and the race dropped to 33-45 FPS.
            // The GPU's heat goes to the CPU's budget, so turbo gives it back.
            if (set(false)) {
                on_ = false; offAt_ = now;
                NFS_RUNTIME_LOG(ANDROID_LOG_INFO, "NFSMW", "GPU turbo off: thermal status %d caps the CPU", thermal);
            }
        } else if (!on_ && lateFrames >= 4 && (busy < 85 || thermal >= 2)) {
            // Late, but the GPU has headroom (at 70-74% busy at 443 MHz the frames were the CPU's,
            // pl.16 game.log), or the phone is already hot: stay with the governor.
        } else if (!on_ && lateFrames >= 4) {
            bool quickReturn = offAt_.time_since_epoch().count() && now - offAt_ < std::chrono::seconds(30);
            hold_ = quickReturn ? std::min<Clock::duration>(hold_ * 2, std::chrono::minutes(5)) : std::chrono::seconds(20);
            if (set(true)) {
                on_ = true; since_ = now;
                NFS_RUNTIME_LOG(ANDROID_LOG_INFO, "NFSMW", "GPU turbo on: %zu of 64 frames late, GPU %ld%% busy, hold %lld s",
                    lateFrames, busy, (long long)std::chrono::duration_cast<std::chrono::seconds>(hold_).count());
            }
        } else if (on_ && lateFrames == 0 && now - since_ >= hold_) {
            if (set(false)) {
                on_ = false; offAt_ = now;
                NFS_RUNTIME_LOG(ANDROID_LOG_INFO, "NFSMW", "GPU turbo off: no late frame for 64 frames after %lld s",
                    (long long)std::chrono::duration_cast<std::chrono::seconds>(now - since_).count());
            }
        }
    }
    /** The game paused or ended: the clock goes back to the governor (the next frames set turbo again). */
    void release() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (on_ && set(false)) {
            on_ = false; late_.reset();
            NFS_RUNTIME_LOG(ANDROID_LOG_INFO, "NFSMW", "GPU turbo off (the game paused)");
        }
    }
    bool on() const { return on_; }
};
