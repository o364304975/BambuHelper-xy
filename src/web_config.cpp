#include "web_config.h"
#include "config.h"
#include "config_store.h"
#include "printer_store.h"
#include "printer_state.h"
#include "wifi_manager.h"
#include "mqtt_client.h"
#include "bambu_cloud.h"
#include "lan_discovery.h"
#include "display_ui.h"
#include "cloud_store.h"
#include "ota_update.h"
#include "web_ui.h"

#include <WebServer.h>
#include <ArduinoJson.h>
#include <Update.h>
#include <HTTPClient.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <time.h>
#include <strings.h>
#include <nvs.h>

namespace WebConfig {
namespace {

WebServer server(80);

// ---------------- NVS 空间统计（诊断：绑定 / 凭据均保存在 NVS） ----------------
void fillNvsStats(JsonObject o) {
  nvs_stats_t st;
  if (nvs_get_stats(NULL, &st) == ESP_OK) {
    o["used"] = (unsigned)st.used_entries;
    o["free"] = (unsigned)st.free_entries;
    o["available"] = (unsigned)st.available_entries;
    o["total"] = (unsigned)st.total_entries;
    o["namespaces"] = (unsigned)st.namespace_count;
    o["pct"] = st.total_entries ? (int)((uint64_t)st.used_entries * 100 / st.total_entries) : 0;
  }
}

// ---------------- OTA 状态 ----------------
struct OtaUrlState {
  volatile bool running;
  volatile bool done;
  volatile bool failed;
  volatile int progress;
  char msg[120];
};
OtaUrlState g_otaUrl = {false, false, false, 0, ""};

bool g_otaBegun = false;
bool g_otaUploadOk = false;
String g_otaUploadErr;

bool g_rebootPending = false;
uint32_t g_rebootAtMs = 0;

void scheduleReboot(uint32_t delayMs) {
  g_rebootPending = true;
  g_rebootAtMs = millis() + delayMs;
}

// ---------------- 工具函数 ----------------

void trimInPlace(char* s) {
  if (!s) return;
  char* start = s;
  while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') start++;
  if (start != s) memmove(s, start, strlen(start) + 1);
  size_t len = strlen(s);
  while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) {
    s[--len] = '\0';
  }
}

void sanitizeHostname(char* h) {
  char out[33];
  size_t n = 0;
  for (size_t i = 0; h[i] != '\0' && n < sizeof(out) - 1; i++) {
    char c = h[i];
    bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-';
    if (ok) out[n++] = c;
  }
  out[n] = '\0';
  if (n == 0) strlcpy(out, DEF_HOSTNAME, sizeof(out));
  strlcpy(h, out, 33);
}

void sendJson(int code, const JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  server.send(code, "application/json; charset=utf-8", out);
}

void sendError(int code, const char* msg) {
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = msg;
  sendJson(code, doc);
}

void sendError(int code, const String& msg) {
  sendError(code, msg.c_str());
}

bool isValidIp4(const char* s) {
  if (!s || s[0] == '\0') return false;
  int parts = 0;
  const char* p = s;
  while (*p) {
    if (*p < '0' || *p > '9') return false;
    int v = 0, digits = 0;
    while (*p >= '0' && *p <= '9' && digits < 3) {
      v = v * 10 + (*p - '0');
      p++;
      digits++;
    }
    if (v > 255) return false;
    parts++;
    if (*p == '.') p++;
    else if (*p != '\0') return false;
  }
  return parts == 4;
}

void normalizeUid(char* dst, size_t dstSize, const char* raw) {
  String u = raw ? String(raw) : String();
  u.trim();
  if (u.length() == 0) {
    dst[0] = '\0';
    return;
  }
  if (u.startsWith("u_")) strlcpy(dst, u.c_str(), dstSize);
  else {
    String t = String("u_") + u;
    strlcpy(dst, t.c_str(), dstSize);
  }
}

// ---------------- 页面 ----------------

// 配网热点模式（192.168.4.1）：弹出独立配网页面
bool redirectSetupIfAp() {
  if (!WifiManager::isApMode()) return false;
  server.sendHeader("Location", String("http://") + AP_DEFAULT_IP + "/setup", true);
  server.sendHeader("Cache-Control", "no-store");
  server.send(302, "text/html; charset=utf-8",
              String("<meta http-equiv=\"refresh\" content=\"0; url=http://") + AP_DEFAULT_IP + "/setup\">正在打开配网页面...");
  return true;
}

void handleRoot() {
  if (WifiManager::isApMode()) {
    server.send_P(200, "text/html; charset=utf-8", PAGE_SETUP);
    return;
  }
  server.send_P(200, "text/html; charset=utf-8", PAGE_MONITOR);
}
void handleSetupPage() { server.send_P(200, "text/html; charset=utf-8", PAGE_SETUP); }
void handleBindPage() { if (redirectSetupIfAp()) return; server.send_P(200, "text/html; charset=utf-8", PAGE_BIND); }
void handleWifiPage() { if (redirectSetupIfAp()) return; server.send_P(200, "text/html; charset=utf-8", PAGE_WIFI); }
void handleDisplayPage() { if (redirectSetupIfAp()) return; server.send_P(200, "text/html; charset=utf-8", PAGE_DISPLAY); }
void handleIoPage() { if (redirectSetupIfAp()) return; server.send_P(200, "text/html; charset=utf-8", PAGE_IO); }
void handleOtaPage() { if (redirectSetupIfAp()) return; server.send_P(200, "text/html; charset=utf-8", PAGE_OTA); }

// 手机 / 电脑连上配网热点后，系统 captive portal 探测地址统一跳转到独立配网页面
void handleCaptive() { redirectSetupIfAp(); }
void handleCss() { server.send_P(200, "text/css; charset=utf-8", WEB_CSS); }
void handleJs() { server.send_P(200, "application/javascript; charset=utf-8", WEB_JS); }
void handleFavicon() { server.send(204, "text/plain", ""); }

// ---------------- GET /api/time（当前时间与屏幕显示格式预览） ----------------

String fmtDateStr(const struct tm& t, uint8_t fmt) {
  char b[24];
  if (fmt == 1) snprintf(b, sizeof(b), "%02d/%02d", t.tm_mon + 1, t.tm_mday);
  else if (fmt == 2) snprintf(b, sizeof(b), "%02d/%02d", t.tm_mday, t.tm_mon + 1);
  else snprintf(b, sizeof(b), "%04d-%02d-%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
  return String(b);
}

String fmtTimeStr(const struct tm& t, uint8_t fmt) {
  char b[20];
  if (fmt == 1) {
    int h = t.tm_hour % 12;
    if (h == 0) h = 12;
    snprintf(b, sizeof(b), "%d:%02d %s", h, t.tm_min, t.tm_hour < 12 ? "AM" : "PM");
  } else {
    snprintf(b, sizeof(b), "%02d:%02d", t.tm_hour, t.tm_min);
  }
  return String(b);
}

void handleTime() {
  AppConfig c = getConfig();
  JsonDocument res;
  res["ok"] = true;
  struct tm t;
  if (getLocalTime(&t, 0)) {
    char buf[48];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d", t.tm_year + 1900, t.tm_mon + 1,
             t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
    res["synced"] = true;
    res["time"] = buf;
    res["display"] = fmtDateStr(t, c.dateFormat) + " " + fmtTimeStr(t, c.timeFormat);
  } else {
    res["synced"] = false;
  }
  sendJson(200, res);
}

// ---------------- GET /api/status ----------------

// 计算当前实际生效的屏幕亮度（含夜间时段）与夜间模式是否生效
void calcEffectiveBrightness(const AppConfig& c, uint8_t& eff, bool& nightActive) {
  eff = c.brightness;
  nightActive = false;
  struct tm t;
  if (c.nightStart != c.nightEnd && getLocalTime(&t, 0)) {
    int h = t.tm_hour;
    if (c.nightStart < c.nightEnd) nightActive = (h >= (int)c.nightStart && h < (int)c.nightEnd);
    else nightActive = (h >= (int)c.nightStart || h < (int)c.nightEnd);
    if (nightActive) eff = c.nightBrightness;
  }
}

void handleStatus() {
  AppConfig c = getConfig();
  uint8_t effBrightness = c.brightness;
  bool nightActive = false;
  calcEffectiveBrightness(c, effBrightness, nightActive);

  JsonDocument doc;
  doc["fw"] = FW_VERSION;
  doc["name"] = FW_NAME;
  doc["chip"] = ESP.getChipModel();
  doc["uptime"] = millis() / 1000UL;

  JsonObject wifi = doc["wifi"].to<JsonObject>();
  bool staConn = WifiManager::isConnected();
  wifi["connected"] = staConn;
  wifi["ap"] = WifiManager::isApMode();
  wifi["ssid"] = staConn ? WifiManager::staSsid() : String();
  wifi["ip"] = WifiManager::staIp();
  wifi["rssi"] = WifiManager::rssi();
  wifi["apSsid"] = WifiManager::apSsid();
  wifi["apIp"] = AP_DEFAULT_IP;

  JsonObject cfg = doc["config"].to<JsonObject>();
  cfg["wifiSsid"] = c.wifiSsid;
  cfg["wifiPass"] = c.wifiPass;
  cfg["hostname"] = c.hostname;
  cfg["useStatic"] = c.useStatic;
  cfg["staticIp"] = c.staticIp;
  cfg["gateway"] = c.gateway;
  cfg["subnet"] = c.subnet;
  cfg["dns"] = c.dns;
  cfg["activePrinter"] = c.activePrinter;
  cfg["brightness"] = c.brightness;
  cfg["nightActive"] = nightActive;
  cfg["effBrightness"] = effBrightness;
  cfg["theme"] = c.theme;
  cfg["rotateSec"] = c.rotateSec;
  cfg["timeFormat"] = c.timeFormat;
  cfg["dateFormat"] = c.dateFormat;
  cfg["standbyClock"] = c.standbyClock;
  cfg["nightStart"] = c.nightStart;
  cfg["nightEnd"] = c.nightEnd;
  cfg["nightBrightness"] = c.nightBrightness;
  cfg["screenFields"] = c.screenFields;
  cfg["progressStyle"] = c.progressStyle;
  cfg["ledFinish"] = c.ledFinish;
  cfg["ledError"] = c.ledError;
  cfg["buzzerOn"] = c.buzzerOn;
  cfg["ioBtnPin"] = c.ioBtnPin;
  cfg["ioLedPin"] = c.ioLedPin;
  cfg["ioBuzzerPin"] = c.ioBuzzerPin;
  cfg["ledActiveLow"] = c.ledActiveLow;
  cfg["ledBrightness"] = c.ledBrightness;
  cfg["lcdBlPin"] = c.lcdBlPin;
  cfg["autoOta"] = c.autoOta;

  OtaUpdate::fillState(doc["ota"].to<JsonObject>());
  fillNvsStats(doc["nvs"].to<JsonObject>());

  // 独立持久化的云端登录凭据（解绑槽位后仍保留，可继续绑定打印机而无需重新登录 / 输入令牌）
  JsonObject cs = doc["cloudSaved"].to<JsonObject>();
  CloudCred cTok, cAcc;
  bool hasTokCred = cloudStoreGet(BIND_TOKEN, cTok) && cTok.token[0] != '\0';
  bool hasAccCred = cloudStoreGet(BIND_ACCOUNT, cAcc) && cAcc.account[0] != '\0';
  cs["token"] = hasTokCred;
  cs["tokenRegion"] = hasTokCred ? (cTok.region == 'g' ? "g" : "c") : "";
  cs["account"] = hasAccCred ? String(cAcc.account) : String();
  cs["accountRegion"] = hasAccCred ? (cAcc.region == 'g' ? "g" : "c") : "";
  cs["hasPassword"] = hasAccCred && cAcc.password[0] != '\0';
  cs["hasToken"] = hasAccCred && cAcc.token[0] != '\0';

  JsonArray printers = doc["printers"].to<JsonArray>();
  uint32_t now = millis();
  for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
    PrinterConfig pc = getPrinterConfig(i);
    PrinterState st = getPrinterState(i);

    JsonObject p = printers.add<JsonObject>();
    p["slot"] = i;
    p["bound"] = pc.bound;
    p["bindType"] = pc.bindType;
    p["bindTypeName"] = bindTypeName(pc.bindType);
    p["name"] = pc.name;
    p["region"] = String(pc.region);
    p["ip"] = pc.ip;
    p["serial"] = pc.serial;
    p["accessCode"] = pc.accessCode;
    p["account"] = pc.account;
    p["uid"] = pc.uid;
    p["hasToken"] = pc.token[0] != '\0';
    p["hasPassword"] = pc.password[0] != '\0';

    p["connected"] = st.mqttConnected;
    p["hasReport"] = st.hasReport;
    p["state"] = st.gcodeState;
    p["stateText"] = (st.mqttConnected && !st.stateKnown) ? "同步中" : stateToChinese(st.gcodeState);
    p["progress"] = st.progress;
    p["remainingMin"] = st.remainingMin;
    p["layerNum"] = st.layerNum;
    p["totalLayers"] = st.totalLayers;
    p["nozzle"] = st.nozzleTemp;
    p["nozzleTarget"] = st.nozzleTarget;
    p["bed"] = st.bedTemp;
    p["bedTarget"] = st.bedTarget;
    p["chamber"] = st.chamberTemp;
    p["speed"] = st.speedLevel;
    p["file"] = st.subtask;
    p["error"] = st.printError;
    char errHex[16];
    snprintf(errHex, sizeof(errHex), "0x%08X", (uint32_t)st.printError);
    p["errorHex"] = errHex;
    p["fan"] = st.fanCooling;
    p["amsTemp"] = st.amsTemp;
    p["amsHumidity"] = st.amsHumidity;
    p["amsUnits"] = st.amsUnits;
    p["trayCount"] = st.trayCount;
    int ago = -1;
    if (st.hasReport) ago = (int)((now - st.lastReportMs) / 1000UL);
    p["reportAgo"] = ago;

    JsonArray slots = p["amsSlots"].to<JsonArray>();
    for (int u = 0; u < st.amsUnits && u < AMS_MAX_UNITS; u++) {
      slots.add((int)st.amsSlots[u]);
    }
    JsonArray trays = p["trays"].to<JsonArray>();
    for (int t = 0; t < AMS_MAX_TRAYS; t++) {
      if (!st.trays[t].present) continue;
      JsonObject tr = trays.add<JsonObject>();
      tr["unit"] = t / AMS_MAX_SLOTS;
      tr["slot"] = t % AMS_MAX_SLOTS;
      tr["type"] = st.trays[t].type;
      char hex[10];
      snprintf(hex, sizeof(hex), "%06X", (unsigned)(st.trays[t].color & 0xFFFFFF));
      tr["color"] = hex;
      tr["remain"] = st.trays[t].remain;
    }
  }

  sendJson(200, doc);
}

// ---------------- GET /api/scan ----------------

void handleScan() {
  String out = WifiManager::scanJson();
  server.send(200, "application/json; charset=utf-8", out);
}

// ---------------- POST /api/config（WiFi + 屏幕设置） ----------------

void handleConfig() {
  if (!server.hasArg("plain")) {
    sendError(400, "缺少请求内容");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "JSON 格式错误");
    return;
  }

