// SPDX-License-Identifier: BSD-2-Clause-Patent
// Compatibility defaults for display/diagnostic hooks referenced by the babylon package
// but not yet exported by the pinned GopFramebuffer or iPadOS board sources.
#include <stddef.h>
#include <stdint.h>
#include <pexpert/pexpert.h>

extern "C" volatile uint32_t native_legacy_panel_off;

static volatile unsigned gVsyncHz;
static volatile int gVsyncInit;
static volatile int gDpuDirectMode;
static volatile uint32_t gMainPlugged = 1u;
static volatile uint32_t gOuterPlugged;
static volatile uint32_t gFoldBypass;
static volatile uint32_t gOuterFoldBypass;
static volatile uint32_t gMirrorBypass;

extern "C" volatile uint32_t native_legacy_dpu_direct_tripped = 0;
extern "C" volatile uint32_t native_legacy_outer_dpu_direct_enabled = 0;
extern "C" volatile uint32_t native_legacy_outer_dpu_direct_tripped = 0;
extern "C" volatile uint32_t native_legacy_outer_direct[14] = {};

// Strongly override GopFramebuffer's weak boot-arg-only refresh helper so
// kern.unixnu_vsync_hz can change the rate at runtime.
extern "C" unsigned native_legacy_refresh_hz(void) {
    if (!__atomic_load_n(&gVsyncInit, __ATOMIC_ACQUIRE)) {
        unsigned hz = 120u;
        (void)PE_parse_boot_argn("vsync", &hz, sizeof(hz));
        __atomic_store_n(&gVsyncHz, hz, __ATOMIC_RELEASE);
        __atomic_store_n(&gVsyncInit, 1, __ATOMIC_RELEASE);
    }
    return __atomic_load_n(&gVsyncHz, __ATOMIC_ACQUIRE);
}

extern "C" unsigned native_legacy_get_vsync_hz(void) {
    return native_legacy_refresh_hz();
}

extern "C" int native_legacy_set_vsync_hz(unsigned hz) {
    if (hz != 60u && hz != 120u) return -1;
    __atomic_store_n(&gVsyncHz, hz, __ATOMIC_RELEASE);
    return 0;
}

extern "C" int native_legacy_set_main_plugged(uint32_t plugged) {
    __atomic_store_n(&gMainPlugged, plugged ? 1u : 0u, __ATOMIC_RELEASE);
    return 0;
}

extern "C" int native_legacy_set_outer_plugged(uint32_t plugged) {
    __atomic_store_n(&gOuterPlugged, plugged ? 1u : 0u, __ATOMIC_RELEASE);
    return 0;
}

extern "C" uint32_t native_legacy_main_lit(void) {
    return __atomic_load_n(&native_legacy_panel_off, __ATOMIC_ACQUIRE) == 0u ? 1u : 0u;
}

extern "C" void native_legacy_direct_set_fold_bypass(uint32_t bypass) {
    __atomic_store_n(&gFoldBypass, bypass, __ATOMIC_RELEASE);
}

extern "C" void native_legacy_outer_direct_set_fold_bypass(uint32_t bypass) {
    __atomic_store_n(&gOuterFoldBypass, bypass, __ATOMIC_RELEASE);
}

extern "C" void native_legacy_direct_set_mirror_bypass(uint32_t bypass) {
    __atomic_store_n(&gMirrorBypass, bypass, __ATOMIC_RELEASE);
}

extern "C" int native_legacy_dpu_direct_control(int set, int value) {
    if (set) {
        __atomic_store_n(&gDpuDirectMode, value ? 1 : 0, __ATOMIC_RELEASE);
        return 0;
    }
    return __atomic_load_n(&gDpuDirectMode, __ATOMIC_ACQUIRE);
}

extern "C" __attribute__((weak, visibility("hidden"))) int native_legacy_dpu_pcc_diag(char *buf, size_t cap) {
    if (!buf || cap == 0u) return -1;
    static const char kUnavailable[] = "unavailable\n";
    size_t i = 0;
    while (i + 1u < cap && kUnavailable[i]) { buf[i] = kUnavailable[i]; ++i; }
    buf[i] = '\0';
    return 0;
}

extern "C" __attribute__((weak, visibility("hidden"))) int native_legacy_dpu_pcc_control(const char *cmd) {
    (void)cmd;
    return -19; // ENODEV: no PCC test control in this build
}

extern "C" __attribute__((weak, visibility("hidden"))) size_t native_ufs_hw_diag_text(char *buf, size_t cap) {
    if (buf && cap) buf[0] = '\0';
    return 0;
}

extern "C" __attribute__((weak, visibility("hidden"))) int babylon_usb_otg_control(const char *cmd) {
    (void)cmd;
    return -1;
}

extern "C" __attribute__((weak, visibility("hidden"))) size_t babylon_usb_otg_format_status(char *out, size_t cap) {
    if (out && cap) out[0] = '\0';
    return 0;
}

extern "C" __attribute__((weak, visibility("hidden"))) int babylon_usb_otg_is_active(void) {
    return 0;
}
