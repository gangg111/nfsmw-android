#pragma once
#include <string>
#include <vector>
// Maps the owner's PE data, binds imports, tests lifted code and attempts CRT
// entry until the first unsupported host service. Returns an honest status.
std::string connectGuestRuntime(const char* executable);
void requestGuestRuntimeStop();
void setGuestPaused(bool paused);
void setGuestDisplaySize(unsigned width,unsigned height);
void noteGuestWindowSize(unsigned width,unsigned height);
void setGuestKey(unsigned scan,bool down);
/** A movie is playing: ends it (the press is the player's skip and should not reach the game). */
bool requestGuestMovieSkip();
/** Automatic GPU turbo (gpu_turbo.h) on, or never; from the overlay. */
void setGuestGpuTurbo(bool automatic);
/** Frames presented so far and the last intervals between them (us), for the telemetry. */
unsigned guestPresentedFrames();
unsigned guestFrameIntervals(uint32_t* out,unsigned capacity);
void clearGuestInput();
bool guestDrivingControls();
bool guestPostRaceMenu();
/** A race intro (NIS) plays; Enter skips it. */
bool guestRaceIntro();
/** A game text field (profile name and the like) is waiting for typed characters. */
bool guestTextFieldActive();
/** The game quit on its own (exit menu); the activity should finish. */
bool guestQuitRequested();
// A message for the player that does not stop the game (shown by GameActivity); empty when none.
std::string takeGuestNotice();
// Physical gamepad seen by the game as a DirectInput joystick: axes X, Y, Z
// (triggers), Rx, Ry, Rz in -1..1; buttons A B X Y LB RB Back Start LS RS as bits.
void setGuestPad(const float axes[6],uint32_t buttons,int hatX,int hatY);
void setGuestPadConnected(bool connected);
// True while the game has the joystick acquired (then the pad stops emulating keys).
bool guestGamepadInUse();
// The game's force feedback on the pad as two motor levels 0..1 (guest_input.inc).
void guestRumble(float& strong,float& weak);
// The player car for the pad effects (Rumble.java, dualsense_haptics.cpp): speed m/s, gear (0 R, 1 N, 2..
// first; -1 none), RPM, throttle 0..1, driven wheel slip, surface type. Not located in speed.exe yet: -1 gear.
void guestCarState(float out[6]);
int guestManualGears();   // 1 manual transmission or a drag race, 0 automatic, -1 not read
bool guestSmsEnvelopeShown();   // NFSU2's phone widget; Most Wanted has none
std::string guestGameRoot();     // host folder of the game data; empty: the pad speaker loads nothing
// Launcher option; only before the guest boots.
void setGuestWidescreen(bool enabled);
void setGuestOnlineServer(const std::string& host);
void setGuestNetworkIdentity(uint64_t identity);
/** Touch as mouse: x/y as a fraction of the game view; phase 0 down, 1 move, 2 up (left button). */
void setGuestPointer(float x,float y,int phase);
/** Posts WM_CHAR messages (the game's text fields read those); 8 is backspace. */
void typeGuestText(const std::vector<uint32_t>& characters);
void setGuestLanguage(const char* language);
void setGuestResolution(unsigned width,unsigned height);
void setGuestFrameLimit(unsigned framesPerSecond);
