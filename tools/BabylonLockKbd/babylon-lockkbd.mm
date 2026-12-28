// SPDX-License-Identifier: BSD-2-Clause-Patent
// babylon-lockkbd: Trigger macOS native Accessibility Keyboard (Assistive Control)
// on the Lock Screen / LoginWindow via double-pressing a volume button, and
// auto-dismiss it immediately upon unlock.

#import <CoreFoundation/CoreFoundation.h>
#import <Foundation/Foundation.h>
#import <IOKit/IOKitLib.h>
#import <SystemConfiguration/SystemConfiguration.h>

#include <dlfcn.h>
#include <libproc.h>
#include <pwd.h>
#include <signal.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysctl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

static constexpr uint64_t kDoublePressWindowMs = 900;
static constexpr uint64_t kToggleCooldownMs = 1200;
static constexpr useconds_t kLockedPollUs = 100 * 1000;   // 100 ms while locked & awake
static constexpr useconds_t kIdlePollUs = 1000 * 1000;    // 1 s while unlocked or asleep
static constexpr int kMinDoublePressReports = 3;          // press1 + rel1 + press2

static volatile sig_atomic_t gRunning = 1;

static void handleSignal(int) {
    gRunning = 0;
}

static uint64_t nowMs() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
}

struct ConsoleState {
    bool isLoginWindow = false;
    bool isLocked = false;
    uid_t uid = 0;
    char user[64] = {0};
};

static ConsoleState readConsoleState() {
    ConsoleState st;
    uid_t uid = 0;
    CFStringRef userRef = SCDynamicStoreCopyConsoleUser(NULL, &uid, NULL);
    if (!userRef) {
        st.isLoginWindow = true;
        st.isLocked = true;
        return st;
    }
    CFStringGetCString(userRef, st.user, sizeof(st.user), kCFStringEncodingUTF8);
    CFRelease(userRef);

    if (st.user[0] == '\0' || strcmp(st.user, "loginwindow") == 0) {
        st.isLoginWindow = true;
        st.isLocked = true;
        return st;
    }
    st.uid = uid;

    io_registry_entry_t root = IORegistryGetRootEntry(kIOMainPortDefault);
    if (root != IO_OBJECT_NULL) {
        CFTypeRef val = IORegistryEntryCreateCFProperty(root, CFSTR("IOConsoleLocked"), kCFAllocatorDefault, 0);
        if (val) {
            if (CFGetTypeID(val) == CFBooleanGetTypeID()) {
                st.isLocked = CFBooleanGetValue((CFBooleanRef)val);
            }
            CFRelease(val);
        }
        IOObjectRelease(root);
    }
    return st;
}

struct SleepButtonStats {
    bool valid = false;
    bool sleeping = false;
    int32_t btnRpts = 0;
};

static SleepButtonStats readSleepButtonStats() {
    SleepButtonStats out;
    size_t len = 0;
    if (sysctlbyname("kern.unixnu_disp_diag", NULL, &len, NULL, 0) != 0 || len == 0 || len > 131072) {
        return out;
    }
    char *buf = (char *)malloc(len + 1);
    if (!buf) return out;
    if (sysctlbyname("kern.unixnu_disp_diag", buf, &len, NULL, 0) != 0) {
        free(buf);
        return out;
    }
    buf[len] = '\0';
    const char *p = strstr(buf, "[sleep]");
    if (p) {
        int will = 0, woke = 0, rpts = 0;
        const char *pw = strstr(p, "will=");
        const char *pk = strstr(p, "woke=");
        const char *pr = strstr(p, "btn_rpts=");
        if (pw && pk && pr) {
            will = atoi(pw + 5);
            woke = atoi(pk + 5);
            rpts = atoi(pr + 9);
            out.valid = true;
            out.sleeping = (will != woke);
            out.btnRpts = rpts;
        }
    }
    free(buf);
    return out;
}

static int runCmd(const char *path, char *const argv[]) {
    pid_t pid = 0;
    int rc = posix_spawn(&pid, path, NULL, NULL, argv, environ);
    if (rc != 0) return -1;
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) return -1;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static bool setVirtualKeyboardPrefInProcess(bool enable) {
    CFBooleanRef val = enable ? kCFBooleanTrue : kCFBooleanFalse;
    CFPreferencesSetAppValue(CFSTR("virtualKeyboardEnabled"), val, CFSTR("com.apple.universalaccess"));
    CFPreferencesSetAppValue(CFSTR("virtualKeyboardOnOff"), val, CFSTR("com.apple.universalaccess"));
    if (enable) {
        CFPreferencesSetAppValue(CFSTR("virtualKeyboardOnScreen"), kCFBooleanTrue, CFSTR("com.apple.universalaccess"));
    }
    CFPreferencesAppSynchronize(CFSTR("com.apple.universalaccess"));
    return true;
}