  AppConfig oldC = getConfig();
  AppConfig c = oldC;

  auto copyField = [&](const char* key, char* dst, size_t dstSize) {
    if (!doc[key].is<const char*>()) return;
    const char* v = doc[key].as<const char*>();
    if (!v) v = "";
    strlcpy(dst, v, dstSize);
    trimInPlace(dst);
  };

  copyField("wifiSsid", c.wifiSsid, sizeof(c.wifiSsid));
  if (doc["wifiPass"].is<const char*>()) {
    const char* v = doc["wifiPass"].as<const char*>();
    strlcpy(c.wifiPass, v ? v : "", sizeof(c.wifiPass));
  }
  copyField("hostname", c.hostname, sizeof(c.hostname));
  copyField("staticIp", c.staticIp, sizeof(c.staticIp));
  copyField("gateway", c.gateway, sizeof(c.gateway));
  copyField("subnet", c.subnet, sizeof(c.subnet));
  copyField("dns", c.dns, sizeof(c.dns));
  if (doc["useStatic"].is<bool>()) c.useStatic = doc["useStatic"].as<bool>();
  if (c.subnet[0] == '\0') strlcpy(c.subnet, "255.255.255.0", sizeof(c.subnet));
  sanitizeHostname(c.hostname);

  if (c.useStatic) {
    if (!isValidIp4(c.staticIp) || !isValidIp4(c.gateway) || !isValidIp4(c.subnet) ||
        (c.dns[0] != '\0' && !isValidIp4(c.dns))) {
      sendError(400, "静态 IP、网关、子网掩码格式不正确（DNS 可留空）");
      return;
    }
  }

  bool wifiChanged = strcmp(oldC.wifiSsid, c.wifiSsid) != 0 || strcmp(oldC.wifiPass, c.wifiPass) != 0;
  bool hostChanged = strcmp(oldC.hostname, c.hostname) != 0;
  bool networkChanged = oldC.useStatic != c.useStatic || strcmp(oldC.staticIp, c.staticIp) != 0 ||
                        strcmp(oldC.gateway, c.gateway) != 0 || strcmp(oldC.subnet, c.subnet) != 0 ||
                        strcmp(oldC.dns, c.dns) != 0;

  setConfig(c);

  bool reboot = wifiChanged || hostChanged || networkChanged;

  JsonDocument res;
  res["ok"] = true;
  res["reboot"] = reboot;
  res["apIp"] = AP_DEFAULT_IP;
  sendJson(200, res);

  if (reboot) {
    delay(400);
    Serial.println("[系统] WiFi 配置已更新，正在重启...");
    ESP.restart();
  }
}

// ---------------- POST /api/display（屏幕显示设置，立即生效，无需重启） ----------------

