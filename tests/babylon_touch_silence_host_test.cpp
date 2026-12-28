/* SPDX-License-Identifier: BSD-2-Clause-Patent */
/*
 * Host ASan/UBSan test for package/TouchSilence.h: the outer panel's touch controller reports a held finger about 122 times a
 * second, still or moving. A lift event that never arrives must not leave the contact down.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "../package/TouchSilence.h"

// The outer touch thread's loop: every pollMs it drains the FIFO, then asks whether the contact it still holds went silent.
// Events arrive every 8 ms from downMs to lastEventMs; the lift event is lost. Returns when the contact is released, 0 if never.
static uint32_t releasedAt(uint32_t downMs, uint32_t lastEventMs, uint32_t endMs, uint32_t pollMs,
                           uint32_t stallAt = 0, uint32_t stallMs = 0) {
    touch_silence silence = TOUCH_SILENCE_INIT;
    uint32_t nextEvent = downMs;
    bool down = false;
    for (uint32_t elapsed = 0; elapsed < endMs - downMs; elapsed += pollMs) {
        if (stallMs && elapsed >= stallAt) {elapsed += stallMs; stallMs = 0;}
        const uint32_t now = downMs + elapsed;
        while (nextEvent - downMs <= lastEventMs - downMs && nextEvent - downMs <= elapsed) {
            touch_silence_event(&silence, now);
            down = true;
            nextEvent += 8;
        }
        if (touch_silence_lost_lift(&silence, down, now)) return now;
    }
    return 0;
}

static void test_lost_lift_is_released() {
    // The captured failure: down for 730 ms, no lift event, then nothing.
    const uint32_t at = releasedAt(1000, 1728, 60000, 4);
    assert(at >= 1728 + TOUCH_SILENCE_MS && at <= 1728 + TOUCH_SILENCE_MS + 8);
    // A tap is released before the key repeat starts, 320 ms after the press.
    const uint32_t tap = releasedAt(1000, 1080, 60000, 4);
    assert(tap && tap - 1000 < 320);
}

static void test_held_finger_is_kept() {
    assert(releasedAt(1000, 61000, 61000, 4) == 0);
    assert(releasedAt(1000, 61000, 61000, 10) == 0);
}

static void test_missed_reports_keep_a_held_finger() {
    // The longest sampling interval of three held touches on the panel was 128 ms, and every interval had new events.
    touch_silence silence = TOUCH_SILENCE_INIT;
    touch_silence_event(&silence, 1000);
    assert(!touch_silence_lost_lift(&silence, true, 1000 + 128));
}

static void test_stalled_thread_keeps_a_held_finger() {
    // The thread did not run for a second: the events waited in the FIFO and are read before the check.
    assert(releasedAt(1000, 11000, 11000, 4, 3000, 1000) == 0);
}

static void test_clock_wrap() {
    const uint32_t down = UINT32_MAX - 300;
    assert(releasedAt(down, down + 5000, down + 5000, 4) == 0);
    const uint32_t at = releasedAt(down, down + 240, down + 5000, 4);
    assert(at && at - (down + 240) >= TOUCH_SILENCE_MS && at - (down + 240) <= TOUCH_SILENCE_MS + 8);
}

static void test_idle_panel_and_new_touch() {
    touch_silence silence = TOUCH_SILENCE_INIT;
    assert(!touch_silence_lost_lift(&silence, false, 0));
    assert(!touch_silence_lost_lift(&silence, false, 3600000));
    touch_silence_event(&silence, 3600004);
    assert(!touch_silence_lost_lift(&silence, true, 3600004));
    assert(!touch_silence_lost_lift(&silence, true, 3600004 + TOUCH_SILENCE_MS - 1));
    assert(touch_silence_lost_lift(&silence, true, 3600004 + TOUCH_SILENCE_MS));
}

int main() {
    test_lost_lift_is_released();
    test_held_finger_is_kept();
    test_missed_reports_keep_a_held_finger();
    test_stalled_thread_keeps_a_held_finger();
    test_clock_wrap();
    test_idle_panel_and_new_touch();
    printf("PASS: babylon touch silence host tests\n");
    return 0;
}
