#ifdef NERDMINERV2
#include "webui.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include "drivers/storage/storage.h"
#include "drivers/storage/nvMemory.h"
#include "wManager.h"

extern TSettings Settings;
extern nvMemory nvMem;
extern uint32_t hashes, Mhashes;
extern volatile uint32_t shares, valids;
extern double best_diff;

#define BL_CHANNEL 7

static WebServer server(80);
static bool started = false, blOn = true, italian = true;
static uint8_t brightness = 100;        // percent
static char password[9] = "";
static char token[17] = "";             // anti-CSRF, new at every boot
static float khs = 0;
static unsigned long restartAt = 0;
static volatile bool redraw = false;

bool uiBacklightOn() { return blOn; }
void uiRequestRedraw() { redraw = true; }
bool uiConsumeRedraw() { bool r = redraw; redraw = false; return r; }

static void applyBacklight() { ledcWrite(BL_CHANNEL, blOn ? brightness * 255 / 100 : 0); }

static void randomString(char *out, size_t len) {
  const char *abc = "abcdefghjkmnpqrstuvwxyz23456789";
  for (size_t i = 0; i < len; i++) out[i] = abc[esp_random() % strlen(abc)];
  out[len] = 0;
}

void webUiBegin() {
  Preferences p;
  p.begin("webui", false);
  italian = p.getBool("it", true);
  brightness = constrain(p.getUChar("bright", 100), 10, 100);
  String saved = p.getString("pwd", "");
  if (saved.length() != 8) {
    // esp_random() is only truly random with the radio on
    WiFi.mode(WIFI_STA);
    randomString(password, 8);
    p.putString("pwd", password);
  } else strlcpy(password, saved.c_str(), sizeof(password));
  p.end();
  ledcSetup(BL_CHANNEL, 5000, 8);
  ledcAttachPin(TFT_BL, BL_CHANNEL);
  applyBacklight();
}

bool uiItalian() { return italian; }
const char *uiPassword() { return password; }

static void saveUi() {
  Preferences p;
  p.begin("webui", false);
  p.putBool("it", italian);
  p.putUChar("bright", brightness);
  p.end();
}

void uiToggleBacklight() { blOn = !blOn; applyBacklight(); if (blOn) redraw = true; }

void uiCycleBrightness() {
  brightness = brightness > 60 ? 60 : brightness > 30 ? 30 : brightness > 10 ? 10 : 100;
  blOn = true;
  applyBacklight();
  saveUi();
}

void uiRequestWifiPortal() {
  Preferences p;
  p.begin("webui", false);
  p.putBool("portal", true);
  p.end();
  ESP.restart();
}

bool uiConsumePortalRequest() {
  Preferences p;
  p.begin("webui", false);
  bool req = p.getBool("portal", false);
  if (req) p.putBool("portal", false);
  p.end();
  return req;
}

static String esc(const String &s) {
  String o;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&') o += "&amp;";
    else if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;";
    else o += c;
  }
  return o;
}

static const char *tr(const char *it, const char *en) { return italian ? it : en; }

static bool auth() {
  if (server.authenticate("admin", password)) return true;
  server.requestAuthentication();
  return false;
}

static bool authPost() {
  if (!auth()) return false;
  if (server.arg("token") == token) return true;
  server.send(403, "text/plain", tr("Pagina scaduta, ricaricala", "Page expired, reload it"));
  return false;
}

static String field(const char *label, const char *name, const String &value, const char *attr) {
  return String("<label>") + label + "<input name=\"" + name + "\" value=\"" + esc(value) + "\" " + attr + "></label>";
}

