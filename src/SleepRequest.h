#pragma once

// Ask the main loop to put the device to sleep, through the same
// enterDeepSleep() path the inactivity timeout uses: same sleep screen, same
// teardown. Deferred rather than called in place, because enterDeepSleep()
// runs the current activity's onExit(), and an activity calling it from its
// own loop() would be torn down while still on the stack. Serviced at the
// next loop() iteration, beside the timeout check.
void requestDeepSleep();

// A "Sleep" entry on the Home menu, after Settings and before any dual-boot
// siblings. For boards whose power button is wired straight to the power
// hardware, so firmware never sees it: on the M5PaperS3 a tap resets, a hold
// enters download mode, a double tap cuts power. Cutting power from a live
// screen leaves that screen frozen on the e-ink, looking usable; this lets the
// sleep screen go up first. Off unless the env sets it.
#ifndef CROSSPOINT_HOME_SLEEP
#define CROSSPOINT_HOME_SLEEP 0
#endif
