#ifndef DISPLAY_MONITOR_H
#define DISPLAY_MONITOR_H

namespace fallout {

int displayMonitorInit();
int displayMonitorReset();
void displayMonitorExit();
void displayMonitorAddMessage(char* string);
void displayMonitorDisable();
void displayMonitorEnable();
#ifdef __3DS__
// Renderer-only 167 x 60 CRT readout; nullptr when the native layout differs.
const unsigned char* displayMonitorTouchReadout();
// Original unlettered 167 x 60 glass, owned by the display monitor.
const unsigned char* displayMonitorTouchBackground();
#endif

} // namespace fallout

#endif /* DISPLAY_MONITOR_H */
