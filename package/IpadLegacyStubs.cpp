// SPDX-License-Identifier: BSD-2-Clause-Patent
// iPadOS-only defaults for symbols provided by macOS-only board sources
// (ShengExternalDisplay.cpp, ShengEthernet.cpp, BabylonVirtualUvc.cpp).
#include <stddef.h>
#include <stdint.h>

extern "C" bool babylon_cellular_nic_create(void *output) {
    (void)output;
    return false;
}

extern "C" void babylon_cellular_nic_link(bool up) {
    (void)up;
}

extern "C" bool babylon_cellular_nic_rx_frame(const uint8_t *frame, size_t len) {
    (void)frame;
    (void)len;
    return false;
}

extern "C" size_t babylon_uvc_diag(char *dst, size_t cap) {
    if (dst && cap) dst[0] = '\0';
    return 0;
}

extern "C" void *sheng_external_display_allocate(void) {
    return nullptr;
}

extern "C" void sheng_ext_display_stats(uint32_t out[12]) {
    if (!out) return;
    for (unsigned i = 0; i < 12u; ++i) out[i] = 0;
}

extern "C" void sheng_external_display_static_init(void) __asm__("__GLOBAL__sub_I_ShengExternalDisplay.cpp");
extern "C" void sheng_external_display_static_init(void) {}