static pid_t findAssistiveControlPid(uid_t targetUid, bool matchAnyUid) {
    int count = proc_listpids(PROC_ALL_PIDS, 0, NULL, 0);
    if (count <= 0) return -1;
    size_t cap = (size_t)count + 32;
    pid_t *pids = (pid_t *)calloc(cap, sizeof(pid_t));
    if (!pids) return -1;
    int bytes = proc_listpids(PROC_ALL_PIDS, 0, pids, (int)(cap * sizeof(pid_t)));
    int n = bytes / (int)sizeof(pid_t);
    pid_t found = -1;
    for (int i = 0; i < n; ++i) {
        pid_t pid = pids[i];
        if (pid <= 1) continue;
        struct proc_bsdinfo info;
        if (proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &info, sizeof(info)) != (int)sizeof(info)) continue;
        if (!matchAnyUid && info.pbi_uid != targetUid) continue;
        char pathBuf[PROC_PIDPATHINFO_MAXSIZE];
        if (proc_pidpath(pid, pathBuf, sizeof(pathBuf)) > 0) {
            if (strstr(pathBuf, "Assistive Control.app/Contents/MacOS/Assistive Control") != NULL) {
                found = pid;
                break;
            }
        }
    }
    free(pids);
    return found;
}

static void setUserVkPref(const char *selfPath, uid_t uid, bool enable) {
    const char *valStr = enable ? "1" : "0";
    if (uid == 0) {
        setVirtualKeyboardPrefInProcess(enable);
        return;
    }
    char uidStr[32];
    snprintf(uidStr, sizeof(uidStr), "%u", (unsigned)uid);
    // Enter the user's gui/<uid> Mach bootstrap domain via launchctl asuser,
    // then drop privileges to uid inside that domain so UniversalAccessCore
    // notifies the user's universalaccessd and cfprefsd identically to System Settings.
    char *argv[] = {
        (char *)"/bin/launchctl",
        (char *)"asuser",
        uidStr,
        (char *)selfPath,
        (char *)"--set-vk-uid",
        uidStr,
        (char *)valStr,
        NULL,
    };
    runCmd("/bin/launchctl", argv);
}

static bool setLockKeyboardVisible(const char *selfPath, const ConsoleState &st, bool show) {
    const uid_t targetUid = st.isLoginWindow ? 0 : st.uid;
    setUserVkPref(selfPath, targetUid, show);

    if (show) {
        if (st.isLoginWindow) {
            char *argv[] = {(char *)"/bin/launchctl", (char *)"kickstart",
                            (char *)"loginwindow/com.apple.AssistiveControl", NULL};
            if (runCmd("/bin/launchctl", argv) != 0) {
                char *argv2[] = {(char *)"/bin/launchctl", (char *)"kickstart",
                                 (char *)"system/com.apple.AssistiveControl", NULL};
                runCmd("/bin/launchctl", argv2);
            }
        } else {
            // Give universalaccessd a brief moment; kickstart only if not already spawned.
            usleep(150 * 1000);
            if (findAssistiveControlPid(st.uid, false) <= 1) {
                char target[96];
                snprintf(target, sizeof(target), "gui/%u/com.apple.AssistiveControl", (unsigned)st.uid);
                char *argv[] = {(char *)"/bin/launchctl", (char *)"kickstart", target, NULL};
                runCmd("/bin/launchctl", argv);
            }
        }
        fprintf(stderr, "[babylon-lockkbd] show Assistive Control (uid=%u loginwindow=%d)\n",
                (unsigned)targetUid, st.isLoginWindow ? 1 : 0);
        return true;
    } else {
        usleep(250 * 1000);
        pid_t pid = findAssistiveControlPid(targetUid, st.isLoginWindow);
        if (pid > 1) {
            kill(pid, SIGTERM);
            fprintf(stderr, "[babylon-lockkbd] hide Assistive Control pid=%d (uid=%u)\n",
                    (int)pid, (unsigned)targetUid);
        } else {
            fprintf(stderr, "[babylon-lockkbd] hide Assistive Control clean (uid=%u)\n",
                    (unsigned)targetUid);
        }
        return true;
    }
}