void handleDisplay() {
  if (!server.hasArg("plain")) {
    sendError(400, "缺少请求内容");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "JSON 格式错误");
    return;
  }
  AppConfig c = getConfig();

  if (doc["brightness"].is<int>()) c.brightness = (uint8_t)constrain(doc["brightness"].as<int>(), 0, 100);
  if (doc["theme"].is<int>()) c.theme = (uint8_t)constrain(doc["theme"].as<int>(), 0, 3);
  if (doc["rotateSec"].is<int>()) c.rotateSec = (uint16_t)constrain(doc["rotateSec"].as<int>(), 0, 60);
  if (doc["timeFormat"].is<int>()) c.timeFormat = (uint8_t)constrain(doc["timeFormat"].as<int>(), 0, 1);
  if (doc["dateFormat"].is<int>()) c.dateFormat = (uint8_t)constrain(doc["dateFormat"].as<int>(), 0, 2);
  if (doc["standbyClock"].is<bool>()) c.standbyClock = doc["standbyClock"].as<bool>();
  if (doc["nightStart"].is<int>()) c.nightStart = (uint8_t)constrain(doc["nightStart"].as<int>(), 0, 23);
  if (doc["nightEnd"].is<int>()) c.nightEnd = (uint8_t)constrain(doc["nightEnd"].as<int>(), 0, 23);
  if (doc["nightBrightness"].is<int>()) c.nightBrightness = (uint8_t)constrain(doc["nightBrightness"].as<int>(), 0, 100);
  if (doc["screenFields"].is<int>()) c.screenFields = (uint8_t)constrain(doc["screenFields"].as<int>(), 0, 15);
  if (doc["progressStyle"].is<int>()) c.progressStyle = (uint8_t)constrain(doc["progressStyle"].as<int>(), 0, 2);
  if (doc["ledFinish"].is<int>()) c.ledFinish = (uint8_t)constrain(doc["ledFinish"].as<int>(), 0, 3);
  if (doc["ledError"].is<int>()) c.ledError = (uint8_t)constrain(doc["ledError"].as<int>(), 0, 3);
  if (doc["buzzerOn"].is<bool>()) c.buzzerOn = doc["buzzerOn"].as<bool>();

  setConfig(c);

  uint8_t eff = c.brightness;
  bool nightActive = false;
  calcEffectiveBrightness(c, eff, nightActive);
  char msg[160];
  if (nightActive) {
    snprintf(msg, sizeof(msg), "已保存；当前处于夜间时段（%02u:00 ~ %02u:00），屏幕实际使用夜间亮度 %u%%（调「白天亮度」此时不生效，要立即改变请调「夜间亮度」）",
             c.nightStart, c.nightEnd, (unsigned)c.nightBrightness);
  } else {
    snprintf(msg, sizeof(msg), "屏幕设置已保存并立即生效（当前实际亮度 %u%%）", (unsigned)eff);
  }
  JsonDocument res;
  res["ok"] = true;
  res["message"] = msg;
  res["effectiveBrightness"] = eff;
  res["nightActive"] = nightActive;
  sendJson(200, res);
  Serial.printf("[显示] 屏幕设置已更新：白天亮度=%u%% 夜间亮度=%u%%（%02u:00~%02u:00）实际生效=%u%%%s\n",
                (unsigned)c.brightness, (unsigned)c.nightBrightness, c.nightStart, c.nightEnd, (unsigned)eff,
                nightActive ? "（夜间模式生效中，调白天亮度无效）" : "");
}

// ---------------- POST /api/io（IO 接口设置：按钮 / 指示灯 / 蜂鸣器，立即生效） ----------------

void handleIo() {
  if (!server.hasArg("plain")) {
    sendError(400, "缺少请求内容");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "JSON 格式错误");
    return;
  }
  AppConfig c = getConfig();

  if (doc["ioBtnPin"].is<int>()) c.ioBtnPin = (uint8_t)constrain(doc["ioBtnPin"].as<int>(), 0, MAX_GPIO_NUM);
  if (doc["ioLedPin"].is<int>()) c.ioLedPin = (uint8_t)constrain(doc["ioLedPin"].as<int>(), 0, MAX_GPIO_NUM);
  if (doc["ioBuzzerPin"].is<int>()) c.ioBuzzerPin = (uint8_t)constrain(doc["ioBuzzerPin"].as<int>(), 0, MAX_GPIO_NUM);
  if (doc["ledActiveLow"].is<int>()) c.ledActiveLow = doc["ledActiveLow"].as<int>() ? 1 : 0;
  if (doc["ledActiveLow"].is<bool>()) c.ledActiveLow = doc["ledActiveLow"].as<bool>() ? 1 : 0;
  if (doc["ledBrightness"].is<int>()) c.ledBrightness = (uint8_t)constrain(doc["ledBrightness"].as<int>(), 0, 100);
  if (doc["ledFinish"].is<int>()) c.ledFinish = (uint8_t)constrain(doc["ledFinish"].as<int>(), 0, 3);
  if (doc["ledError"].is<int>()) c.ledError = (uint8_t)constrain(doc["ledError"].as<int>(), 0, 3);
  if (doc["buzzerOn"].is<bool>()) c.buzzerOn = doc["buzzerOn"].as<bool>();
  if (doc["lcdBlPin"].is<int>()) c.lcdBlPin = (uint8_t)constrain(doc["lcdBlPin"].as<int>(), 0, MAX_GPIO_NUM);

  if (c.ioBtnPin == c.ioLedPin || c.ioBtnPin == c.ioBuzzerPin || c.ioLedPin == c.ioBuzzerPin) {
    sendError(400, "按钮 / 指示灯 / 蜂鸣器 不能使用同一个引脚");
    return;
  }
  if (c.lcdBlPin == c.ioBtnPin || c.lcdBlPin == c.ioLedPin || c.lcdBlPin == c.ioBuzzerPin) {
    sendError(400, "屏幕背光引脚不能与 按钮 / 指示灯 / 蜂鸣器 相同");
    return;
  }
  const int lcdPins[] = {PIN_LCD_MOSI, PIN_LCD_SCLK, PIN_LCD_CS, PIN_LCD_DC, PIN_LCD_RST};
  const char* names[] = {"按钮", "指示灯", "蜂鸣器"};
  uint8_t pins[] = {c.ioBtnPin, c.ioLedPin, c.ioBuzzerPin};
  for (int i = 0; i < 3; i++) {
    for (size_t j = 0; j < sizeof(lcdPins) / sizeof(lcdPins[0]); j++) {
      if (pins[i] == lcdPins[j]) {
        char msg[80];
        snprintf(msg, sizeof(msg), "%s 选用的 GPIO%d 已被屏幕占用，请换一个引脚", names[i], pins[i]);
        sendError(400, msg);
        return;
      }
    }
  }
  for (size_t j = 0; j < sizeof(lcdPins) / sizeof(lcdPins[0]); j++) {
    if (c.lcdBlPin == lcdPins[j]) {
      char msg[80];
      snprintf(msg, sizeof(msg), "屏幕背光引脚不能使用屏幕通信占用的 GPIO%d，请换一个引脚", c.lcdBlPin);
      sendError(400, msg);
      return;
    }
  }

  setConfig(c);
  JsonDocument res;
  res["ok"] = true;
  res["message"] = "IO 设置已保存并立即生效";
  sendJson(200, res);
  Serial.printf("[IO] 设置已更新：按钮=GPIO%u 指示灯=GPIO%u(%s, 亮度%d%%) 蜂鸣器=GPIO%u 背光=GPIO%u 完成灯=%u 错误灯=%u 蜂鸣=%d\n",
                c.ioBtnPin, c.ioLedPin, c.ledActiveLow ? "低电平点亮" : "高电平点亮", c.ledBrightness,
                c.ioBuzzerPin, c.lcdBlPin, c.ledFinish, c.ledError, c.buzzerOn ? 1 : 0);
}

// ---------------- POST /api/io/test（IO 测试：预览灯光状态 / 蜂鸣器提示音） ----------------

void handleIoTest() {
  if (!server.hasArg("plain")) {
    sendError(400, "缺少请求内容");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "JSON 格式错误");
    return;
  }

  // 灯光测试：{"led": 0~3, "brightness": 0~100, "durationMs": 500~10000}
  if (doc["led"].is<int>()) {
    int mode = constrain(doc["led"].as<int>(), 0, 3);
    int bri = doc["brightness"].is<int>() ? constrain(doc["brightness"].as<int>(), 0, 100)
                                          : (int)getConfig().ledBrightness;
    int durMs = doc["durationMs"].is<int>() ? constrain(doc["durationMs"].as<int>(), 500, 10000) : 4000;
    DisplayUI::previewLed((uint8_t)mode, (uint8_t)bri, (uint16_t)durMs);
    static const char* kModes[] = {"关闭", "常亮", "呼吸灯", "快闪"};
    char msg[96];
    snprintf(msg, sizeof(msg), "指示灯测试中：%s，亮度 %d%%，持续 %.1f 秒", kModes[mode], bri, durMs / 1000.0f);
    JsonDocument res;
    res["ok"] = true;
    res["message"] = msg;
    sendJson(200, res);
    Serial.printf("[IO] 测试指示灯：模式=%d(%s) 亮度=%d%% 时长=%dms\n", mode, kModes[mode], bri, durMs);
    return;
  }

  // 蜂鸣器测试：{"buzzer": "finish"（完成 3 声共 3 秒）| "error"（报错长响 3 秒）}
  if (doc["buzzer"].is<const char*>()) {
    const char* k = doc["buzzer"].as<const char*>();
    bool err = (k && strcmp(k, "error") == 0);
    DisplayUI::previewBeep(err ? 1 : 0);
    JsonDocument res;
    res["ok"] = true;
    res["message"] = err ? "蜂鸣器测试：报错提示音（长响 3 秒）" : "蜂鸣器测试：打印完成提示音（响 3 声，共 3 秒）";
    sendJson(200, res);
    Serial.printf("[IO] 测试蜂鸣器：%s\n", err ? "报错长响 3 秒" : "完成 3 声 3 秒");
    return;
  }

  sendError(400, "缺少测试参数：led 或 buzzer");
}

// ---------------- 云端凭据复用（账号 / 令牌只需登录一次） ----------------

bool sameText(const char* a, const char* b) {
  if (!a) a = "";
  if (!b) b = "";
  return strcasecmp(a, b) == 0;
}

struct SavedCloud {
  int slot = -1;
  String token, uid, account, password, region;
};

