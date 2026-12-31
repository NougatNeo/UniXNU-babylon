// SPDX-License-Identifier: BSD-2-Clause-Patent
// SM8550 DPU 9.0 (SM8550) DSPP PCC v4.0 support for Babylon (Xiaomi MIX Fold 3).
//
// The upstream GopFramebuffer tree carries NativeDpuBackend.h but the board
// local NativeDpuPcc.h needed by ShengDpu9Backend.cpp was never published.
// Keep the complete implementation in the device package so it is linked into
// the resolved kits/sheng tree and independently host-testable.
#pragma once

#include <stdint.h>
#include <stddef.h>

namespace native_dpu_pcc {

// Register map constants, verified against Linux mainline dpu_9_0_sm8550.h.
constexpr uint32_t kDsppBase         = 0x54000u;
constexpr uint32_t kDsppStride       = 0x02000u;
constexpr uint32_t kDsppPccOff       = 0x1700u;
constexpr uint32_t kPccOpModeOff     = 0x0000u;
constexpr uint32_t kCtl0Base         = 0x15000u;
constexpr uint32_t kCtl1Base         = 0x16000u;
constexpr uint32_t kCtlFlushOff      = 0x0018u;
constexpr uint32_t kCtlDsppFlushBase = 0x013cu;
constexpr uint32_t kCtlDsppPccFlushBit = 0x10u;
constexpr uint32_t kCtlFlushDsppBit     = 0x20000000u;
constexpr uint32_t kInnerDsppMask      = 0x3u;
constexpr uint32_t kOuterDsppMask      = 0x4u;

// PCC v4.0 coefficients are laid out per input channel:
//   R-input: R<-R, G<-R, B<-R; G-input: R<-G, G<-G, B<-G; B-input: R<-B, G<-B, B<-B.
constexpr uint32_t kPccCoeffOff[3][3] = {
    {0x10u, 0x1cu, 0x28u},
    {0x14u, 0x20u, 0x2cu},
    {0x18u, 0x24u, 0x30u},
};

constexpr uint32_t dsppBase(unsigned n) {
    return kDsppBase + n * kDsppStride;
}

constexpr uint32_t dsppPccBase(unsigned n) {
    return dsppBase(n) + kDsppPccOff;
}

constexpr uint32_t ctlDsppFlushOff(uint32_t ctlBase, unsigned dspp) {
    return ctlBase + kCtlDsppFlushBase + dspp * 4u;
}

constexpr int32_t kOne = 1 << 16;

struct Matrix {
    // m[output][input], Q16.16
    int32_t m[3][3];
};

inline Matrix identity() {
    Matrix out{};
    out.m[0][0] = kOne;
    out.m[1][1] = kOne;
    out.m[2][2] = kOne;
    return out;
}

inline Matrix diagonal(int32_t r, int32_t g, int32_t b) {
    Matrix out{};
    out.m[0][0] = r;
    out.m[1][1] = g;
    out.m[2][2] = b;
    return out;
}

inline bool sameMatrix(const Matrix &a, const Matrix &b) {
    for (unsigned o = 0; o < 3u; ++o)
        for (unsigned i = 0; i < 3u; ++i)
            if (a.m[o][i] != b.m[o][i]) return false;
    return true;
}

inline bool isIdentity(const Matrix &m) {
    return sameMatrix(m, identity());
}

inline int32_t fromMilli(int32_t milli) {
    int64_t v = int64_t(milli) * int64_t(kOne);
    if (v >= 0) v = (v + 500) / 1000;
    else v = (v - 500) / 1000;
    return int32_t(v);
}

inline int32_t toMilli64(int64_t q) {
    if (q >= 0) return int32_t((q * 1000 + (kOne / 2)) / kOne);
    return int32_t(-(((-q) * 1000 + (kOne / 2)) / kOne));
}

inline int32_t toMilli(int32_t q) {
    return toMilli64(int64_t(q));
}

inline int32_t s315ToQ16(uint32_t raw) {
    raw &= 0x3ffffu;
    int32_t signedRaw = (raw & 0x20000u) ? int32_t(raw) - 0x40000 : int32_t(raw);
    return signedRaw * 2;
}

inline uint32_t q16ToS315(int32_t q) {
    int64_t v = q;
    int64_t s = (v >= 0) ? (v + 1) / 2 : (v - 1) / 2;
    return uint32_t(s) & 0x3ffffu;
}

inline bool decodeS3132(const uint64_t raw[9], Matrix &out) {
    if (!raw) return false;
    Matrix tmp{};
    for (unsigned idx = 0; idx < 9u; ++idx) {
        int64_t s = static_cast<int64_t>(raw[idx]);
        int64_t q = (s + (int64_t(1) << 15)) >> 16;
        if (q > 2147483647LL || q < -2147483648LL) return false;
        tmp.m[idx / 3u][idx % 3u] = int32_t(q);
    }
    out = tmp;
    return true;
}

inline bool isValidMatrix(const Matrix &m) {
    for (unsigned o = 0; o < 3u; ++o) {
        for (unsigned i = 0; i < 3u; ++i) {
            int64_t v = m.m[o][i];
            if (v < -4LL * kOne || v >= 4LL * kOne) return false;
        }
    }
    int64_t a = m.m[0][0], b = m.m[0][1], c = m.m[0][2];
    int64_t d = m.m[1][0], e = m.m[1][1], f = m.m[1][2];
    int64_t g = m.m[2][0], h = m.m[2][1], i = m.m[2][2];
    int64_t det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    const int64_t minDet = (int64_t(kOne) * kOne * kOne) / 64;
    if (det > -minDet && det < minDet) return false;
    return true;
}

inline bool isNearNeutralDiagonal(const Matrix &m) {
    for (unsigned o = 0; o < 3u; ++o) {
        for (unsigned i = 0; i < 3u; ++i) {
            if (o != i && m.m[o][i] != 0) return false;
        }
        int64_t diff = int64_t(m.m[o][o]) - kOne;
        if (diff < 0) diff = -diff;
        if (diff > 983) return false;
    }
    return true;
}

struct HwWords {
    uint32_t opMode;
    uint32_t coeff[3][3];
};

inline HwWords encodeHwWords(const Matrix &m) {
    HwWords out{};
    out.opMode = (isIdentity(m) || isNearNeutralDiagonal(m)) ? 0u : 1u;
    for (unsigned o = 0; o < 3u; ++o)
        for (unsigned i = 0; i < 3u; ++i)
            out.coeff[o][i] = q16ToS315(m.m[o][i]);
    return out;
}

inline void grayResponseMilli(const Matrix &m, int32_t out[3]) {
    if (!out) return;
    for (unsigned o = 0; o < 3u; ++o) {
        int64_t sum = int64_t(m.m[o][0]) + int64_t(m.m[o][1]) + int64_t(m.m[o][2]);
        out[o] = toMilli64(sum);
    }
}

inline Matrix multiply(const Matrix &a, const Matrix &b) {
    Matrix out{};
    for (unsigned o = 0; o < 3u; ++o) {
        for (unsigned j = 0; j < 3u; ++j) {
            int64_t acc = 0;
            for (unsigned k = 0; k < 3u; ++k)
                acc += int64_t(a.m[o][k]) * int64_t(b.m[k][j]);
            if (acc >= 0) acc = (acc + kOne / 2) / kOne;
            else acc = (acc - kOne / 2) / kOne;
            if (acc > 2147483647LL) acc = 2147483647LL;
            if (acc < -2147483648LL) acc = -2147483648LL;
            out.m[o][j] = int32_t(acc);
        }
    }
    return out;
}

// 65-point Q16.16 table of x^(1/2.2) over [0, 1.25].
inline constexpr int32_t kGamma22Q16[65] = {
    0, 10953, 15010, 18047, 20569, 22764, 24731, 26526,
    28186, 29736, 31195, 32576, 33890, 35146, 36350, 37508,
    38625, 39704, 40749, 41763, 42748, 43707, 44641, 45552,
    46442, 47311, 48162, 48996, 49812, 50613, 51399, 52171,
    52930, 53675, 54408, 55130, 55840, 56540, 57230, 57910,
    58580, 59241, 59893, 60538, 61173, 61802, 62422, 63035,
    63641, 64241, 64833, 65420, 65999, 66573, 67141, 67704,
    68261, 68812, 69358, 69899, 70435, 70966, 71493, 72015,
    72532,
};

inline int32_t linearToGamma22Q16(int32_t linearQ16) {
    if (linearQ16 <= 0) return 0;
    constexpr int32_t kMaxLinear = kOne + kOne / 4;
    if (linearQ16 >= kMaxLinear) {
        int64_t slope = int64_t(kGamma22Q16[64]) - kGamma22Q16[63];
        int64_t extra = (int64_t(linearQ16 - kMaxLinear) * slope + kMaxLinear / 2) / kMaxLinear;
        int64_t y = int64_t(kGamma22Q16[64]) + extra;
        if (y > 2147483647LL) y = 2147483647LL;
        return int32_t(y);
    }
    int64_t pos = int64_t(linearQ16) * 64;
    int idx = int(pos / kMaxLinear);
    int64_t rem = pos % kMaxLinear;
    if (idx >= 64) return kGamma22Q16[64];
    int64_t delta = int64_t(kGamma22Q16[idx + 1]) - kGamma22Q16[idx];
    int64_t y = int64_t(kGamma22Q16[idx]) + (delta * rem + kMaxLinear / 2) / kMaxLinear;
    return int32_t(y);
}

inline Matrix applyGamma22Compensation(const Matrix &m) {
    Matrix out = m;
    for (unsigned o = 0; o < 3u; ++o) {
        int64_t rowSum = int64_t(m.m[o][0]) + int64_t(m.m[o][1]) + int64_t(m.m[o][2]);
        if (rowSum == 0) continue;
        int64_t target = linearToGamma22Q16(
            rowSum > 2147483647LL ? 2147483647 : (rowSum < -2147483648LL ? -2147483648LL : int32_t(rowSum)));
        if (target <= 0) {
            out.m[o][0] = out.m[o][1] = out.m[o][2] = 0;
            continue;
        }
        // Row gray scaling keeps the row colour ratios while moving the row
        // response from linear light into the panel's Gamma-2.2 domain.
        int64_t scaleQ = (target * kOne) / rowSum;
        for (unsigned i = 0; i < 3u; ++i) {
            int64_t prod = int64_t(m.m[o][i]) * scaleQ;
            int64_t v;
            if (prod >= 0) v = (prod + kOne / 2) / kOne;
            else v = (prod - kOne / 2) / kOne;
            if (v > 2147483647LL) v = 2147483647LL;
            if (v < -2147483648LL) v = -2147483648LL;
            out.m[o][i] = int32_t(v);
        }
    }
    return out;
}

inline bool decodeGammaTable(const uint32_t *table, size_t count, Matrix &out) {
    if (!table || count != 3u * 257u) return false;
    int32_t gain[3]{};
    for (unsigned c = 0; c < 3u; ++c) {
        uint32_t last = table[c * 257u + 256u];
        if (last == 0u || last > uint32_t(4) * uint32_t(kOne)) return false;
        gain[c] = int32_t(last);
    }
    out = diagonal(gain[0], gain[1], gain[2]);
    return true;
}

enum class CmdKind {
    Invalid,
    Disable,
    Enable,
    SetTestDiag,
    ClearTest,
};

struct ControlCmd {
    CmdKind kind = CmdKind::Invalid;
    int32_t r = 0;
    int32_t g = 0;
    int32_t b = 0;
};

inline bool pccIsSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

inline bool pccEqualNoCase(const char *b, const char *e, const char *lit) {
    const char *p = b;
    while (*lit) {
        if (p >= e) return false;
        char c = *p++;
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
        if (c != *lit++) return false;
    }
    return p == e;
}

inline const char *pccSkipSpace(const char *p, const char *e) {
    while (p < e && pccIsSpace(*p)) ++p;
    return p;
}

inline bool pccParseNumber(const char *&p, const char *e, int32_t &val) {
    p = pccSkipSpace(p, e);
    if (p >= e || *p < '0' || *p > '9') return false;
    int32_t v = 0;
    unsigned digits = 0;
    while (p < e && *p >= '0' && *p <= '9') {
        if (++digits > 6) return false;
        v = v * 10 + (*p - '0');
        ++p;
    }
    val = v;
    return true;
}

inline ControlCmd parseControlCmd(const char *cmd) {
    ControlCmd out;
    if (!cmd) return out;
    const char *b = cmd;
    while (*b && pccIsSpace(*b)) ++b;
    if (!*b) return out;
    const char *e = b;
    while (*e) ++e;
    while (e > b && pccIsSpace(e[-1])) --e;
    if (pccEqualNoCase(b, e, "off") || pccEqualNoCase(b, e, "0")) {
        out.kind = CmdKind::Disable;
        return out;
    }
    if (pccEqualNoCase(b, e, "on") || pccEqualNoCase(b, e, "1")) {
        out.kind = CmdKind::Enable;
        return out;
    }
    if (pccEqualNoCase(b, e, "clear") || pccEqualNoCase(b, e, "reset")) {
        out.kind = CmdKind::ClearTest;
        return out;
    }
    if (pccEqualNoCase(b, e, "test")) {
        out.kind = CmdKind::SetTestDiag;
        out.r = 1000;
        out.g = 900;
        out.b = 700;
        return out;
    }
    const char *p = b;
    int32_t r = 0, g = 0, bval = 0;
    if (!pccParseNumber(p, e, r)) return out;
    p = pccSkipSpace(p, e);
    if (p >= e || *p != ',') return out;
    ++p;
    if (!pccParseNumber(p, e, g)) return out;
    p = pccSkipSpace(p, e);
    if (p >= e || *p != ',') return out;
    ++p;
    if (!pccParseNumber(p, e, bval)) return out;
    p = pccSkipSpace(p, e);
    if (p != e) return out;
    if (r < 100 || r > 1500 || g < 100 || g > 1500 || bval < 100 || bval > 1500) return out;
    out.kind = CmdKind::SetTestDiag;
    out.r = r;
    out.g = g;
    out.b = bval;
    return out;
}

struct DisplayPccState {
    static constexpr unsigned kSlotCount = 4u;

