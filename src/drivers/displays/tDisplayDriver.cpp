#include "displayDriver.h"

#ifdef T_DISPLAY

// T-Display S3: text-only "matrix" screens. No images and no smooth fonts: a redraw is
// a sprite fill plus a few dozen glyphs, so it costs the miner almost nothing.

#include <TFT_eSPI.h>
#include <WiFi.h>
#include "version.h"
#include "monitor.h"
#include "rotation.h"
#include "webui.h"
#include "drivers/storage/storage.h"

#ifndef GFXFF
#define GFXFF 1   // "font 1" selector that means: use the free font set with setFreeFont()
#endif

#define WIDTH 320
#define HEIGHT 170

#define MX_BG   0x0000
#define MX_HI   0xB7F6   // light green, values that matter
#define MX_FG   0x07E0   // green, normal text
#define MX_DIM  0x0360   // dark green, labels
#define MX_DARK 0x0180   // very dark green, rain tail
#define MX_GOLD 0xFEA0   // gold, a block was found

#define MONO     (&FreeMono9pt7b)
#define MONO_B   (&FreeMonoBold9pt7b)
#define MONO_B12 (&FreeMonoBold12pt7b)
#define MONO_B18 (&FreeMonoBold18pt7b)

#define LEFT_X   6
#define RIGHT_X  152
#define RAIN_X   304
#define LINE_H   17

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite background = TFT_eSprite(&tft);

void tDisplay_Init(void)
{
#ifdef PIN_ENABLE5V
  pinMode(PIN_ENABLE5V, OUTPUT);
  digitalWrite(PIN_ENABLE5V, HIGH);
#endif
  tft.init();
  tft.setRotation(ROTATION_90);
  tft.setSwapBytes(true);
  background.createSprite(WIDTH, HEIGHT);
  background.setSwapBytes(true);
}

void tDisplay_AlternateScreenState(void)
{
  Serial.println("Switching display state");
#ifdef NERDMINERV2
  uiToggleBacklight();   // the backlight is PWM driven
#else
  digitalWrite(TFT_BL, !digitalRead(TFT_BL));
#endif
}

void tDisplay_AlternateRotation(void)
{
  tft.setRotation(flipRotation(tft.getRotation()));
}

/*************************** drawing helpers ***************************/

static void txt(const String &s, int x, int y, uint16_t color, const GFXfont *font = MONO)
{
  background.setFreeFont(font);
  background.setTextColor(color);
  background.setTextDatum(TL_DATUM);
  background.drawString(s.c_str(), x, y, GFXFF);
}

static int txtWidth(const String &s, const GFXfont *font = MONO)
{
  background.setFreeFont(font);
  return background.textWidth(s.c_str(), GFXFF);
}

// big seven-segment digits (built-in font 7: digits, '.' and ':')
static int bigNumber(const String &s, int x, int y, uint16_t color)
{
  background.setTextColor(color);
  background.setTextDatum(TL_DATUM);
  background.drawString(s.c_str(), x, y, 7);
  return background.textWidth(s.c_str(), 7);
}

// label in dark green, value in light green; the label is always 7 characters wide
static void kv(int x, int y, const char *label, const String &value, uint16_t color = MX_HI)
{
  txt(label, x, y, MX_DIM);
  txt(value, x + 7 * 11, y, color);
}

// a column of random characters, brighter towards its head
static void rain(void)
{
  static const char chars[] = "0123456789ABCDEF";
  const int rows = HEIGHT / 14;
  int head = 3 + esp_random() % (rows - 3);
  char s[2] = {0, 0};
  for (int i = 0; i < 5; i++)
  {
    int row = head - i;
    if (row < 0) break;
    s[0] = chars[esp_random() % 16];
    uint16_t c = i == 0 ? MX_HI : (i == 1 ? MX_FG : (i == 2 ? MX_DIM : MX_DARK));
    txt(s, RAIN_X, row * 14, c);
  }
}

static void beginScreen(const char *title, const String &right)
{
  background.fillSprite(MX_BG);
  txt(String("> ") + title + "_", LEFT_X, 2, MX_FG, MONO_B);
  int w = txtWidth(right);
  txt(right, RAIN_X - 8 - w, 2, MX_DIM);
  background.drawFastHLine(0, 22, RAIN_X - 6, MX_DIM);
}

static void endScreen(void)
{
  rain();
  background.pushSprite(0, 0);
}

static String orDash(const String &s)
{
  return s.length() ? s : String("--");
}

