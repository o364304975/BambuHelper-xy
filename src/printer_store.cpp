#include "printer_store.h"
#include "config.h"

#include <Preferences.h>
#include <ArduinoJson.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace {

Preferences prefs;
PrinterConfig g_printers[MAX_PRINTERS];
SemaphoreHandle_t g_mutex = nullptr;
volatile uint32_t g_version = 1;
volatile uint32_t g_slotVer[MAX_PRINTERS] = {1, 1};
bool g_migrated = false;

void defaults(PrinterConfig& p) {
  memset(&p, 0, sizeof(p));
  p.bound = false;
  p.bindType = BIND_LAN;
  p.region = 'c';
}

void clampPrinter(PrinterConfig& p) {
  p.name[sizeof(p.name) - 1] = 0;
  p.ip[sizeof(p.ip) - 1] = 0;
  p.serial[sizeof(p.serial) - 1] = 0;
  p.accessCode[sizeof(p.accessCode) - 1] = 0;
  p.token[sizeof(p.token) - 1] = 0;
  p.uid[sizeof(p.uid) - 1] = 0;
  p.account[sizeof(p.account) - 1] = 0;
  p.password[sizeof(p.password) - 1] = 0;
  if (p.bindType > BIND_ACCOUNT) p.bindType = BIND_LAN;
  if (p.region != 'g') p.region = 'c';
  if (p.name[0] == '\0') {
    char buf[32];
    snprintf(buf, sizeof(buf), "打印机");
    strlcpy(p.name, buf, sizeof(p.name));
  }
}

String keyFor(uint8_t idx) {
  char k[6];
  snprintf(k, sizeof(k), "p%u", (unsigned)idx);
  return String(k);
}

void persist(uint8_t idx, const PrinterConfig& p) {
  if (!prefs.begin("bambu", false)) return;
  JsonDocument doc;
  doc["b"] = p.bound;
  doc["t"] = p.bindType;
  doc["r"] = String(p.region);
  doc["n"] = p.name;
  doc["ip"] = p.ip;
  doc["sn"] = p.serial;
  doc["ac"] = p.accessCode;
  doc["tk"] = p.token;
  doc["uid"] = p.uid;
  doc["acc"] = p.account;
  doc["pw"] = p.password;
  String out;
  serializeJson(doc, out);
  size_t n = prefs.putString(keyFor(idx).c_str(), out);
  prefs.end();
  if (n == 0) {
    Serial.printf("[NVS] 警告：槽位 %u 绑定信息写入 NVS 失败（请检查 NVS 空间）\n", (unsigned)(idx + 1));
  }
}

bool load(uint8_t idx, PrinterConfig& p) {
  if (!prefs.begin("bambu", true)) return false;
  String json = prefs.getString(keyFor(idx).c_str(), "");
  prefs.end();
  if (json.length() == 0) return false;
  JsonDocument doc;
  if (deserializeJson(doc, json)) return false;
  defaults(p);
  p.bound = doc["b"] | false;
  p.bindType = doc["t"] | 0;
  String reg = doc["r"] | "c";
  p.region = (reg == "g") ? 'g' : 'c';
  strlcpy(p.name, doc["n"] | "", sizeof(p.name));
  strlcpy(p.ip, doc["ip"] | "", sizeof(p.ip));
  strlcpy(p.serial, doc["sn"] | "", sizeof(p.serial));
  strlcpy(p.accessCode, doc["ac"] | "", sizeof(p.accessCode));
  strlcpy(p.token, doc["tk"] | "", sizeof(p.token));
  strlcpy(p.uid, doc["uid"] | "", sizeof(p.uid));
  strlcpy(p.account, doc["acc"] | "", sizeof(p.account));
  strlcpy(p.password, doc["pw"] | "", sizeof(p.password));
  clampPrinter(p);
  return true;
}