    bool gamma22Enabled = true;
    bool loc9Active = false;
    uint32_t loc9Calls = 0u;
    uint32_t rejectedCalls = 0u;
    bool gammaActive = false;
    bool slotActive[kSlotCount] = {};
    bool testActive = false;
    Matrix loc9Matrix = {};
    Matrix gammaMatrix = {};
    Matrix slotMatrix[kSlotCount] = {};
    Matrix testMatrix = {};
    bool dirty = false;
    bool tripped = false;
    uint32_t applies = 0u;
    uint32_t consecFailures = 0u;
    uint32_t readbackFails = 0u;
    uint32_t flushTimeouts = 0u;
    uint32_t lastOpMode = 0u;
    int32_t lastGrayMilli[3] = {1000, 1000, 1000};

    void init(bool enableGamma22) {
        gamma22Enabled = enableGamma22;
        loc9Active = false;
        loc9Calls = 0u;
        rejectedCalls = 0u;
        gammaActive = false;
        for (unsigned s = 0; s < kSlotCount; ++s) {
            slotActive[s] = false;
            slotMatrix[s] = identity();
        }
        testActive = false;
        loc9Matrix = identity();
        gammaMatrix = identity();
        testMatrix = identity();
        dirty = false;
        tripped = false;
        applies = 0u;
        consecFailures = 0u;
        readbackFails = 0u;
        flushTimeouts = 0u;
        lastOpMode = 0u;
        lastGrayMilli[0] = lastGrayMilli[1] = lastGrayMilli[2] = 1000;
    }

