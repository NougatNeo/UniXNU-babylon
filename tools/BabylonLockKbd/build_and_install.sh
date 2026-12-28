#!/bin/bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
OUT_DIR="${SCRIPT_DIR}/build"
BIN="${OUT_DIR}/babylon-lockkbd"
CERT="${SIGN_IDENTITY:-Developer ID Application: zixuan wu (69GW9UBCN2)}"
REMOTE="${REMOTE_HOST:-babylon@192.168.31.45}"

SDK="${SDKROOT:-/Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk}"

mkdir -p "${OUT_DIR}"

xcrun --sdk macosx clang++ -isysroot "${SDK}" -std=c++17 -O2 -Wall -Wextra -Werror -fobjc-arc \
    -arch arm64 -mmacosx-version-min=15.0 \
    -framework Foundation -framework CoreFoundation -framework IOKit -framework SystemConfiguration \
    "${SCRIPT_DIR}/babylon-lockkbd.mm" -o "${BIN}"

codesign --force --sign "${CERT}" --options runtime --timestamp=none \
    --identifier org.unixnu.babylon-lockkbd "${BIN}"
codesign --verify --strict "${BIN}"
echo "Built & signed: ${BIN}"

if [[ "${1:-}" == "--deploy" ]]; then
    scp -q "${BIN}" "${SCRIPT_DIR}/org.unixnu.babylon-lockkbd.plist" "${REMOTE}:/tmp/"
    ssh "${REMOTE}" '
        set -e
        echo 123456 | sudo -S -v 2>/dev/null
        sudo -n mkdir -p "/Library/Application Support/org.unixnu.BabylonLockKbd"
        sudo -n mv /tmp/babylon-lockkbd "/Library/Application Support/org.unixnu.BabylonLockKbd/babylon-lockkbd"
        sudo -n chown root:wheel "/Library/Application Support/org.unixnu.BabylonLockKbd/babylon-lockkbd"
        sudo -n chmod 755 "/Library/Application Support/org.unixnu.BabylonLockKbd/babylon-lockkbd"
        sudo -n mv /tmp/org.unixnu.babylon-lockkbd.plist /Library/LaunchDaemons/org.unixnu.babylon-lockkbd.plist
        sudo -n chown root:wheel /Library/LaunchDaemons/org.unixnu.babylon-lockkbd.plist
        sudo -n chmod 644 /Library/LaunchDaemons/org.unixnu.babylon-lockkbd.plist
        sudo -n launchctl bootout system/org.unixnu.babylon-lockkbd 2>/dev/null || true
        sudo -n launchctl bootstrap system /Library/LaunchDaemons/org.unixnu.babylon-lockkbd.plist
        sync
        sleep 1
        sudo -n "/Library/Application Support/org.unixnu.BabylonLockKbd/babylon-lockkbd" --status
        tail -n 5 /var/log/babylon-lockkbd.err 2>/dev/null || true
    '
fi