// 查找可复用的云端登录凭据（账号 / 令牌只需登录一次）：
// account 非空时只匹配同账号的账号绑定；为空时匹配任意已保存令牌（令牌 / 账号绑定）
// 先查已绑定槽位，再查独立持久化的云端凭据（解绑 / 清空槽位后仍然保留，可一直绑定新打印机）
SavedCloud findSavedCloud(int excludeSlot, char region, const char* account) {
  SavedCloud out;
  bool byAccount = (account && account[0] != '\0');
  if (byAccount) {
    // 先匹配同区域，再忽略区域匹配同账号
    for (int pass = 0; pass < 2; pass++) {
      for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
        if ((int)i == excludeSlot) continue;
        PrinterConfig c = getPrinterConfig(i);
        if (!c.bound || c.bindType != BIND_ACCOUNT || c.token[0] == '\0') continue;
        if (pass == 0 && c.region != region) continue;
        if (!sameText(c.account, account)) continue;
        out.slot = i;
        out.token = c.token;
        out.uid = c.uid;
        out.account = c.account;
        out.password = c.password;
        out.region = String(c.region);
        return out;
      }
    }
  } else {
    for (int pass = 0; pass < 2; pass++) {
      for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
        if ((int)i == excludeSlot) continue;
        PrinterConfig c = getPrinterConfig(i);
        if (!c.bound || c.bindType == BIND_LAN || c.token[0] == '\0') continue;
        if (pass == 0 && c.region != region) continue;
        out.slot = i;
        out.token = c.token;
        out.uid = c.uid;
        out.account = c.account;
        out.password = c.password;
        out.region = String(c.region);
        return out;
      }
    }
  }

  // 槽位里没有可用凭据：使用设备独立保存的云端登录凭据
  CloudCred cc;
  bool hit = false;
  if (byAccount) {
    hit = cloudStoreFindForAccount(account, cc) && cc.token[0] != '\0';
  } else {
    hit = cloudStoreFindAnyToken(region, cc);
  }
  if (hit) {
    out.slot = -1;
    out.token = cc.token;
    out.uid = cc.uid;
    out.account = cc.account;
    out.password = cc.password;
    out.region = String(cc.region);
  }
  return out;
}

// ---------------- POST /api/printer（绑定 / 编辑打印机） ----------------

void handlePrinterBind() {
  if (!server.hasArg("plain")) {
    sendError(400, "缺少请求内容");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "JSON 格式错误");
    return;
  }

  int slot = doc["slot"] | -1;
  if (slot < 0 || slot >= MAX_PRINTERS) {
    sendError(400, "槽位参数错误（应为 0~1）");
    return;
  }
  int type = doc["bindType"] | -1;
  if (type < 0 || type > BIND_ACCOUNT) {
    sendError(400, "绑定方式参数错误");
    return;
  }

  PrinterConfig pc = getPrinterConfig((uint8_t)slot);
  bool wasBound = pc.bound;
  uint8_t wasType = pc.bindType;
  char oldAccount[64];
  strlcpy(oldAccount, pc.account, sizeof(oldAccount));

  pc.bound = true;
  pc.bindType = (uint8_t)type;
  const char* reg = doc["region"] | "c";
  pc.region = (reg[0] == 'g' || reg[0] == 'G') ? 'g' : 'c';

  char nameBuf[32];
  nameBuf[0] = '\0';
  if (doc["name"].is<const char*>()) {
    strlcpy(nameBuf, doc["name"].as<const char*>(), sizeof(nameBuf));
    trimInPlace(nameBuf);
  }
  if (nameBuf[0] != '\0') {
    strlcpy(pc.name, nameBuf, sizeof(pc.name));
  } else if (!wasBound || wasType != (uint8_t)type) {
    snprintf(pc.name, sizeof(pc.name), "打印机 %d", slot + 1);
  }

  String err;
  bool reusedLogin = false;
  if (type == BIND_LAN) {
    auto copyField = [&](const char* key, char* dst, size_t dstSize) {
      if (!doc[key].is<const char*>()) return;
      const char* v = doc[key].as<const char*>();
      if (!v) v = "";
      strlcpy(dst, v, dstSize);
      trimInPlace(dst);
    };
    copyField("ip", pc.ip, sizeof(pc.ip));
    copyField("serial", pc.serial, sizeof(pc.serial));
    copyField("accessCode", pc.accessCode, sizeof(pc.accessCode));

    if (!isValidIp4(pc.ip)) {
      sendError(400, "打印机 IP 地址格式不正确");
      return;
    }
    if (pc.serial[0] == '\0') {
      sendError(400, "请填写打印机序列号");
      return;
    }
    if (pc.accessCode[0] == '\0') {
      sendError(400, "请填写局域网访问码");
      return;
    }
    pc.token[0] = '\0';
    pc.uid[0] = '\0';
    pc.account[0] = '\0';
    pc.password[0] = '\0';
  } else {
    if (doc["serial"].is<const char*>()) {
      strlcpy(pc.serial, doc["serial"].as<const char*>(), sizeof(pc.serial));
      trimInPlace(pc.serial);
    }
    pc.ip[0] = '\0';
    pc.accessCode[0] = '\0';

    if (type == BIND_TOKEN) {
      if (doc["token"].is<const char*>()) {
        const char* v = doc["token"].as<const char*>();
        if (v && v[0] != '\0') {
          if (strlen(v) >= sizeof(pc.token)) {
            sendError(400, "访问令牌过长（超过 767 字符）");
            return;
          }
          strlcpy(pc.token, v, sizeof(pc.token));
          trimInPlace(pc.token);
        }
      }
      const char* rawUid = doc["uid"] | "";
      if (rawUid[0] != '\0') normalizeUid(pc.uid, sizeof(pc.uid), rawUid);
      pc.account[0] = '\0';
      pc.password[0] = '\0';

      if (pc.token[0] == '\0') {
        // 令牌留空：新绑定槽位时复用已保存的登录令牌（只需登录一次；编辑本槽位时沿用已有令牌）
        SavedCloud sc = findSavedCloud(slot, pc.region, nullptr);
        if (sc.token.length() > 0 && sc.token.length() < sizeof(pc.token)) {
          strlcpy(pc.token, sc.token.c_str(), sizeof(pc.token));
          if (pc.uid[0] == '\0') strlcpy(pc.uid, sc.uid.c_str(), sizeof(pc.uid));
          if (sc.region.length() && (sc.region[0] == 'g' || sc.region[0] == 'c')) pc.region = sc.region[0];
          reusedLogin = true;
        }
      }
      if (pc.token[0] == '\0') {
        sendError(400, "请填写访问令牌（Access Token）");
        return;
      }
      if (pc.uid[0] == '\0') {
        String uid;
        if (!BambuCloud::resolveUid(pc.region, pc.token, uid, err)) {
          sendError(400, String("解析令牌失败：") + err + "；也可在「云端用户名 UID」中手动填写");
          return;
        }
        strlcpy(pc.uid, uid.c_str(), sizeof(pc.uid));
      }
      if (pc.serial[0] == '\0') {
        JsonDocument devs;
        String lerr;
        if (!BambuCloud::listDevices(pc.region, pc.token, devs, lerr) || devs.as<JsonArray>().size() == 0) {
          String m = String("未填写序列号，且无法获取账号下的打印机：") +
                     (lerr.length() ? lerr : String("账号下没有已绑定打印机"));
          sendError(400, m);
          return;
        }
        JsonObject d0 = devs.as<JsonArray>()[0].as<JsonObject>();
        strlcpy(pc.serial, d0["id"] | "", sizeof(pc.serial));
        if (nameBuf[0] == '\0' && !wasBound) {
          const char* dn = d0["name"] | "";
          if (dn[0] != '\0') {
            strlcpy(pc.name, dn, sizeof(pc.name));
            trimInPlace(pc.name);
          }
        }
      }
    } else {  // BIND_ACCOUNT
      if (doc["account"].is<const char*>()) {
        const char* v = doc["account"].as<const char*>();
        if (v && v[0] != '\0') {
          strlcpy(pc.account, v, sizeof(pc.account));
          trimInPlace(pc.account);
        }
      }
      bool sameAcct = sameText(oldAccount, pc.account);
      if (wasBound && wasType == BIND_ACCOUNT && !sameAcct) {
        // 改绑其他账号：不沿用旧账号的密码 / 令牌
        pc.password[0] = '\0';
        pc.token[0] = '\0';
        pc.uid[0] = '\0';
      }
      if (doc["password"].is<const char*>()) {
        const char* v = doc["password"].as<const char*>();
        if (v && v[0] != '\0') {
          if (strlen(v) >= sizeof(pc.password)) {
            sendError(400, "账号密码过长");
            return;
          }
          strlcpy(pc.password, v, sizeof(pc.password));
        }
      }
      // 未填账号：沿用设备已保存的账号凭据（账号只需登录一次）
      if (pc.account[0] == '\0') {
        CloudCred ac;
        if (cloudStoreAnyAccount(ac)) {
          strlcpy(pc.account, ac.account, sizeof(pc.account));
          if (!doc["region"].is<const char*>()) pc.region = ac.region;
          if (pc.password[0] == '\0') strlcpy(pc.password, ac.password, sizeof(pc.password));
        }
      }
      if (pc.account[0] == '\0') {
        sendError(400, "请填写 Bambu 账号（邮箱）");
        return;
      }
      // 账号已填写但未填密码：沿用设备已保存的同账号密码（令牌失效时可自动重新登录）
      if (pc.password[0] == '\0') {
        CloudCred ac;
        if (cloudStoreFindForAccount(pc.account, ac) && ac.password[0] != '\0') {
          strlcpy(pc.password, ac.password, sizeof(pc.password));
        }
      }

      String token, uid;
      const char* docTok = doc["token"] | "";
      const char* docUid = doc["uid"] | "";
      if (docTok[0] != '\0') {
        // 已通过「保存 / 验证码登录」拿到的新令牌，直接使用
        token = docTok;
        token.trim();
        if (docUid[0] != '\0') {
          normalizeUid(pc.uid, sizeof(pc.uid), docUid);
          uid = pc.uid;
        }
      } else if (pc.token[0] != '\0' && wasBound) {
        // 编辑已绑定槽位（同账号）：沿用已保存令牌，无需重新登录
        token = pc.token;
        uid = pc.uid;
        reusedLogin = true;
      } else {
        // 新绑定其他槽位：复用已保存的同账号登录令牌（账号只需登录一次）
        SavedCloud sc = findSavedCloud(slot, pc.region, pc.account);
        if (sc.token.length() > 0) {
          token = sc.token;
          uid = sc.uid;
          if (pc.password[0] == '\0' && sc.password.length()) {
            strlcpy(pc.password, sc.password.c_str(), sizeof(pc.password));
          }
          if (sc.region.length() && (sc.region[0] == 'g' || sc.region[0] == 'c')) pc.region = sc.region[0];
          reusedLogin = true;
        }
      }
      if (token.length() == 0) {
        if (pc.password[0] == '\0') {
          sendError(400, "该账号尚未登录：请填写账号密码并点击「保存」，输入验证码完成首次登录");
          return;
        }
        int lr = BambuCloud::loginStart(pc.region, pc.account, pc.password, token, err);
        if (lr == BambuCloud::LOGIN_NEED_CODE) {
          sendError(400, "该账号首次登录需要验证码：请先点击「保存」，输入收到的验证码登录后再保存绑定");
          return;
        }
        if (lr != BambuCloud::LOGIN_OK) {
          sendError(400, err);
          return;
        }
      }
      if (uid.length() == 0) {
        if (!BambuCloud::resolveUid(pc.region, token.c_str(), uid, err)) {
          sendError(400, String("获取用户 UID 失败：") + err);
          return;
        }
        strlcpy(pc.uid, uid.c_str(), sizeof(pc.uid));
      }
      if (token.length() >= sizeof(pc.token)) {
        sendError(400, "云端返回的令牌过长，无法保存");
        return;
      }
      strlcpy(pc.token, token.c_str(), sizeof(pc.token));

      if (pc.serial[0] == '\0') {
        JsonDocument devs;
        String lerr;
        if (!BambuCloud::listDevices(pc.region, pc.token, devs, lerr) || devs.as<JsonArray>().size() == 0) {
          String m = String("未填写序列号且无法获取账号下的打印机：") +
                     (lerr.length() ? lerr : String("账号下没有已绑定打印机"));
          sendError(400, m);
          return;
        }
        JsonObject d0 = devs.as<JsonArray>()[0].as<JsonObject>();
        strlcpy(pc.serial, d0["id"] | "", sizeof(pc.serial));
        if (nameBuf[0] == '\0' && !wasBound) {
          const char* dn = d0["name"] | "";
          if (dn[0] != '\0') {
            strlcpy(pc.name, dn, sizeof(pc.name));
            trimInPlace(pc.name);
          }
        }
      }
    }

    if (pc.serial[0] == '\0') {
      sendError(400, "请填写打印机序列号");
      return;
    }
  }

  int dup = findPrinterBySerial(pc.serial, (uint8_t)slot);
  if (dup >= 0) {
    sendError(400, String("该打印机序列号已绑定在槽位 ") + (dup + 1) + "，请勿重复绑定");
    return;
  }

  setPrinterConfig((uint8_t)slot, pc);

  // 云端登录凭据独立持久化：解绑 / 重新绑定其他打印机后仍可继续使用，无需再次登录或输入令牌
  char regBuf[2] = {pc.region, '\0'};
  if (pc.bindType == BIND_TOKEN) {
    cloudStoreSave(BIND_TOKEN, regBuf, pc.token, pc.uid, "", "");
  } else if (pc.bindType == BIND_ACCOUNT) {
    cloudStoreSave(BIND_ACCOUNT, regBuf, pc.token, pc.uid, pc.account, pc.password);
  }

  AppConfig app = getConfig();
  if (!isPrinterBound(app.activePrinter)) {
    app.activePrinter = (uint8_t)slot;
    setConfig(app);
  }

  String msg = String("绑定成功：") + pc.name + "（" + bindTypeName(pc.bindType) + "），正在连接打印机...";
  JsonDocument res;
  res["ok"] = true;
  res["message"] = msg;
  res["slot"] = slot;
  res["serial"] = pc.serial;
  res["reusedLogin"] = reusedLogin;
  sendJson(200, res);
  Serial.printf("[绑定] 槽位 %d 已保存：方式=%s 序列号=%s（%s）\n", slot + 1, bindTypeName(pc.bindType), pc.serial,
                reusedLogin ? "复用已保存的登录凭据" : "新登录");
}