    bool setSlot(unsigned slot, const uint64_t raw[9]) {
        if (slot >= kSlotCount) {
            ++rejectedCalls;
            return false;
        }
        Matrix decoded{};
        if (!raw || !decodeS3132(raw, decoded) || !isValidMatrix(decoded)) {
            ++rejectedCalls;
            return false;
        }
        slotMatrix[slot] = decoded;
        slotActive[slot] = true;
        loc9Active = false;
        testActive = false;
        dirty = true;
        return true;
    }

    bool setLocation9Matrix(const uint64_t raw[9]) {
        Matrix decoded{};
        if (!raw || !decodeS3132(raw, decoded) || !isValidMatrix(decoded)) {
            ++rejectedCalls;
            return false;
        }
        ++loc9Calls;
        testActive = false;
        if (isNearNeutralDiagonal(decoded)) {
            loc9Active = false;
            loc9Matrix = identity();
            for (unsigned s = 0; s < kSlotCount; ++s) slotActive[s] = false;
            dirty = true;
            return true;
        }
        loc9Matrix = gamma22Enabled ? applyGamma22Compensation(decoded) : decoded;
        loc9Active = true;
        for (unsigned s = 0; s < kSlotCount; ++s) slotActive[s] = false;
        dirty = true;
        return true;
    }

