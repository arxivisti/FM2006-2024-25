// =============================================================================
// FM2006 Pixel 2.5D Match Viewer, version 2.4
//
//   fm2006_pixel25d_viewer.exe                 watch the live match (default)
//   fm2006_pixel25d_viewer.exe --demo          a fifteen-second attack, looped
//   fm2006_pixel25d_viewer.exe --showcase      what is new, in thirty seconds
//   fm2006_pixel25d_viewer.exe --attach        over the pitch in the game: the game starts it on F10
//   fm2006_pixel25d_viewer.exe --self-test     examine itself, unseen, and write a report
//   fm2006_pixel25d_viewer.exe --capture DIR   write the four showcase PNGs
//   fm2006_pixel25d_viewer.exe --bench         measure frame times
//
// Keys: C camera, V a camera that leans in or the classic one, 1/2/3 pixel zoom, + and - or the
//       wheel nearer and farther, Tab statistics, H scoreboard, F11 full screen, Esc quit;
//       in the demo also F12 weather and Space pause.
// Original code and artwork, CC0-1.0.
// =============================================================================
#include "selftest.h"

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); // or Windows would stretch, and blur, the window
    return px::run_app(inst, px::parse_options(GetCommandLineW()));
}
