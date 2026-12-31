#!/usr/bin/env python3
"""Apply Babylon's display color-matrix additions to the pinned GopFramebuffer tree.

The pinned UniXNU companion carries GopFramebuffer at 9c23b50, whose public
NativeDpuBackend.h predates the DPU 9.0 DSPP PCC hook used by
package/ShengDpu9Backend.cpp.  Add the ABI extension and the CoreBrightness
matrix vtable forwarding in place, mirroring the upstream feat/display-color-matrix
branch, without requiring a fork of the companion repository.
"""
from pathlib import Path
import sys


def require_replace(text, old, new, marker, label):
    if marker in text:
        return text
    if old not in text:
        raise SystemExit(f"{label}: expected source anchor not found")
    return text.replace(old, new, 1)


def main():
    if len(sys.argv) != 2:
        raise SystemExit(f"usage: {sys.argv[0]} <GopFramebuffer>")
    root = Path(sys.argv[1])
    header = root / "NativeDpuBackend.h"
    display = root / "NativeLegacyDisplay.cpp"
    if not header.is_file() or not display.is_file():
        raise SystemExit(f"{root}: GopFramebuffer sources not found")

    text = header.read_text()
    text = require_replace(
        text,
        "    kCapDefaultMultiLayer = 1ULL << 12, // verified multi-layer backend: default dpu-layers to 4 (dpu-layers=1 opts out)\n};",
        "    kCapDefaultMultiLayer = 1ULL << 12, // verified multi-layer backend: default dpu-layers to 4 (dpu-layers=1 opts out)\n"
        "    kCapDsppPcc           = 1ULL << 13, // SM8550 DPU 9.0 DSPP PCC v4.0 color matrix\n"
        "};\n\n"
        "static constexpr uint32_t kColorMatrixFlagLoc9 = 1U << 0;",
        "kCapDsppPcc",
        "NativeDpuBackend.h CapBits",
    )
    text = require_replace(
        text,
        "    uint32_t defaultMaxLayers = 0U; // optional cap when kCapDefaultMultiLayer is set (0 -> kMaxLayers)\n};",
        "    uint32_t defaultMaxLayers = 0U; // optional cap when kCapDefaultMultiLayer is set (0 -> kMaxLayers)\n"
        "    bool (*setColorMatrix)(void *ctx, const uint64_t rawS3132[9], uint32_t function, uint32_t flags) = nullptr;\n};",
        "setColorMatrix",
        "NativeDpuBackend.h NativeDpuBackendOps",
    )
    header.write_text(text)

    text = display.read_text()
    text = require_replace(
        text,
        'extern "C" IOReturn qcom_dsi_backlight_set_nits(int32_t nits_q16) __attribute__((weak_import));\n',
        'extern "C" IOReturn qcom_dsi_backlight_set_nits(int32_t nits_q16) __attribute__((weak_import));\n'
        'extern "C" int sheng_dpu9_set_matrix(uint32_t loc,const void *mat) __attribute__((weak_import));\n'
        'extern "C" int sheng_dpu9_get_matrix(uint32_t loc,void *mat) __attribute__((weak_import));\n'
        'extern "C" int sheng_dpu9_set_swap_matrix(const void *mat,uint32_t func,uint32_t flags) __attribute__((weak_import));\n',
        "sheng_dpu9_set_matrix(uint32_t loc",
        "NativeLegacyDisplay.cpp color hooks",
    )
    text = require_replace(
        text,
        "    IOReturn swapSetColorMatrix(void *,uint32_t,uint32_t) override {return legacyHwColorEnabled()?kIOReturnSuccess:kIOReturnUnsupported;}\n",
        "    IOReturn getMatrix(uint32_t loc,void *mat) override {\n"
        "        if(!legacyHwColorEnabled())return kIOReturnUnsupported;\n"
        "        if(&sheng_dpu9_get_matrix)return sheng_dpu9_get_matrix(loc,mat)==0?kIOReturnSuccess:kIOReturnBadArgument;\n"
        "        return kIOReturnSuccess;\n"
        "    }\n"
        "    IOReturn setMatrix(uint32_t loc,const void *mat) override {\n"
        "        if(!legacyHwColorEnabled())return kIOReturnUnsupported;\n"
        "        if(&sheng_dpu9_set_matrix)sheng_dpu9_set_matrix(loc,mat);\n"
        "        return kIOReturnSuccess;\n"
        "    }\n"
        "    IOReturn swapSetColorMatrix(void *mat,uint32_t func,uint32_t flags) override {\n"
        "        if(!legacyHwColorEnabled())return kIOReturnUnsupported;\n"
        "        if(&sheng_dpu9_set_swap_matrix)sheng_dpu9_set_swap_matrix(mat,func,flags);\n"
        "        return kIOReturnSuccess;\n"
        "    }\n",
        "sheng_dpu9_get_matrix(loc",
        "NativeLegacyDisplay.cpp matrix overrides",
    )
    display.write_text(text)
    print(f"GopFramebuffer color-matrix hooks ready: {root}")


if __name__ == "__main__":
    main()