// Valid blocks found: always visible in a box next to the hashrate. At 0 it is calm;
// as soon as the counter is above 0 the box turns gold and blinks at every redraw.
static void blocksBox(const String &count)
{
  const int x = 222, y = 28, w = 76, h = 48;
  bool found = count.toInt() > 0;
  bool inverted = found && ((millis() / 3000) & 1);
  uint16_t border = found ? MX_GOLD : MX_DIM;
  uint16_t label  = inverted ? MX_BG : (found ? MX_GOLD : MX_DIM);
  uint16_t number = inverted ? MX_BG : (found ? MX_GOLD : MX_FG);

  if (inverted) background.fillRect(x, y, w, h, MX_GOLD);
  else background.drawRect(x, y, w, h, border);
  if (found) background.drawRect(x + 1, y + 1, w - 2, h - 2, MX_GOLD);

  txt("BLOCKS", x + 5, y + 3, label);
  const GFXfont *f = txtWidth(count, MONO_B18) <= w - 6 ? MONO_B18 : MONO_B12;
  txt(count, x + (w - txtWidth(count, f)) / 2, y + (f == MONO_B18 ? 20 : 24), number, f);
}

/*************************** screens ***************************/

void tDisplay_MinerScreen(unsigned long mElapsed)
{
  mining_data d = getMiningData(mElapsed);
  Serial.printf(">>> Completed %s share(s), %s Khashes, avg. hashrate %s KH/s\n",
                d.completedShares.c_str(), d.totalKHashes.c_str(), d.currentHashRate.c_str());

  beginScreen("MINER", d.currentTime + "  " + d.temp + "C");

  int w = bigNumber(d.currentHashRate, 8, 26, MX_HI);
  txt("KH/s", 8 + w + 8, 54, MX_FG, MONO_B12);
  blocksBox(d.valids);

  int y = 82;
  const int step = 16;
  kv(LEFT_X,  y, "SHARES ", d.completedShares);
  kv(RIGHT_X, y, "JOBS   ", d.templates);
  y += step;
  kv(LEFT_X,  y, "BEST   ", d.bestDiff);
  y += step;
  kv(LEFT_X,  y, "TOTAL  ", d.totalMHashes + " MH");
  y += step;
  kv(LEFT_X,  y, "UPTIME ", d.timeMining);
  String ver = CURRENT_VERSION;   // free space at the right of the uptime row
  txt(ver, RAIN_X - 8 - txtWidth(ver), y, MX_DIM);
  y += step;
  // address of the web page (no login needed)
  String ip = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String("--");
  kv(LEFT_X,  y, "WEB    ", ip, MX_FG);
  endScreen();
}

void tDisplay_ClockScreen(unsigned long mElapsed)
{
  clock_data d = getClockData(mElapsed);

  beginScreen("CLOCK", d.currentHashRate + " KH/s");

  int tw = background.textWidth(d.currentTime.c_str(), 7);
  bigNumber(d.currentTime, (RAIN_X - tw) / 2, 28, MX_HI);

  String date = d.currentDate;
  txt(date, (RAIN_X - txtWidth(date, MONO_B12)) / 2, 82, MX_FG, MONO_B12);

  int y = 116;
  kv(LEFT_X, y, "PRICE  ", (d.btcPrice == "$0") ? String("--") : d.btcPrice);
  y += LINE_H;
  kv(LEFT_X, y, "BLOCK  ", orDash(d.blockHeight));
  endScreen();
}

void tDisplay_LoadingScreen(void)
{
  background.fillSprite(MX_BG);
  txt("> Matrix Miner_", 2, 52, MX_HI, MONO_B18);
  txt(CURRENT_VERSION, 4, 100, MX_FG, MONO_B12);
  background.pushSprite(0, 0);
}

void tDisplay_SetupScreen(void)
{
  bool it = uiItalian();
  background.fillSprite(MX_BG);
  txt("> WI-FI SETUP_", LEFT_X, 4, MX_HI, MONO_B12);
  txt(it ? "1. Connettiti alla rete" : "1. Join the network", LEFT_X, 40, MX_FG);
  txt(String("   ") + DEFAULT_SSID, LEFT_X, 58, MX_HI, MONO_B);
  txt(String(it ? "2. Password: " : "2. Password: ") + DEFAULT_WIFIPW, LEFT_X, 82, MX_FG);
  txt(it ? "3. Apri nel browser:" : "3. Open in the browser:", LEFT_X, 106, MX_FG);
  txt("   192.168.4.1", LEFT_X, 124, MX_HI, MONO_B);
  background.pushSprite(0, 0);
}

void tDisplay_AnimateCurrentScreen(unsigned long frame)
{
}

void tDisplay_DoLedStuff(unsigned long frame)
{
}

CyclicScreenFunction tDisplayCyclicScreens[] = {
    tDisplay_MinerScreen, tDisplay_ClockScreen
};

DisplayDriver tDisplayDriver = {
    tDisplay_Init,
    tDisplay_AlternateScreenState,
    tDisplay_AlternateRotation,
    tDisplay_LoadingScreen,
    tDisplay_SetupScreen,
    tDisplayCyclicScreens,
    tDisplay_AnimateCurrentScreen,
    tDisplay_DoLedStuff,
    SCREENS_ARRAY_SIZE(tDisplayCyclicScreens),
    0,
    WIDTH,
    HEIGHT};
#endif