// ---------------- POST /api/printer/unbind | active | reconnect | relogin ----------------

void handlePrinterUnbind() {
  JsonDocument doc;
  if (!server.hasArg("plain") || deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "请求格式错误");
    return;
  }
  int slot = doc["slot"] | -1;
  if (slot < 0 || slot >= MAX_PRINTERS) {
    sendError(400, "槽位参数错误");
    return;
  }
  clearPrinterConfig((uint8_t)slot);

  AppConfig app = getConfig();
  if (app.activePrinter == (uint8_t)slot) {
    int first = firstBoundPrinter();
    app.activePrinter = (first >= 0) ? (uint8_t)first : 0;
    setConfig(app);
  }
  Serial.printf("[绑定] 槽位 %d 已解绑\n", slot + 1);
  JsonDocument res;
  res["ok"] = true;
  sendJson(200, res);
}

void handlePrinterActive() {
  JsonDocument doc;
  if (!server.hasArg("plain") || deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "请求格式错误");
    return;
  }
  int slot = doc["slot"] | -1;
  if (slot < 0 || slot >= MAX_PRINTERS) {
    sendError(400, "槽位参数错误");
    return;
  }
  if (!isPrinterBound((uint8_t)slot)) {
    sendError(400, "该槽位尚未绑定打印机");
    return;
  }
  AppConfig app = getConfig();
  app.activePrinter = (uint8_t)slot;
  setConfig(app);
  JsonDocument res;
  res["ok"] = true;
  sendJson(200, res);
}

void handlePrinterReconnect() {
  JsonDocument doc;
  if (!server.hasArg("plain") || deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "请求格式错误");
    return;
  }
  int slot = doc["slot"] | -1;
  if (slot < 0 || slot >= MAX_PRINTERS) {
    sendError(400, "槽位参数错误");
    return;
  }
  BambuMqtt::requestReconnect((uint8_t)slot);
  JsonDocument res;
  res["ok"] = true;
  sendJson(200, res);
}

void handlePrinterRelogin() {
  JsonDocument doc;
  if (!server.hasArg("plain") || deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "请求格式错误");
    return;
  }
  int slot = doc["slot"] | -1;
  if (slot < 0 || slot >= MAX_PRINTERS) {
    sendError(400, "槽位参数错误");
    return;
  }
  PrinterConfig pc = getPrinterConfig((uint8_t)slot);
  if (!pc.bound || pc.bindType != BIND_ACCOUNT) {
    sendError(400, "仅「账号」绑定的打印机支持重新登录");
    return;
  }
  if (pc.account[0] == '\0' || pc.password[0] == '\0') {
    sendError(400, "未保存账号或密码，请点击「编辑」重新填写");
    return;
  }

  String err, token, uid;
  if (!BambuCloud::login(pc.region, pc.account, pc.password, token, err)) {
    sendError(400, err);
    return;
  }
  if (!BambuCloud::resolveUid(pc.region, token.c_str(), uid, err)) {
    sendError(400, String("获取用户 UID 失败：") + err);
    return;
  }
  if (token.length() >= sizeof(pc.token)) {
    sendError(400, "云端返回的令牌过长，无法保存");
    return;
  }
  strlcpy(pc.token, token.c_str(), sizeof(pc.token));
  strlcpy(pc.uid, uid.c_str(), sizeof(pc.uid));
  setPrinterConfig((uint8_t)slot, pc);
  char regBuf[2] = {pc.region, '\0'};
  cloudStoreSave(BIND_ACCOUNT, regBuf, pc.token, pc.uid, pc.account, pc.password);

  JsonDocument res;
  res["ok"] = true;
  res["message"] = "重新登录成功，令牌已更新，正在重新连接打印机...";
  sendJson(200, res);
  Serial.printf("[绑定] 槽位 %d 重新登录成功\n", slot + 1);
}

// ---------------- POST /api/cloud/devices（账号/令牌获取打印机列表） ----------------