int main(int argc, char **argv) {
    const char *selfPath = (argc > 0 && argv[0]) ? argv[0]
                                                 : "/Library/Application Support/org.unixnu.BabylonLockKbd/babylon-lockkbd";

    if (argc >= 4 && strcmp(argv[1], "--set-vk-uid") == 0) {
        uid_t uid = (uid_t)strtoul(argv[2], NULL, 10);
        bool enable = (atoi(argv[3]) != 0);
        struct passwd *pw = getpwuid(uid);
        if (pw) {
            if (initgroups(pw->pw_name, pw->pw_gid) != 0) return 1;
            if (setgid(pw->pw_gid) != 0) return 1;
            if (setuid(pw->pw_uid) != 0) return 1;
            if (pw->pw_dir && pw->pw_dir[0]) setenv("HOME", pw->pw_dir, 1);
            setenv("USER", pw->pw_name, 1);
        }
        setVirtualKeyboardPrefInProcess(enable);
        return 0;
    }
    if (argc >= 3 && strcmp(argv[1], "--set-vk") == 0) {
        bool enable = (atoi(argv[2]) != 0);
        setVirtualKeyboardPrefInProcess(enable);
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "--status") == 0) {
        ConsoleState st = readConsoleState();
        SleepButtonStats sb = readSleepButtonStats();
        pid_t pid = findAssistiveControlPid(st.uid, st.isLoginWindow);
        printf("user=%s uid=%u loginwindow=%d locked=%d sleeping=%d btn_rpts=%d assistive_pid=%d\n",
               st.user[0] ? st.user : "(none)", (unsigned)st.uid, st.isLoginWindow ? 1 : 0,
               st.isLocked ? 1 : 0, sb.sleeping ? 1 : 0, sb.btnRpts, (int)pid);
        return 0;
    }
    if (argc >= 2 && (strcmp(argv[1], "--on") == 0 || strcmp(argv[1], "--off") == 0 ||
                      strcmp(argv[1], "--toggle") == 0)) {
        ConsoleState st = readConsoleState();
        bool show = true;
        if (strcmp(argv[1], "--off") == 0) {
            show = false;
        } else if (strcmp(argv[1], "--toggle") == 0) {
            show = (findAssistiveControlPid(st.uid, st.isLoginWindow) <= 1);
        }
        setLockKeyboardVisible(selfPath, st, show);
        return 0;
    }

    signal(SIGTERM, handleSignal);
    signal(SIGINT, handleSignal);
    setlinebuf(stderr);

    fprintf(stderr, "[babylon-lockkbd] started (double-press volume key while locked to toggle Assistive Control)\n");

    bool wasLocked = false;
    bool openedByDaemon = false;
    uid_t openedUid = 0;
    bool openedAtLoginWindow = false;
    bool haveBtnBaseline = false;
    int32_t lastBtnRpts = 0;
    int pressAccum = 0;
    uint64_t windowStartMs = 0;
    uint64_t cooldownUntilMs = 0;

    while (gRunning) {
        @autoreleasepool {
            ConsoleState st = readConsoleState();
            const bool lockedNow = st.isLocked || st.isLoginWindow;

            if (!lockedNow) {
                if (wasLocked || openedByDaemon) {
                    if (openedByDaemon) {
                        ConsoleState closeSt = st;
                        if (openedAtLoginWindow) {
                            closeSt.isLoginWindow = true;
                        } else if (openedUid != 0) {
                            closeSt.uid = openedUid;
                        }
                        setLockKeyboardVisible(selfPath, closeSt, false);
                        openedByDaemon = false;
                        openedUid = 0;
                        openedAtLoginWindow = false;
                    }
                    haveBtnBaseline = false;
                    pressAccum = 0;
                }
                wasLocked = false;
                usleep(kIdlePollUs);
                continue;
            }

            // Locked or on LoginWindow.
            if (!wasLocked) {
                wasLocked = true;
                haveBtnBaseline = false;
                pressAccum = 0;
            }

            SleepButtonStats sb = readSleepButtonStats();
            if (!sb.valid || sb.sleeping) {
                haveBtnBaseline = false;
                pressAccum = 0;
                usleep(kIdlePollUs);
                continue;
            }

            const uint64_t t = nowMs();
            if (!haveBtnBaseline) {
                lastBtnRpts = sb.btnRpts;
                haveBtnBaseline = true;
                pressAccum = 0;
                usleep(kLockedPollUs);
                continue;
            }

            int32_t delta = sb.btnRpts - lastBtnRpts;
            lastBtnRpts = sb.btnRpts;

            if (delta < 0) {
                pressAccum = 0;
            } else if (delta > 0 && t >= cooldownUntilMs) {
                if (pressAccum == 0 || (t - windowStartMs) > kDoublePressWindowMs) {
                    windowStartMs = t;
                    pressAccum = delta;
                } else {
                    pressAccum += delta;
                }
                if (pressAccum >= kMinDoublePressReports) {
                    pressAccum = 0;
                    cooldownUntilMs = t + kToggleCooldownMs;
                    const bool running = (findAssistiveControlPid(st.uid, st.isLoginWindow) > 1);
                    const bool wantShow = !running;
                    setLockKeyboardVisible(selfPath, st, wantShow);
                    openedByDaemon = wantShow;
                    openedUid = wantShow ? st.uid : 0;
                    openedAtLoginWindow = wantShow && st.isLoginWindow;
                }
            } else if (pressAccum > 0 && (t - windowStartMs) > kDoublePressWindowMs) {
                pressAccum = 0;
            }

            usleep(kLockedPollUs);
        }
    }

    fprintf(stderr, "[babylon-lockkbd] exiting\n");
    return 0;
}