    void setTestDiagonalMilli(int32_t r, int32_t g, int32_t b) {
        testMatrix = diagonal(fromMilli(r), fromMilli(g), fromMilli(b));
        testActive = true;
        loc9Active = false;
        for (unsigned s = 0; s < kSlotCount; ++s) slotActive[s] = false;
        dirty = true;
    }

    bool setGammaFallback(const uint32_t *table, size_t count) {
        Matrix decoded{};
        if (!decodeGammaTable(table, count, decoded)) return false;
        gammaMatrix = decoded;
        gammaActive = true;
        return true;
    }

    Matrix effectiveMatrix() const {
        if (testActive) return testMatrix;
        if (loc9Active) return loc9Matrix;
        bool anySlot = false;
        for (unsigned s = 0; s < kSlotCount; ++s) {
            if (slotActive[s]) {
                anySlot = true;
                break;
            }
        }
        if (anySlot) {
            Matrix product = identity();
            for (unsigned s = 0; s < kSlotCount; ++s) {
                if (slotActive[s]) product = multiply(product, slotMatrix[s]);
            }
            return product;
        }
        if (gammaActive) return gammaMatrix;
        return identity();
    }
};

template <typename Rd, typename Wr, typename Bar, typename WaitUs>
inline bool applyToHardware(DisplayPccState &st, Rd rd, Wr wr, Bar bar, WaitUs waitUs,
                            uint32_t dsppMask, uint32_t ctlBase, bool pollFlush) {
    (void)bar;
    const Matrix m = st.effectiveMatrix();
    const HwWords words = encodeHwWords(m);
    st.lastOpMode = words.opMode;
    grayResponseMilli(m, st.lastGrayMilli);

    auto forceOff = [&]() {
        for (unsigned d = 0; d < 4u; ++d) {
            if ((dsppMask & (1u << d)) == 0u) continue;
            wr(dsppPccBase(d) + kPccOpModeOff, 0u);
        }
    };

    for (unsigned d = 0; d < 4u; ++d) {
        if ((dsppMask & (1u << d)) == 0u) continue;
        const uint32_t base = dsppPccBase(d);
        if (words.opMode != 0u) {
            for (unsigned o = 0; o < 3u; ++o)
                for (unsigned i = 0; i < 3u; ++i)
                    wr(base + kPccCoeffOff[o][i], words.coeff[o][i]);
        }
        wr(base + kPccOpModeOff, words.opMode);
        wr(ctlDsppFlushOff(ctlBase, d), kCtlDsppPccFlushBit);
    }
    wr(ctlBase + kCtlFlushOff, kCtlFlushDsppBit);

    if (pollFlush) {
        bool flushed = false;
        for (unsigned spin = 0; spin < 100u; ++spin) {
            if ((rd(ctlBase + kCtlFlushOff) & kCtlFlushDsppBit) == 0u) {
                flushed = true;
                break;
            }
            waitUs(100u);
        }
        if (!flushed) {
            ++st.flushTimeouts;
            ++st.consecFailures;
            if (st.consecFailures >= 3u) {
                st.tripped = true;
                forceOff();
            }
            return false;
        }
    }

    bool ok = true;
    for (unsigned d = 0; d < 4u; ++d) {
        if ((dsppMask & (1u << d)) == 0u) continue;
        const uint32_t base = dsppPccBase(d);
        if (rd(base + kPccOpModeOff) != words.opMode) ok = false;
        if (words.opMode != 0u) {
            for (unsigned o = 0; o < 3u; ++o)
                for (unsigned i = 0; i < 3u; ++i)
                    if (rd(base + kPccCoeffOff[o][i]) != words.coeff[o][i]) ok = false;
        }
    }
    if (!ok) {
        ++st.readbackFails;
        ++st.consecFailures;
        if (st.consecFailures >= 3u) {
            st.tripped = true;
            forceOff();
        }
        return false;
    }
    ++st.applies;
    st.consecFailures = 0u;
    st.dirty = false;
    return true;
}

} // namespace native_dpu_pcc