void handleCloudDevices() {
  JsonDocument doc;
  if (!server.hasArg("plain") || deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "请求格式错误");
    return;
  }
  const char* reg = doc["region"] | "c";
  char region = (reg[0] == 'g' || reg[0] == 'G') ? 'g' : 'c';
  int slot = doc["slot"] | -1;

  String acc = doc["account"] | "";
  acc.trim();
  String pwd = doc["password"] | "";
  bool hasDocToken = doc["token"].is<const char*>() && doc["token"].as<const char*>()[0] != '\0';
  bool hasDocRegion = doc["region"].is<const char*>();

  // 未填写账号且未提供令牌：沿用设备已保存的账号凭据（账号 / 密码登录一次后可直接查找）
  if (acc.length() == 0 && !hasDocToken) {
    CloudCred ac;
    if (cloudStoreAnyAccount(ac)) {
      acc = ac.account;
      if (!hasDocRegion && (ac.region == 'c' || ac.region == 'g')) region = ac.region;
      if (pwd.length() == 0) pwd = ac.password;
    }
  }

  // 未填写账号但指定了已保存的账号槽位：沿用该槽位的账号 / 区域 / 密码
  if (acc.length() == 0 && slot >= 0 && slot < MAX_PRINTERS) {
    PrinterConfig pc = getPrinterConfig((uint8_t)slot);
    if (pc.bound && pc.bindType == BIND_ACCOUNT) {
      acc = pc.account;
      if (!hasDocRegion) region = pc.region;
      if (pwd.length() == 0) pwd = pc.password;
    }
  }

  // 账号已填写但密码留空：沿用设备已保存的同账号密码（避免重复输入，也便于令牌失效时自动换新）
  if (pwd.length() == 0 && acc.length() > 0) {
    CloudCred ac;
    if (cloudStoreFindForAccount(acc.c_str(), ac) && ac.password[0] != '\0') pwd = ac.password;
  }

  String token, err;
  bool reused = false;
  bool tokenRenewed = false;
  if (hasDocToken) {
    token = doc["token"].as<const char*>();
    token.trim();
  } else {
    // 复用已保存的登录令牌（账号 / 令牌只需登录一次）：有账号时匹配同账号，没有账号时取已保存令牌
    SavedCloud sc = findSavedCloud(-1, region, acc.length() ? acc.c_str() : nullptr);
    if (sc.token.length() > 0) {
      token = sc.token;
      if (acc.length() == 0 && sc.account.length()) acc = sc.account;
      if (!hasDocRegion && sc.region.length() && (sc.region[0] == 'g' || sc.region[0] == 'c')) region = sc.region[0];
      if (pwd.length() == 0 && sc.password.length()) pwd = sc.password;
      reused = true;
    } else {
      if (acc.length() == 0) {
        sendError(400, "请填写访问令牌；账号方式请填写 Bambu 账号（首次登录需先点击「保存」并输入验证码）");
        return;
      }
      if (pwd.length() == 0) {
        sendError(400, "该账号尚未登录：请填写账号密码并点击「保存」，输入验证码完成首次登录");
        return;
      }
      int lr = BambuCloud::loginStart(region, acc.c_str(), pwd.c_str(), token, err);
      if (lr == BambuCloud::LOGIN_NEED_CODE) {
        sendError(400, "已保存的登录令牌不存在或已失效：请点击「保存」，输入验证码完成一次登录后再查找打印机（之后一直复用）");
        return;
      }
      if (lr != BambuCloud::LOGIN_OK) {
        sendError(400, err);
        return;
      }
      tokenRenewed = true;
    }
  }

  JsonDocument devs;
  bool okDev = BambuCloud::listDevices(region, token.c_str(), devs, err);
  if (!okDev && reused && acc.length() && pwd.length()) {
    // 已保存的令牌可能已过期：用账号密码自动换新令牌再试一次
    String nt;
    int lr = BambuCloud::loginStart(region, acc.c_str(), pwd.c_str(), nt, err);
    if (lr == BambuCloud::LOGIN_OK) {
      token = nt;
      reused = false;
      tokenRenewed = true;
      okDev = BambuCloud::listDevices(region, token.c_str(), devs, err);
    } else if (lr == BambuCloud::LOGIN_NEED_CODE) {
      sendError(400, "已保存的登录令牌已过期，该账号需要验证码：请点击「保存」并输入验证码完成一次登录后重试");
      return;
    }
  }
  if (!okDev) {
    sendError(400, err);
    return;
  }

  String uid, uerr;
  bool hasUid = BambuCloud::resolveUid(region, token.c_str(), uid, uerr);

  // 持久化登录凭据：令牌只需输入一次 / 账号只需登录一次，之后绑定新打印机直接复用，解绑也不丢失
  char regBuf[2] = {region, '\0'};
  if (hasDocToken) {
    cloudStoreSave(BIND_TOKEN, regBuf, token.c_str(), hasUid ? uid.c_str() : "", "", "");
  } else if (acc.length() && pwd.length() && (!reused || tokenRenewed)) {
    cloudStoreSave(BIND_ACCOUNT, regBuf, token.c_str(), hasUid ? uid.c_str() : "", acc.c_str(), pwd.c_str());
  }

  JsonDocument res;
  res["ok"] = true;
  res["devices"] = devs.as<JsonArray>();
  if (hasUid) res["uid"] = uid;
  res["region"] = String(region);
  res["reusedLogin"] = reused;
  sendJson(200, res);
  Serial.printf("[云端] 获取设备列表：%u 台（%s）\n", (unsigned)devs.as<JsonArray>().size(),
                reused ? "复用已保存的登录令牌" : "新登录");
}

// ---------------- POST /api/cloud/login（账号密码登录第一步） ----------------

void handleCloudLogin() {
  JsonDocument doc;
  if (!server.hasArg("plain") || deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "请求格式错误");
    return;
  }
  const char* reg = doc["region"] | "c";
  char region = (reg[0] == 'g' || reg[0] == 'G') ? 'g' : 'c';
  int slot = doc["slot"] | -1;

  String account = doc["account"] | "";
  String password = doc["password"] | "";
  account.trim();
  // 账号留空：沿用设备已保存的账号与密码（账号只需登录一次）
  if (account.length() == 0) {
    CloudCred ac;
    if (cloudStoreAnyAccount(ac)) {
      account = ac.account;
      if (!doc["region"].is<const char*>() && (ac.region == 'c' || ac.region == 'g')) region = ac.region;
      if (password.length() == 0) password = ac.password;
    }
  }
  if (slot >= 0 && slot < MAX_PRINTERS) {
    PrinterConfig pc = getPrinterConfig((uint8_t)slot);
    if (pc.bound && pc.bindType == BIND_ACCOUNT) {
      if (account.length() == 0) { account = pc.account; region = pc.region; }
      if (password.length() == 0) password = pc.password;
    }
  }
  if (password.length() == 0 && account.length() > 0) {
    // 密码留空：优先沿用设备保存的账号凭据，其次其他已保存同账号槽位的密码，避免重复输入
    CloudCred ac;
    if (cloudStoreFindForAccount(account.c_str(), ac) && ac.password[0] != '\0') {
      password = ac.password;
    }
    if (password.length() == 0) {
      for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
        PrinterConfig c = getPrinterConfig(i);
        if (c.bound && c.bindType == BIND_ACCOUNT && c.password[0] != '\0' && sameText(c.account, account.c_str())) {
          password = c.password;
          break;
        }
      }
    }
  }
  if (account.length() == 0 || password.length() == 0) {
    sendError(400, "请填写 Bambu 账号和密码");
    return;
  }

  String token, err;
  char regBuf[2] = {region, '\0'};
  int lr = BambuCloud::loginStart(region, account.c_str(), password.c_str(), token, err);
  if (lr == BambuCloud::LOGIN_NEED_CODE) {
    // 先记住账号密码，验证码登录成功后补齐令牌
    cloudStoreSave(BIND_ACCOUNT, regBuf, "", "", account.c_str(), password.c_str());
    JsonDocument res;
    res["ok"] = true;
    res["needCode"] = true;
    res["account"] = account;
    res["message"] = "验证码已发送至账号邮箱/手机，请输入验证码完成登录";
    sendJson(200, res);
    return;
  }
  if (lr != BambuCloud::LOGIN_OK) {
    sendError(400, err);
    return;
  }
  String uid, uerr;
  bool hasUid = BambuCloud::resolveUid(region, token.c_str(), uid, uerr);

  // 登录成功即持久化账号 / 密码 / 令牌：之后绑定打印机无需再次输入账号或密码
  cloudStoreSave(BIND_ACCOUNT, regBuf, token.c_str(), hasUid ? uid.c_str() : "", account.c_str(), password.c_str());

  JsonDocument res;
  res["ok"] = true;
  res["needCode"] = false;
  res["token"] = token;
  res["uid"] = hasUid ? uid : String("");
  res["message"] = "登录成功，请点击「查找账号下的打印机」选择打印机";
  sendJson(200, res);
  Serial.println("[云端] 账号密码登录成功（凭据已保存）");
}

// ---------------- POST /api/cloud/code（验证码登录第二步） ----------------

void handleCloudCode() {
  JsonDocument doc;
  if (!server.hasArg("plain") || deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "请求格式错误");
    return;
  }
  const char* reg = doc["region"] | "c";
  char region = (reg[0] == 'g' || reg[0] == 'G') ? 'g' : 'c';
  int slot = doc["slot"] | -1;

  String account = doc["account"] | "";
  account.trim();
  String code = doc["code"] | "";
  code.trim();
  if (slot >= 0 && slot < MAX_PRINTERS) {
    PrinterConfig pc = getPrinterConfig((uint8_t)slot);
    if (pc.bound && pc.bindType == BIND_ACCOUNT && account.length() == 0) {
      account = pc.account;
      region = pc.region;
    }
  }
  if (account.length() == 0) { sendError(400, "缺少账号"); return; }
  if (code.length() == 0) { sendError(400, "请输入验证码"); return; }

  String token, err;
  if (!BambuCloud::loginWithCode(region, account.c_str(), code.c_str(), token, err)) {
    sendError(400, err);
    return;
  }
  String uid, uerr;
  bool hasUid = BambuCloud::resolveUid(region, token.c_str(), uid, uerr);

  // 验证码登录成功：持久化账号 / 密码（此前登录第一步已暂存）/ 令牌
  CloudCred ac;
  String pwd;
  if (cloudStoreFindForAccount(account.c_str(), ac) && ac.password[0] != '\0') pwd = ac.password;
  char regBuf[2] = {region, '\0'};
  cloudStoreSave(BIND_ACCOUNT, regBuf, token.c_str(), hasUid ? uid.c_str() : "", account.c_str(), pwd.c_str());

  JsonDocument res;
  res["ok"] = true;
  res["token"] = token;
  res["uid"] = hasUid ? uid : String("");
  res["message"] = "登录成功，请点击「查找账号下的打印机」选择打印机";
  sendJson(200, res);
  Serial.println("[云端] 验证码登录成功（凭据已保存）");
}

