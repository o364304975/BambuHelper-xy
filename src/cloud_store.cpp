#include "cloud_store.h"
#include <Preferences.h>
#include <ArduinoJson.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace {

Preferences prefs;
SemaphoreHandle_t g_mutex = nullptr;

const char* keyFor(uint8_t mode) {
  return (mode == 1) ? "ccTok" : "ccAcc";   // 1 = 令牌凭据，2 = 账号凭据
}

bool sameText(const char* a, const char* b) {
  if (!a) a = "";
  if (!b) b = "";
  return strcasecmp(a, b) == 0;
}

bool loadRec(uint8_t mode, CloudCred& cc) {
  memset(&cc, 0, sizeof(cc));
  cc.mode = mode;
  cc.region = 'c';
  if (!prefs.begin("bambu", true)) return false;
  String json = prefs.getString(keyFor(mode), "");
  prefs.end();
  if (json.length() == 0) return false;
  JsonDocument doc;
  if (deserializeJson(doc, json)) return false;
  String reg = doc["r"] | "c";
  cc.region = (reg == "g") ? 'g' : 'c';
  strlcpy(cc.token, doc["tk"] | "", sizeof(cc.token));
  strlcpy(cc.uid, doc["uid"] | "", sizeof(cc.uid));
  strlcpy(cc.account, doc["acc"] | "", sizeof(cc.account));
  strlcpy(cc.password, doc["pw"] | "", sizeof(cc.password));
  cc.token[sizeof(cc.token) - 1] = 0;
  cc.uid[sizeof(cc.uid) - 1] = 0;
  cc.account[sizeof(cc.account) - 1] = 0;
  cc.password[sizeof(cc.password) - 1] = 0;
  return true;
}

void saveRec(const CloudCred& cc) {
  JsonDocument doc;
  doc["r"] = String(cc.region);
  doc["tk"] = cc.token;
  doc["uid"] = cc.uid;
  doc["acc"] = cc.account;
  doc["pw"] = cc.password;
  String out;
  serializeJson(doc, out);
  if (!prefs.begin("bambu", false)) return;
  size_t n = prefs.putString(keyFor(cc.mode), out);
  prefs.end();
  if (n == 0) {
    Serial.printf("[NVS] 警告：云端凭据（模式 %u）写入 NVS 失败（请检查 NVS 空间）\n", (unsigned)cc.mode);
  }
}

}  // namespace

void cloudStoreInit() {
  if (!g_mutex) g_mutex = xSemaphoreCreateMutex();
}

bool cloudStoreGet(uint8_t mode, CloudCred& out) {
  if (mode != 1 && mode != 2) return false;
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  bool ok = loadRec(mode, out);
  if (g_mutex) xSemaphoreGive(g_mutex);
  return ok;
}

bool cloudStoreFindForAccount(const char* account, CloudCred& out) {
  if (!account || account[0] == '\0') return false;
  if (!cloudStoreGet(2, out)) return false;
  if (out.account[0] == '\0') return false;
  return sameText(out.account, account);
}

bool cloudStoreFindAnyToken(char region, CloudCred& out) {
  CloudCred tok, acc;
  bool hasTok = cloudStoreGet(1, tok) && tok.token[0] != '\0';
  bool hasAcc = cloudStoreGet(2, acc) && acc.token[0] != '\0';
  // 优先同区域；同区域下优先令牌方式，其次账号方式
  if (hasTok && tok.region == region) { out = tok; return true; }
  if (hasAcc && acc.region == region) { out = acc; return true; }
  if (hasTok) { out = tok; return true; }
  if (hasAcc) { out = acc; return true; }
  return false;
}

bool cloudStoreAnyAccount(CloudCred& out) {
  if (!cloudStoreGet(2, out)) return false;
  return out.account[0] != '\0';
}

void cloudStoreSave(uint8_t mode, const char* region, const char* token, const char* uid,
                    const char* account, const char* password) {
  if (mode != 1 && mode != 2) return;
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  CloudCred cc;
  bool exists = loadRec(mode, cc);
  if (!exists) {
    memset(&cc, 0, sizeof(cc));
    cc.mode = mode;
    cc.region = 'c';
  }
  if (region && (region[0] == 'c' || region[0] == 'g')) cc.region = region[0];
  if (account && account[0] != '\0') {
    if (cc.account[0] != '\0' && !sameText(cc.account, account)) {
      // 切换为其他账号：不沿用旧账号的令牌 / 密码
      cc.token[0] = '\0';
      cc.uid[0] = '\0';
      cc.password[0] = '\0';
    }
    strlcpy(cc.account, account, sizeof(cc.account));
  }
  if (token && token[0] != '\0') strlcpy(cc.token, token, sizeof(cc.token));
  if (uid && uid[0] != '\0') strlcpy(cc.uid, uid, sizeof(cc.uid));
  if (password && password[0] != '\0') strlcpy(cc.password, password, sizeof(cc.password));
  saveRec(cc);
  if (g_mutex) xSemaphoreGive(g_mutex);
}

bool cloudStoreUpdateToken(uint8_t mode, const char* token, const char* uid) {
  if (mode != 1 && mode != 2) return false;
  if (!token || token[0] == '\0') return false;
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  CloudCred cc;
  bool exists = loadRec(mode, cc);
  if (exists) {
    strlcpy(cc.token, token, sizeof(cc.token));
    if (uid && uid[0] != '\0') strlcpy(cc.uid, uid, sizeof(cc.uid));
    saveRec(cc);
  }
  if (g_mutex) xSemaphoreGive(g_mutex);
  return exists;
}

void cloudStoreClear() {
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  if (prefs.begin("bambu", false)) {
    prefs.remove("ccTok");
    prefs.remove("ccAcc");
    prefs.end();
  }
  if (g_mutex) xSemaphoreGive(g_mutex);
}
