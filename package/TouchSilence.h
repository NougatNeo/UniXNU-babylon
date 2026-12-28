// SPDX-License-Identifier: BSD-2-Clause-Patent
// A contact whose lift event never arrived (babylon outer panel). The controller reports a finger on the glass about 122 times a
// second, whether it moves or not, and stops when it lifts. The touch thread clears a contact on its lift event; without that event
// the contact stayed down until the next touch, and a held key repeated. A contact is down but the controller has sent nothing for
// TOUCH_SILENCE_MS: the finger is gone. Host-tested by tests/babylon_touch_silence_host_test.cpp.
#ifndef BABYLON_TOUCH_SILENCE_H
#define BABYLON_TOUCH_SILENCE_H
#include <stdint.h>
#ifndef __cplusplus
#include <stdbool.h>
#endif

// About 24 missed reports, and short enough that a tap ends before the virtual keyboard's repeat starts at 320 ms.
#define TOUCH_SILENCE_MS 200u

struct touch_silence {uint32_t event_ms;};
#define TOUCH_SILENCE_INIT {0}

// An event of any kind was read from the controller.
static inline void touch_silence_event(struct touch_silence *silence, uint32_t now_ms) {silence->event_ms = now_ms;}

// After the FIFO is drained, with the time taken before the drain: a thread that did not run for a while reads the waiting events
// first and does not take its own delay for silence.
static inline bool touch_silence_lost_lift(const struct touch_silence *silence, bool any_down, uint32_t now_ms)
{
    return any_down && now_ms - silence->event_ms >= TOUCH_SILENCE_MS;
}

#endif