// ---------------- GET /api/lan/scan（局域网 SSDP 扫描打印机） ----------------

void handleLanScan() {
  LanDiscovery::Device* devs = (LanDiscovery::Device*)calloc(LanDiscovery::MAX_DEVICES, sizeof(LanDiscovery::Device));
  if (!devs) {
    sendError(500, "内存不足");
    return;
  }
  size_t n = LanDiscovery::scan(devs, LanDiscovery::MAX_DEVICES, 5500);

  JsonDocument res;
  res["ok"] = true;
  JsonArray arr = res["devices"].to<JsonArray>();
  for (size_t i = 0; i < n; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["ip"] = devs[i].ip;
    o["serial"] = devs[i].serial;
    o["model"] = devs[i].model;
    o["name"] = devs[i].name;
    o["mode"] = devs[i].mode;
    o["bind"] = devs[i].bind;
  }
  free(devs);
  sendJson(200, res);
  Serial.printf("[扫描] 局域网发现 %u 台打印机\n", (unsigned)n);
}

// ---------------- POST /api/control ----------------

void handleControl() {
  JsonDocument doc;
  if (!server.hasArg("plain") || deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "请求格式错误");
    return;
  }
  int slot = doc["slot"] | 0;
  if (slot < 0 || slot >= MAX_PRINTERS) {
    sendError(400, "槽位参数错误");
    return;
  }
  const char* action = doc["action"] | "";
  int value = doc["value"] | 0;
  if (action[0] == '\0') {
    sendError(400, "缺少 action 参数");
    return;
  }
  if (!isPrinterBound((uint8_t)slot)) {
    sendError(400, "该槽位尚未绑定打印机");
    return;
  }

  bool ok = BambuMqtt::sendAction((uint8_t)slot, String(action), value);
  JsonDocument res;
  res["ok"] = ok;
  if (!ok) {
    res["error"] = "打印机未连接或指令发送失败，请检查绑定配置与网络";
    sendJson(503, res);
    return;
  }
  sendJson(200, res);
}

// ---------------- OTA：本地上传 /api/ota ----------------

void handleOtaUploadDone() {
  JsonDocument res;
  if (g_otaUploadOk) {
    res["ok"] = true;
    res["message"] = "固件写入成功，设备即将重启";
    sendJson(200, res);
    Serial.println("[OTA] 固件更新成功，即将重启");
    scheduleReboot(1500);
  } else {
    String err = g_otaUploadErr.length() ? g_otaUploadErr : String("固件写入失败");
    res["ok"] = false;
    res["error"] = err;
    sendJson(400, res);
    Serial.printf("[OTA] 固件更新失败: %s\n", err.c_str());
    BambuMqtt::resumeAfterOta();
  }
}

void handleOtaUploadData() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    g_otaUploadOk = false;
    g_otaBegun = false;
    g_otaUploadErr = "";
    Serial.printf("[OTA] 开始接收固件: %s\n", up.filename.c_str());
    BambuMqtt::suspendForOta();
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      g_otaUploadErr = String("无法开始固件更新：") + Update.errorString();
    } else {
      g_otaBegun = true;
    }
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (g_otaBegun && g_otaUploadErr.length() == 0) {
      if (Update.write(up.buf, up.currentSize) != up.currentSize) {
        g_otaUploadErr = String("写入固件失败：") + Update.errorString();
        Update.abort();
        g_otaBegun = false;
      }
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (g_otaBegun && g_otaUploadErr.length() == 0) {
      if (Update.end(true)) {
        g_otaUploadOk = true;
        Serial.printf("[OTA] 固件接收完成，共 %u 字节\n", (unsigned)up.totalSize);
      } else {
        g_otaUploadErr = String("固件校验失败：") + Update.errorString();
      }
    }
    g_otaBegun = false;
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (g_otaBegun) {
      Update.abort();
      g_otaBegun = false;
    }
    if (g_otaUploadErr.length() == 0) g_otaUploadErr = "上传被中断";
    Serial.println("[OTA] 上传被中断");
  }
}

// ---------------- OTA：在线更新 /api/ota/url ----------------

void otaUrlTask(void* arg) {
  String* pUrl = (String*)arg;
  String url = *pUrl;
  delete pUrl;

  WiFiClientSecure tls;
  WiFiClient plain;
  HTTPClient http;
  http.setTimeout(12000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  bool isHttps = url.startsWith("https://");
  bool begunHttp = false;
  if (isHttps) {
    tls.setInsecure();
    tls.setHandshakeTimeout(8000);
    begunHttp = http.begin(tls, url);
  } else {
    begunHttp = http.begin(plain, url);
  }
  if (!begunHttp) {
    strlcpy(g_otaUrl.msg, "无法解析固件地址", sizeof(g_otaUrl.msg));
    g_otaUrl.failed = true;
    g_otaUrl.running = false;
    BambuMqtt::resumeAfterOta();
    vTaskDelete(nullptr);
    return;
  }

  int code = http.GET();
  if (code != 200) {
    char m[80];
    snprintf(m, sizeof(m), "下载失败：HTTP %d", code);
    http.end();
    strlcpy(g_otaUrl.msg, m, sizeof(g_otaUrl.msg));
    g_otaUrl.failed = true;
    g_otaUrl.running = false;
    BambuMqtt::resumeAfterOta();
    vTaskDelete(nullptr);
    return;
  }

  int total = http.getSize();
  if (total > 3 * 1024 * 1024) {
    http.end();
    strlcpy(g_otaUrl.msg, "固件文件过大", sizeof(g_otaUrl.msg));
    g_otaUrl.failed = true;
    g_otaUrl.running = false;
    BambuMqtt::resumeAfterOta();
    vTaskDelete(nullptr);
    return;
  }
  if (!Update.begin(total > 0 ? (size_t)total : UPDATE_SIZE_UNKNOWN)) {
    String m = String("无法开始固件更新：") + Update.errorString();
    http.end();
    strlcpy(g_otaUrl.msg, m.c_str(), sizeof(g_otaUrl.msg));
    g_otaUrl.failed = true;
    g_otaUrl.running = false;
    BambuMqtt::resumeAfterOta();
    vTaskDelete(nullptr);
    return;
  }

  WiFiClient* stream = http.getStreamPtr();
  uint8_t buf[2048];
  int written = 0;
  uint32_t lastData = millis();
  bool failed = false;
  char failMsg[96];
  failMsg[0] = '\0';
  strlcpy(g_otaUrl.msg, "正在下载固件...", sizeof(g_otaUrl.msg));
  g_otaUrl.progress = 0;

  while (http.connected() || (stream && stream->available() > 0)) {
    size_t avail = stream ? stream->available() : 0;
    if (avail == 0) {
      if ((uint32_t)(millis() - lastData) > 20000UL) {
        strlcpy(failMsg, "下载超时", sizeof(failMsg));
        failed = true;
        break;
      }
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }
    size_t want = avail > sizeof(buf) ? sizeof(buf) : avail;
    int n = stream->read(buf, want);
    if (n > 0) {
      if (Update.write(buf, (size_t)n) != (size_t)n) {
        snprintf(failMsg, sizeof(failMsg), "写入固件失败：%s", Update.errorString());
        failed = true;
        break;
      }
      written += n;
      lastData = millis();
      if (total > 0) {
        int pct = (int)((int64_t)written * 100 / total);
        if (pct > 99) pct = 99;
        g_otaUrl.progress = pct;
      }
    } else if (n < 0) {
      strlcpy(failMsg, "读取固件数据失败", sizeof(failMsg));
      failed = true;
      break;
    }
  }
  http.end();

  if (!failed && total > 0 && written < total) {
    strlcpy(failMsg, "下载不完整（连接中断）", sizeof(failMsg));
    failed = true;
  }
  if (!failed) {
    if (!Update.end(true)) {
      snprintf(failMsg, sizeof(failMsg), "固件校验失败：%s", Update.errorString());
      failed = true;
    }
  }

  if (failed) {
    Update.abort();
    strlcpy(g_otaUrl.msg, failMsg[0] ? failMsg : "固件更新失败", sizeof(g_otaUrl.msg));
    g_otaUrl.failed = true;
    g_otaUrl.running = false;
    BambuMqtt::resumeAfterOta();
    vTaskDelete(nullptr);
    return;
  }

  g_otaUrl.progress = 100;
  g_otaUrl.done = true;
  strlcpy(g_otaUrl.msg, "更新成功，设备正在重启...", sizeof(g_otaUrl.msg));
  Serial.printf("[OTA] 在线更新成功，共 %d 字节，即将重启\n", written);
  vTaskDelay(pdMS_TO_TICKS(1800));
  ESP.restart();
  vTaskDelete(nullptr);
}

void handleOtaUrl() {
  JsonDocument doc;
  if (!server.hasArg("plain") || deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "请求格式错误");
    return;
  }
  const char* url = doc["url"] | "";
  if (strlen(url) == 0 || (strncmp(url, "http://", 7) != 0 && strncmp(url, "https://", 8) != 0)) {
    sendError(400, "固件地址需以 http:// 或 https:// 开头");
    return;
  }
  if (strlen(url) > 255) {
    sendError(400, "固件地址过长（最多 255 字符）");
    return;
  }
  if (g_otaUrl.running) {
    sendError(409, "已有在线更新任务正在进行");
    return;
  }

  g_otaUrl.done = false;
  g_otaUrl.failed = false;
  g_otaUrl.progress = 0;
  g_otaUrl.running = true;
  strlcpy(g_otaUrl.msg, "准备下载...", sizeof(g_otaUrl.msg));

  BambuMqtt::suspendForOta();

  String* pUrl = new String(url);
  if (!pUrl) {
    g_otaUrl.running = false;
    g_otaUrl.failed = true;
    strlcpy(g_otaUrl.msg, "内存不足", sizeof(g_otaUrl.msg));
    BambuMqtt::resumeAfterOta();
    sendError(500, "内存不足，无法开始在线更新");
    return;
  }
  BaseType_t ok = xTaskCreate(otaUrlTask, "ota_url", 14336, pUrl, 2, nullptr);
  if (ok != pdPASS) {
    delete pUrl;
    g_otaUrl.running = false;
    g_otaUrl.failed = true;
    strlcpy(g_otaUrl.msg, "创建更新任务失败（内存不足）", sizeof(g_otaUrl.msg));
    BambuMqtt::resumeAfterOta();
    sendError(500, "创建更新任务失败（内存不足）");
    return;
  }

  JsonDocument res;
  res["ok"] = true;
  res["started"] = true;
  sendJson(200, res);
}

