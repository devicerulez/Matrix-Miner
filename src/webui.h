#ifndef WEBUI_H
#define WEBUI_H
#ifdef NERDMINERV2
#include <Arduino.h>

void webUiBegin();            // load preferences, start backlight PWM (after display init)
void webUiLoop();             // call from loop()
void uiCycleBrightness();     // 100 -> 60 -> 30 -> 10 -> 100 %
void uiToggleBacklight();
bool uiBacklightOn();
bool uiNoteInput();           // button pressed: restart the idle timer; true if it only woke the display
void uiRequestRedraw();       // redraw now, without waiting for the next refresh
bool uiConsumeRedraw();
void uiRequestWifiPortal();   // reboot into the Wi-Fi configuration portal
bool uiConsumePortalRequest();// true once, at boot, after the request above
bool uiItalian();
const char *uiPassword();     // web page password (user: admin)

// implemented elsewhere, called when the web page saves the settings
void miningApplyPoolSettings(const char *pool, int port, const char *wallet, const char *pass); // mining.cpp
void applyTimezone(float tz);                                                                   // monitor.cpp
#endif
#endif