static String buildPage() {
  String h;
  h.reserve(5000);
  h += "<!doctype html><html lang=\""; h += italian ? "it" : "en";
  h += "\"><meta charset=utf-8><meta name=viewport content=\"width=device-width,initial-scale=1\">"
       "<title>T-Display S3 Miner</title><style>body{font-family:system-ui,sans-serif;background:#111;color:#eee;max-width:420px;margin:auto;padding:16px}"
       "section{background:#1c1c1c;border-radius:10px;padding:14px;margin-bottom:14px}label{display:block;margin:10px 0;font-size:14px}"
       "input,select{box-sizing:border-box;width:100%;padding:9px;margin-top:4px;background:#222;color:#eee;border:1px solid #444;border-radius:6px}"
       "button{width:100%;padding:11px;border:0;border-radius:6px;background:#f7931a;color:#000;font-weight:600}.red{background:#c0392b;color:#fff}"
       "b{float:right}p{margin:8px 0}</style><h1>T-Display S3 Miner</h1><section>";
  const char *labels[] = {"Hashrate (KH/s)", tr("Share valide a 32 bit", "32-bit shares"), tr("Miglior difficolt&agrave;", "Best difficulty"), tr("Blocchi trovati", "Blocks found")};
  const char *ids[] = {"k", "s", "d", "v"};
  for (int i = 0; i < 4; i++) h += String("<p>") + labels[i] + "<b id=" + ids[i] + ">-</b></p>";
  h += "</section><section><form method=post action=/save>";
  h += String("<input type=hidden name=token value=") + token + ">";
  h += String("<label>") + tr("Lingua", "Language") + "<select name=lang><option value=it" + (italian ? " selected" : "") +
       ">Italiano</option><option value=en" + (italian ? "" : " selected") + ">English</option></select></label>";
  h += field(tr("Indirizzo Bitcoin", "Bitcoin address"), "wallet", Settings.BtcWallet, "maxlength=79 required");
  h += field("Pool", "pool", Settings.PoolAddress, "maxlength=79 required");
  h += field(tr("Porta del pool", "Pool port"), "port", String(Settings.PoolPort), "type=number min=1 max=65535 required");
  h += field(tr("Password del pool", "Pool password"), "ppass", Settings.PoolPassword, "maxlength=79");
  h += field(tr("Fuso orario (ore da UTC)", "Time zone (hours from UTC)"), "tz", String(Settings.Timezone, 2), "type=number min=-12 max=14 step=0.25 required");
  h += field(tr("Luminosit&agrave; (10-100 %)", "Brightness (10-100 %)"), "bright", String(brightness), "type=number min=10 max=100 required");
  h += String("<button>") + tr("Salva e riavvia", "Save and restart") + "</button></form></section>";
  h += String("<section><form method=post action=/reset onsubmit=\"return confirm('") +
       tr("Cancellare Wi-Fi e configurazione?", "Erase Wi-Fi and settings?") + "')\"><input type=hidden name=token value=" + token +
       "><button class=red>" + tr("Ripristino di fabbrica", "Factory reset") + "</button></form></section>";
  h += "<script>async function u(){try{const j=await(await fetch('/status')).json();for(const i in j)document.getElementById(i).textContent=j[i]}catch(e){}}u();setInterval(u,5000)</script></html>";
  return h;
}

static void handleSave() {
  if (!authPost()) return;
  String wallet = server.arg("wallet"), pool = server.arg("pool"), ppass = server.arg("ppass");
  wallet.trim(); pool.trim();
  long port = server.arg("port").toInt();
  float tz = server.arg("tz").toFloat();
  if (!wallet.length() || wallet.length() > 79 || !pool.length() || pool.length() > 79 || ppass.length() > 79 ||
      port < 1 || port > 65535 || tz < -12 || tz > 14) {
    server.send(400, "text/plain", tr("Valori non validi", "Invalid values"));
    return;
  }
  italian = server.arg("lang") != "en";
  brightness = constrain(server.arg("bright").toInt(), 10, 100);
  applyBacklight();
  saveUi();
  strlcpy(Settings.BtcWallet, wallet.c_str(), sizeof(Settings.BtcWallet));
  strlcpy(Settings.PoolPassword, ppass.c_str(), sizeof(Settings.PoolPassword));
  Settings.PoolAddress = pool;
  Settings.PoolPort = port;
  Settings.Timezone = tz;
  if (!nvMem.saveConfig(&Settings)) {
    server.send(500, "text/plain", tr("Salvataggio fallito", "Save failed"));
    return;
  }
  server.send(200, "text/html; charset=utf-8", String("<meta http-equiv=refresh content=\"15;url=/\">") + tr("Salvato. Riavvio in corso...", "Saved. Restarting..."));
  restartAt = millis() + 1500;
}

static void startServer() {
  randomString(token, 16);
  server.on("/", HTTP_GET, []() { if (auth()) server.send(200, "text/html; charset=utf-8", buildPage()); });
  server.on("/status", HTTP_GET, []() {
    if (!auth()) return;
    char j[128];
    snprintf(j, sizeof(j), "{\"k\":\"%.1f\",\"s\":%u,\"d\":\"%.4g\",\"v\":%u}", khs, (unsigned)shares, best_diff, (unsigned)valids);
    server.send(200, "application/json", j);
  });
  server.on("/save", HTTP_POST, handleSave);
  server.on("/reset", HTTP_POST, []() {
    if (!authPost()) return;
    server.send(200, "text/plain", tr("Ripristino in corso...", "Resetting..."));
    delay(500);
    reset_configuration();
  });
  server.begin();
  started = true;
  Serial.printf("Web UI: http://%s  user: admin  password: %s\n", WiFi.localIP().toString().c_str(), password);
}

void webUiLoop() {
  static unsigned long last = 0;
  static uint64_t lastTotal = 0;
  unsigned long now = millis();
  if (now - last >= 5000) {
    uint64_t total = (uint64_t)Mhashes * 1000000ULL + hashes;
    if (total >= lastTotal) khs = (float)(total - lastTotal) / (now - last);
    lastTotal = total;
    last = now;
  }
  if (!started) {
    if (WiFi.status() == WL_CONNECTED) startServer();
    return;
  }
  server.handleClient();
  if (restartAt && (long)(now - restartAt) >= 0) ESP.restart();
}
#endif