void handleOtaProgress() {
  JsonDocument res;
  res["running"] = (bool)g_otaUrl.running;
  res["done"] = (bool)g_otaUrl.done;
  res["failed"] = (bool)g_otaUrl.failed;
  res["progress"] = (int)g_otaUrl.progress;
  res["msg"] = g_otaUrl.msg;
  sendJson(200, res);
}

// ---------------- 自动检测升级：/api/ota/check | /api/ota/upgrade | /api/ota/auto ----------------

void handleOtaCheck() {
  if (OtaUpdate::isBusy()) {
    sendError(409, "正在检查或升级中，请稍后再试");
    return;
  }
  String latest, notes, err;
  bool hasNew = false;
  bool ok = OtaUpdate::checkNow(latest, notes, hasNew, err);
  JsonDocument res;
  res["ok"] = ok;
  res["current"] = FW_VERSION;
  if (ok) {
    res["latest"] = latest;
    res["notes"] = notes;
    res["hasNew"] = hasNew;
    res["message"] = hasNew ? (String("发现新版本 v") + latest + "，可点击「立即升级」") : (String("已是最新版本（v") + FW_VERSION + "）");
  } else {
    res["error"] = err.length() ? err : String("检查失败：无法访问更新服务器");
  }
  sendJson(ok ? 200 : 502, res);
  Serial.printf("[OTA自动] 手动检查更新：%s\n", ok ? (hasNew ? "发现新版本" : "已是最新") : err.c_str());
}

void handleOtaUpgrade() {
  if (OtaUpdate::isBusy()) {
    sendError(409, "正在检查或升级中，请稍后再试");
    return;
  }
  OtaUpdate::requestUpgrade();
  JsonDocument res;
  res["ok"] = true;
  res["message"] = "已开始下载新版本固件并自动升级，完成后设备会自动重启";
  sendJson(200, res);
  Serial.println("[OTA自动] 网页请求升级");
}

void handleOtaAuto() {
  JsonDocument doc;
  if (!server.hasArg("plain") || deserializeJson(doc, server.arg("plain"))) {
    sendError(400, "请求格式错误");
    return;
  }
  if (!doc["enabled"].is<bool>()) {
    sendError(400, "缺少 enabled 参数");
    return;
  }
  AppConfig c = getConfig();
  c.autoOta = doc["enabled"].as<bool>();
  setConfig(c);
  JsonDocument res;
  res["ok"] = true;
  res["enabled"] = c.autoOta;
  res["message"] = c.autoOta ? "已开启自动检测升级（每 6 小时检查一次，发现新版本自动升级）"
                             : "已关闭自动升级（仍可在本页手动检查更新并升级）";
  sendJson(200, res);
  Serial.printf("[OTA自动] 自动升级开关：%s\n", c.autoOta ? "开启" : "关闭");
}

// ---------------- 手动下载最新固件：GET /api/ota/download ----------------

const char* otaChipTag() {
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  return "esp32s3";
#else
  return "esp32c3";
#endif
}

// 302 跳转到 CDN 直连地址，由浏览器直接下载最新版本对应芯片的固件（速度快且不占用设备资源）
void handleOtaDownload() {
  String ver = OtaUpdate::downloadVersion();
  char fname[96];
  snprintf(fname, sizeof(fname), "BambuHelper-CN-v%s-%s.bin", ver.c_str(), otaChipTag());
  String url = String("https://gcore.jsdelivr.net/gh/" OTA_REPO_OWNER "/" OTA_REPO_NAME "@" OTA_BRANCH "/firmware/") + fname;
  server.sendHeader("Location", url, true);
  server.sendHeader("Cache-Control", "no-store");
  server.send(302, "text/plain; charset=utf-8", "");
  Serial.printf("[OTA] 手动下载 v%s：已跳转到下载地址\n", ver.c_str());
}

// ---------------- 系统操作 ----------------

void handleReboot() {
  JsonDocument res;
  res["ok"] = true;
  sendJson(200, res);
  delay(300);
  Serial.println("[系统] 收到网页重启指令");
  ESP.restart();
}

void handleReset() {
  cloudStoreClear();
  resetConfig();
  printerStoreClearAll();
  JsonDocument res;
  res["ok"] = true;
  sendJson(200, res);
  delay(300);
  Serial.println("[系统] 恢复出厂设置，正在重启");
  ESP.restart();
}

void handleNotFound() {
  if (redirectSetupIfAp()) return;
  server.send(404, "text/plain; charset=utf-8", "404 页面不存在");
}

}  // namespace

void begin() {
  cloudStoreInit();
  server.on("/", HTTP_GET, handleRoot);
  server.on("/setup", HTTP_GET, handleSetupPage);
  server.on("/bind", HTTP_GET, handleBindPage);
  server.on("/wifi", HTTP_GET, handleWifiPage);
  server.on("/display", HTTP_GET, handleDisplayPage);
  server.on("/io", HTTP_GET, handleIoPage);
  server.on("/ota", HTTP_GET, handleOtaPage);
  server.on("/app.css", HTTP_GET, handleCss);
  server.on("/app.js", HTTP_GET, handleJs);
  server.on("/favicon.ico", HTTP_GET, handleFavicon);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/time", HTTP_GET, handleTime);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/config", HTTP_POST, handleConfig);
  server.on("/api/display", HTTP_POST, handleDisplay);
  server.on("/api/io", HTTP_POST, handleIo);
  server.on("/api/io/test", HTTP_POST, handleIoTest);
  server.on("/api/lan/scan", HTTP_GET, handleLanScan);
  server.on("/api/cloud/login", HTTP_POST, handleCloudLogin);
  server.on("/api/cloud/code", HTTP_POST, handleCloudCode);
  server.on("/api/printer", HTTP_POST, handlePrinterBind);
  server.on("/api/printer/unbind", HTTP_POST, handlePrinterUnbind);
  server.on("/api/printer/active", HTTP_POST, handlePrinterActive);
  server.on("/api/printer/reconnect", HTTP_POST, handlePrinterReconnect);
  server.on("/api/printer/relogin", HTTP_POST, handlePrinterRelogin);
  server.on("/api/cloud/devices", HTTP_POST, handleCloudDevices);
  server.on("/api/control", HTTP_POST, handleControl);
  server.on("/api/ota", HTTP_POST, handleOtaUploadDone, handleOtaUploadData);
  server.on("/api/ota/url", HTTP_POST, handleOtaUrl);
  server.on("/api/ota/progress", HTTP_GET, handleOtaProgress);
  server.on("/api/ota/check", HTTP_POST, handleOtaCheck);
  server.on("/api/ota/upgrade", HTTP_POST, handleOtaUpgrade);
  server.on("/api/ota/auto", HTTP_POST, handleOtaAuto);
  server.on("/api/ota/download", HTTP_GET, handleOtaDownload);
  server.on("/api/reboot", HTTP_POST, handleReboot);
  server.on("/api/reset", HTTP_POST, handleReset);
  // 各系统 captive portal 探测地址（连上配网热点后自动弹出配网界面）
  static const char* kCaptivePaths[] = {
    "/generate_204", "/gen_204", "/hotspot-detect.html", "/library/test/success.html",
    "/connecttest.txt", "/ncsi.txt", "/redirect", "/success.txt", "/canonical.html",
    "/fwlink", "/captiveportal", "/mobile/status.php", "/kindle-wifi/wifistub.html", "/chat"
  };
  for (size_t i = 0; i < sizeof(kCaptivePaths) / sizeof(kCaptivePaths[0]); i++) {
    server.on(kCaptivePaths[i], HTTP_ANY, handleCaptive);
  }
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("[Web] 配置服务已启动（端口 80）：/ 监控、/bind 绑定、/wifi WiFi、/display 屏幕显示、/io IO 接口、/ota 固件更新；配网热点下自动显示 /setup 配网页");
}

void loop() {
  server.handleClient();
  if (g_rebootPending && (int32_t)(millis() - g_rebootAtMs) >= 0) {
    g_rebootPending = false;
    Serial.println("[系统] 固件更新完成，正在重启...");
    ESP.restart();
  }
}

}  // namespace WebConfig