// 从旧版本（单台局域网打印机）迁移绑定信息
void migrateLegacy() {
  if (g_migrated) return;
  g_migrated = true;
  if (!prefs.begin("bambu", true)) return;
  String ip = prefs.getString("ip", "");
  String sn = prefs.getString("sn", "");
  String code = prefs.getString("code", "");
  prefs.end();
  if (ip.length() == 0 || sn.length() == 0 || code.length() == 0) return;
  PrinterConfig p;
  defaults(p);
  p.bound = true;
  p.bindType = BIND_LAN;
  strlcpy(p.name, "打印机", sizeof(p.name));
  strlcpy(p.ip, ip.c_str(), sizeof(p.ip));
  strlcpy(p.serial, sn.c_str(), sizeof(p.serial));
  strlcpy(p.accessCode, code.c_str(), sizeof(p.accessCode));
  g_printers[0] = p;
  persist(0, p);
  g_version = g_version + 1;
  g_slotVer[0] = g_slotVer[0] + 1;
  Serial.println("[绑定] 已将旧版打印机配置迁移到槽位 1");
}

}  // namespace

void printerStoreInit() {
  if (!g_mutex) g_mutex = xSemaphoreCreateMutex();
  for (uint8_t i = 0; i < MAX_PRINTERS; i++) defaults(g_printers[i]);

  bool anyLoaded = false;
  for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
    if (load(i, g_printers[i])) anyLoaded = true;
  }
  if (anyLoaded) {
    g_migrated = true;
    for (uint8_t i = 0; i < MAX_PRINTERS; i++) clampPrinter(g_printers[i]);
  } else {
    migrateLegacy();
  }
}

PrinterConfig getPrinterConfig(uint8_t idx) {
  PrinterConfig p;
  defaults(p);
  if (idx >= MAX_PRINTERS) return p;
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  p = g_printers[idx];
  if (g_mutex) xSemaphoreGive(g_mutex);
  return p;
}

void setPrinterConfig(uint8_t idx, const PrinterConfig& c) {
  if (idx >= MAX_PRINTERS) return;
  PrinterConfig p = c;
  clampPrinter(p);
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  g_printers[idx] = p;
  if (g_mutex) xSemaphoreGive(g_mutex);
  g_version = g_version + 1;
  g_slotVer[idx] = g_slotVer[idx] + 1;
  persist(idx, p);
}

void clearPrinterConfig(uint8_t idx) {
  if (idx >= MAX_PRINTERS) return;
  PrinterConfig p;
  defaults(p);
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  g_printers[idx] = p;
  if (g_mutex) xSemaphoreGive(g_mutex);
  g_version = g_version + 1;
  g_slotVer[idx] = g_slotVer[idx] + 1;
  if (prefs.begin("bambu", false)) {
    prefs.remove(keyFor(idx).c_str());
    prefs.end();
  }
}

void printerStoreClearAll() {
  for (uint8_t i = 0; i < MAX_PRINTERS; i++) clearPrinterConfig(i);
  g_migrated = true;
}

bool printerConfigValid(const PrinterConfig& c) {
  if (!c.bound) return false;
  if (c.serial[0] == '\0') return false;
  if (c.bindType == BIND_LAN) {
    return c.ip[0] != '\0' && c.accessCode[0] != '\0';
  }
  return c.token[0] != '\0' && c.uid[0] != '\0';
}

uint32_t printerStoreVersion() {
  return g_version;
}

uint32_t printerSlotVersion(uint8_t idx) {
  if (idx >= MAX_PRINTERS) return 0;
  return g_slotVer[idx];
}

const char* bindTypeName(uint8_t type) {
  switch (type) {
    case BIND_LAN: return "局域网";
    case BIND_TOKEN: return "令牌";
    case BIND_ACCOUNT: return "账号";
    default: return "未知";
  }
}

bool isPrinterBound(uint8_t idx) {
  if (idx >= MAX_PRINTERS) return false;
  bool b = false;
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  b = g_printers[idx].bound;
  if (g_mutex) xSemaphoreGive(g_mutex);
  return b;
}

int firstBoundPrinter() {
  int found = -1;
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
    if (g_printers[i].bound) {
      found = (int)i;
      break;
    }
  }
  if (g_mutex) xSemaphoreGive(g_mutex);
  return found;
}

int findPrinterBySerial(const char* serial, uint8_t excludeIdx) {
  if (!serial || serial[0] == '\0') return -1;
  int found = -1;
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
    if (i == excludeIdx) continue;
    if (g_printers[i].bound && strcmp(g_printers[i].serial, serial) == 0) {
      found = (int)i;
      break;
    }
  }
  if (g_mutex) xSemaphoreGive(g_mutex);
  return found;
}
