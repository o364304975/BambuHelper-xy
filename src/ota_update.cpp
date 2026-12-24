#include "ota_update.h"
#include "config.h"
#include "config_store.h"
#include "wifi_manager.h"
#include "mqtt_client.h"

#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

namespace OtaUpdate {
namespace {

const int MAX_URLS = 4;

SemaphoreHandle_t g_mtx = nullptr;
volatile bool g_busy = false;          // 正在检查或升级
volatile bool g_upgrading = false;     // 正在下载写入固件
volatile int g_progress = 0;           // 升级进度 0~100
volatile bool g_hasNew = false;
volatile bool g_upgradeReq = false;
volatile bool g_checkReq = false;      // 网页手动检查更新（由后台任务执行，避免阻塞 Web 服务）
volatile uint32_t g_lastCheckMs = 0;
volatile bool g_checked = false;

char g_latest[16] = "";
char g_notes[384] = "";
char g_msg[96] = "";
char g_error[96] = "";
char g_urls[MAX_URLS][200];
int g_urlCount = 0;
size_t g_fwSize = 0;                   // 清单里声明的固件字节数（分块传输时用于估算进度）

// 拷贝字符串到固定缓冲区，超长时按 UTF-8 字符边界截断（避免截断半个汉字导致输出非法 UTF-8）
void copyUtf8(char* dst, size_t dstSize, const char* src) {
  if (!dst || dstSize == 0) return;
  if (!src) {
    dst[0] = '\0';
    return;
  }
  size_t n = strlen(src);
  if (n >= dstSize) {
    n = dstSize - 1;
    while (n > 0 && ((unsigned char)src[n] & 0xC0) == 0x80) n--;
  }
  memcpy(dst, src, n);
  dst[n] = '\0';
}

const char* chipKey() {
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  return "esp32s3";
#else
  return "esp32c3";
#endif
}

void setErr(const char* e) {
  if (g_mtx) xSemaphoreTake(g_mtx, portMAX_DELAY);
  strlcpy(g_error, e ? e : "", sizeof(g_error));
  if (g_mtx) xSemaphoreGive(g_mtx);
}

void setMsg(const char* m) {
  if (g_mtx) xSemaphoreTake(g_mtx, portMAX_DELAY);
  strlcpy(g_msg, m ? m : "", sizeof(g_msg));
  if (g_mtx) xSemaphoreGive(g_mtx);
}

// 版本号比较：按 '.' 分段逐段比较数字，remote 比 local 新返回 true
bool versionNewer(const char* remote, const char* local) {
  if (!remote || !local) return false;
  const char* a = remote;
  const char* b = local;
  if (a[0] == 'v' || a[0] == 'V') a++;
  if (b[0] == 'v' || b[0] == 'V') b++;
  for (int seg = 0; seg < 4; seg++) {
    char* ea = nullptr;
    char* eb = nullptr;
    long va = strtol(a, &ea, 10);
    long vb = strtol(b, &eb, 10);
    if (va > vb) return true;
    if (va < vb) return false;
    a = ea;
    b = eb;
    if (*a == '.') a++;
    if (*b == '.') b++;
    if (*a == '\0' && *b == '\0') break;
  }
  return false;
}

bool httpGetString(const String& url, String& out, String& err, int timeoutMs = 6000) {
  WiFiClientSecure tls;
  tls.setInsecure();
  tls.setHandshakeTimeout(8000);
  HTTPClient http;
  http.setTimeout(timeoutMs);
  http.setConnectTimeout(timeoutMs);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(tls, url)) {
    err = String("无法连接：") + url;
    return false;
  }
  int code = http.GET();
  if (code != 200) {
    err = String("HTTP ") + code;
    http.end();
    return false;
  }
  out = http.getString();
  http.end();
  return true;
}

// 把相对路径（如 firmware/xxx.bin）展开为多条下载线路：
// gcore.jsDelivr（国内快，实测 400KB/s+）→ cdn.jsDelivr → raw.githubusercontent（常被墙/很慢，兜底）→ ghfast 镜像
// 固件文件名带版本号、内容不可变，走 CDN 不会拿到旧内容
void addDownloadUrls(const char* relPath) {
  if (!relPath || relPath[0] == '\0') return;
  if (strncmp(relPath, "http://", 7) == 0 || strncmp(relPath, "https://", 8) == 0) {
    if (g_urlCount < MAX_URLS) strlcpy(g_urls[g_urlCount++], relPath, sizeof(g_urls[0]));
    return;
  }
  const char* p = relPath;
  while (*p == '/') p++;
  char buf[200];
  snprintf(buf, sizeof(buf), "https://gcore.jsdelivr.net/gh/%s/%s@%s/%s", OTA_REPO_OWNER, OTA_REPO_NAME, OTA_BRANCH, p);
  if (g_urlCount < MAX_URLS) strlcpy(g_urls[g_urlCount++], buf, sizeof(g_urls[0]));
  snprintf(buf, sizeof(buf), "https://cdn.jsdelivr.net/gh/%s/%s@%s/%s", OTA_REPO_OWNER, OTA_REPO_NAME, OTA_BRANCH, p);
  if (g_urlCount < MAX_URLS) strlcpy(g_urls[g_urlCount++], buf, sizeof(g_urls[0]));
  snprintf(buf, sizeof(buf), "https://ghfast.top/https://raw.githubusercontent.com/%s/%s/%s/%s", OTA_REPO_OWNER, OTA_REPO_NAME, OTA_BRANCH, p);
  if (g_urlCount < MAX_URLS) strlcpy(g_urls[g_urlCount++], buf, sizeof(g_urls[0]));
  snprintf(buf, sizeof(buf), "https://gh-proxy.com/https://raw.githubusercontent.com/%s/%s/%s/%s", OTA_REPO_OWNER, OTA_REPO_NAME, OTA_BRANCH, p);
  if (g_urlCount < MAX_URLS) strlcpy(g_urls[g_urlCount++], buf, sizeof(g_urls[0]));
}

// 读取远端 version.json 并更新检测结果（不执行升级）
bool doCheck(String& latestOut, String& notesOut, bool& hasNewOut, String& errOut) {
  errOut = "";
  latestOut = "";
  notesOut = "";
  hasNewOut = false;

  // 清单线路顺序（均带 ?t= 时间戳尝试绕过缓存）：
  // 1) GitHub Pages（稳定快，约 10 分钟缓存，可能短暂偏旧）
  // 2) ghfast.top / gh-proxy.com 实时转发 raw（国内实测 0.5~2s，比 raw 直连可靠得多）
  // 3) 不再使用 raw.githubusercontent.com 直连：国内常被丢包，会把整个检查拖到超时卡死
  // 4) jsDelivr 分支缓存最长 12h，也不用于清单
  char ts[16];
  snprintf(ts, sizeof(ts), "%lu", (unsigned long)(millis() / 1000UL));
  String manifestUrls[] = {
    String("https://" OTA_REPO_OWNER ".github.io/" OTA_REPO_NAME "/version.json?t=") + ts,
    String("https://ghfast.top/https://raw.githubusercontent.com/" OTA_REPO_OWNER "/" OTA_REPO_NAME "/" OTA_BRANCH "/version.json?t=") + ts,
    String("https://gh-proxy.com/https://raw.githubusercontent.com/" OTA_REPO_OWNER "/" OTA_REPO_NAME "/" OTA_BRANCH "/version.json?t=") + ts,
  };
  const int manifestCount = (int)(sizeof(manifestUrls) / sizeof(manifestUrls[0]));

  // 依次尝试多条线路：若某条线路读到的是比当前更低的旧版本（CDN 缓存），继续尝试其他线路，
  // 最终采用版本号最高的有效清单，避免 CDN 缓存旧 version.json 导致检测不到新版本。
  String bestBody;
  String bestVer;
  bool got = false;
  String lastErr = "网络不可用";
  for (int i = 0; i < manifestCount; i++) {
    String body;
    String e;
    uint32_t t0 = millis();
    Serial.printf("[OTA自动] 读取版本清单 %d/%d：%s\n", i + 1, manifestCount, manifestUrls[i].c_str());
    bool gotOne = httpGetString(manifestUrls[i], body, e, 6000);
    uint32_t cost = millis() - t0;
    if (!gotOne) {
      lastErr = e;
      Serial.printf("[OTA自动] 读取版本清单失败（耗时 %lu ms）：%s\n", (unsigned long)cost, e.c_str());
      continue;
    }
    Serial.printf("[OTA自动] 清单线路 %d 成功（耗时 %lu ms）\n", i + 1, (unsigned long)cost);
    JsonDocument d;
    if (deserializeJson(d, body)) {
      lastErr = "版本清单格式错误";
      Serial.printf("[OTA自动] 解析版本清单失败（%s）\n", manifestUrls[i].c_str());
      continue;
    }
    const char* v = d["version"] | "";
    if (v[0] == '\0') {
      lastErr = "版本清单缺少 version 字段";
      continue;
    }
    if (!got || versionNewer(v, bestVer.c_str())) {
      bestBody = body;
      bestVer = v;
      got = true;
    }
    if (versionNewer(v, FW_VERSION)) break;  // 已找到比当前更新的版本，无需再试其他线路
    // 第 0 条 GitHub Pages 可能缓存旧清单（返回旧版本甚至当前版本），继续问实时线路；
    // 实时线路（raw / ghfast）明确返回「等于当前版本」即可确认已是最新，不再继续等后续线路
    if (i >= 1 && !versionNewer(FW_VERSION, v)) break;
  }
  if (!got) {
    g_lastCheckMs = millis();
    g_checked = true;
    setErr(lastErr.c_str());
    errOut = lastErr;
    return false;
  }

  JsonDocument doc;
  DeserializationError de = deserializeJson(doc, bestBody);
  if (de) {
    errOut = "版本清单格式错误";
    setErr(errOut.c_str());
    g_lastCheckMs = millis();
    g_checked = true;
    return false;
  }
  char verBuf[16];
  strlcpy(verBuf, doc["version"] | "", sizeof(verBuf));
  if (verBuf[0] == '\0') {
    errOut = "版本清单缺少 version 字段";
    setErr(errOut.c_str());
    g_lastCheckMs = millis();
    g_checked = true;
    return false;
  }
  // 检测到的版本比当前固件还旧：说明只拿到了被 CDN 缓存的旧清单，按「已是最新」处理
  if (versionNewer(FW_VERSION, verBuf)) strlcpy(verBuf, FW_VERSION, sizeof(verBuf));
  const char* ver = verBuf;
  const char* notes = versionNewer(ver, FW_VERSION) ? (doc["notes"] | "") : "";
  if (ver[0] == '\0') {
    errOut = "版本清单缺少 version 字段";
    setErr(errOut.c_str());
    g_lastCheckMs = millis();
    g_checked = true;
    return false;
  }

  // 下载地址：files[芯片] 可为字符串或字符串数组
  char newUrls[MAX_URLS][200];
  int newCount = 0;
  long fsz = doc["size"] | 0L;   // 可选：固件字节数（分块传输时估算进度）
  auto pushUrl = [&](const char* v) {
    if (!v || v[0] == '\0' || newCount >= MAX_URLS) return;
    strlcpy(newUrls[newCount++], v, sizeof(newUrls[0]));
  };
  JsonVariant fv = doc["files"][chipKey()];
  if (fv.is<const char*>()) {
    addDownloadUrls(fv.as<const char*>());
    for (int i = 0; i < g_urlCount && newCount < MAX_URLS; i++) pushUrl(g_urls[i]);
  } else if (fv.is<JsonArray>()) {
    for (JsonVariant v : fv.as<JsonArray>()) {
      if (v.is<const char*>()) {
        g_urlCount = 0;
        addDownloadUrls(v.as<const char*>());
        for (int i = 0; i < g_urlCount && newCount < MAX_URLS; i++) pushUrl(g_urls[i]);
      }
    }
  }

  bool hasNew = versionNewer(ver, FW_VERSION);

  if (g_mtx) xSemaphoreTake(g_mtx, portMAX_DELAY);
  strlcpy(g_latest, ver, sizeof(g_latest));
  copyUtf8(g_notes, sizeof(g_notes), notes);
  g_urlCount = newCount;
  g_fwSize = (fsz > 0 && fsz <= 0x1E0000) ? (size_t)fsz : 0;
  for (int i = 0; i < newCount; i++) strlcpy(g_urls[i], newUrls[i], sizeof(g_urls[0]));
  g_hasNew = hasNew;
  g_error[0] = '\0';
  g_lastCheckMs = millis();
  g_checked = true;
  if (g_mtx) xSemaphoreGive(g_mtx);

  latestOut = ver;
  notesOut = notes;
  hasNewOut = hasNew;
  Serial.printf("[OTA自动] 版本检测：当前 v%s / 最新 v%s（%s），下载线路 %d 条%s%s\n", FW_VERSION, ver,
                hasNew ? "发现新版本" : "已是最新", newCount, notes[0] ? "，说明：" : "", notes);
  return true;
}

// 下载流适配器：HTTPClient::writeToStream 负责分块传输（chunked）解码与断点/短写处理，
// 解码后的纯固件字节交给 Update.write 并实时更新进度
class OtaWriteStream : public Stream {
 public:
  size_t expect = 0;       // 固件预期大小（0 = 未知，按分区大小估算百分比）
  size_t written = 0;
  bool failed = false;
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() override {}
  size_t write(uint8_t b) override { return write(&b, 1); }
  size_t write(const uint8_t* data, size_t len) override {
    if (failed || len == 0) return failed ? 0 : len;
    size_t n = Update.write((uint8_t*)data, len);
    written += n;
    if (n != len) {
      failed = true;
      return n;
    }
    size_t denom = expect ? expect : (size_t)0x1E0000;
    int pct = (int)((int64_t)written * 100 / (int64_t)denom);
    if (pct > 99) pct = 99;
    g_progress = pct;
    return n;
  }
};

// 从单个地址下载固件写入 OTA 分区
bool flashFromUrl(const char* url, String& err) {
  WiFiClientSecure tls;
  tls.setInsecure();
  tls.setHandshakeTimeout(8000);
  HTTPClient http;
  http.setTimeout(15000);
  http.setConnectTimeout(10000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(tls, url)) {
    err = "无法连接固件地址";
    return false;
  }
  int code = http.GET();
  if (code != 200) {
    err = String("HTTP ") + code;
    http.end();
    return false;
  }
  int total = http.getSize();   // > 0 表示有 Content-Length；-1 表示分块传输（jsDelivr 等 CDN 常用）
  if (total > 0 && total > 0x1E0000) {
    err = "固件文件过大";
    http.end();
    return false;
  }
  // CDN 分块传输拿不到 Content-Length：改用 UPDATE_SIZE_UNKNOWN 流式写入，
  // 进度用清单里的 size 字段估算（raw 等给出 Content-Length 时用实际大小，进度更准）
  size_t expect = (total > 0) ? (size_t)total : g_fwSize;
  if (!Update.begin(total > 0 ? (size_t)total : UPDATE_SIZE_UNKNOWN)) {
    err = String("无法写入 OTA 分区：") + Update.errorString();
    http.end();
    return false;
  }

  // 用 writeToStream 读取：自动解码 jsDelivr 等 CDN 的分块传输（chunked），
  // 之前直接读原始流会把 chunk 长度行当成固件数据写入，导致「写入固件失败：Decryption error」
  OtaWriteStream sink;
  sink.expect = expect;
  int got = http.writeToStream(&sink);
  http.end();
  bool failed = false;
  if (sink.failed) {
    err = String("写入固件失败：") + Update.errorString();
    failed = true;
  } else if (got < 0) {
    err = String("下载中断（错误码 ") + got + "）";
    failed = true;
  } else if (total > 0 && got < total) {
    err = "下载不完整（连接中断）";
    failed = true;
  }
  if (!failed) {
    if (!Update.end(true)) {
      err = String("固件校验失败：") + Update.errorString();
      failed = true;
    }
  }
  if (failed) {
    Update.abort();
    return false;
  }
  return true;
}

// 执行升级：依次尝试各线路，成功后自动重启
bool doUpgrade() {
  char urls[MAX_URLS][200];
  int cnt = 0;
  if (g_mtx) xSemaphoreTake(g_mtx, portMAX_DELAY);
  cnt = g_urlCount;
  for (int i = 0; i < cnt; i++) strlcpy(urls[i], g_urls[i], sizeof(urls[0]));
  if (g_mtx) xSemaphoreGive(g_mtx);

  if (cnt == 0) {
    setErr("没有可用的固件下载地址，请先检查更新");
    return false;
  }

  Serial.printf("[OTA自动] 发现新版本 v%s，暂停打印机连接并开始自动升级...\n", g_latest);
  setMsg("正在升级固件...");
  g_upgrading = true;
  g_progress = 0;
  BambuMqtt::suspendForOta();

  String err = "";
  for (int i = 0; i < cnt; i++) {
    Serial.printf("[OTA自动] 下载固件（线路 %d/%d）：%s\n", i + 1, cnt, urls[i]);
    err = "";
    if (flashFromUrl(urls[i], err)) {
      g_progress = 100;
      setMsg("升级完成，设备正在重启...");
      Serial.printf("[OTA自动] 固件写入成功，即将重启（版本 v%s）\n", g_latest);
      vTaskDelay(pdMS_TO_TICKS(1500));
      ESP.restart();
      return true;
    }
    Serial.printf("[OTA自动] 线路 %d 失败：%s\n", i + 1, err.c_str());
  }

  g_upgrading = false;
  g_progress = 0;
  char m[96];
  snprintf(m, sizeof(m), "自动升级失败：%s", err.length() ? err.c_str() : "下载失败");
  setErr(m);
  setMsg(m);
  g_hasNew = true;
  BambuMqtt::resumeAfterOta();
  return false;
}

void otaTask(void* arg) {
  (void)arg;
  // 开机延迟，等 WiFi / MQTT 稳定后再检测
  vTaskDelay(pdMS_TO_TICKS(OTA_BOOT_DELAY_MS));
  // 注意：首次自动检测也要等一个完整周期（此前写成 millis() 会导致每次手动检查结束后立刻又触发一次自动检查）
  uint32_t nextAuto = millis() + OTA_CHECK_INTERVAL_MS;

  for (;;) {
    bool wifi = WifiManager::isConnected();
    uint32_t now = millis();

    if (g_checkReq) {
      // 网页手动「检查更新」：在后台任务里执行，避免阻塞 Web 服务与屏幕刷新
      if (wifi) {
        g_checkReq = false;
        String l, n, e;
        bool hn = false;
        bool ok = doCheck(l, n, hn, e);
        if (ok) setMsg(hn ? "发现新版本" : "已是最新版本");
        g_busy = false;
      } else {
        g_checkReq = false;
        setErr("WiFi 未连接");
        g_busy = false;
      }
    } else if (!g_busy && wifi) {
      bool needCheck = false;
      if (g_upgradeReq) {
        g_upgradeReq = false;
        g_busy = true;
        if (g_urlCount == 0) {
          String l, n, e;
          bool hn = false;
          doCheck(l, n, hn, e);
        }
        if (g_hasNew && g_urlCount > 0) {
          doUpgrade();
        } else {
          setMsg("暂无可用更新");
        }
        g_busy = false;
      } else if ((int32_t)(now - nextAuto) >= 0) {
        needCheck = true;
        nextAuto = now + OTA_CHECK_INTERVAL_MS;
        g_busy = true;
        String l, n, e;
        bool hn = false;
        bool ok = doCheck(l, n, hn, e);
        g_busy = false;
        if (ok && g_hasNew) {
          AppConfig cfg = getConfig();
          if (cfg.autoOta) {
            g_busy = true;
            doUpgrade();
            g_busy = false;
          } else {
            Serial.println("[OTA自动] 发现新版本，但自动升级开关已关闭（可在「固件更新」页手动升级）");
          }
        }
      }
      (void)needCheck;
    } else if (!wifi && (int32_t)(now - nextAuto) >= 0) {
      nextAuto = now + 60000UL;   // 未联网：1 分钟后重试
    }
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

}  // namespace

void begin() {
  if (!g_mtx) g_mtx = xSemaphoreCreateMutex();
  g_busy = false;
  g_upgrading = false;
  g_progress = 0;
  g_hasNew = false;
  g_upgradeReq = false;
  g_urlCount = 0;
  g_error[0] = '\0';
  strlcpy(g_msg, "尚未检查更新", sizeof(g_msg));
  xTaskCreate(otaTask, "ota_auto", 12288, nullptr, 1, nullptr);
  Serial.printf("[OTA自动] 已启用自动检测升级：%s/%s（每 %lu 小时检查一次）\n", OTA_REPO_OWNER, OTA_REPO_NAME,
                (unsigned long)(OTA_CHECK_INTERVAL_MS / 3600000UL));
}

bool isBusy() {
  return g_busy || g_upgrading;
}

bool requestCheck() {
  if (g_busy || g_upgrading) return false;
  g_busy = true;          // 立即占位，前端轮询 /api/status 马上能看到 busy
  g_checkReq = true;
  setErr("");
  setMsg("正在检查更新...");
  return true;
}

bool isUpgrading() {
  return g_upgrading;
}

int upgradeProgress() {
  int p = g_progress;
  if (p < 0) p = 0;
  if (p > 100) p = 100;
  return p;
}

String upgradeVersion() {
  String v;
  if (g_mtx) xSemaphoreTake(g_mtx, portMAX_DELAY);
  if (g_latest[0] != '\0') v = g_latest;
  if (g_mtx) xSemaphoreGive(g_mtx);
  return v;
}

bool checkNow(String& latest, String& notes, bool& hasNew, String& err) {
  if (g_busy || g_upgrading) {
    err = "正在检查或升级中，请稍后再试";
    return false;
  }
  g_busy = true;
  bool ok = doCheck(latest, notes, hasNew, err);
  g_busy = false;
  return ok;
}

void requestUpgrade() {
  g_upgradeReq = true;
  setMsg("正在准备升级...");
}

void fillState(JsonObject o) {
  o["current"] = FW_VERSION;
  o["busy"] = (bool)g_busy;
  o["upgrading"] = (bool)g_upgrading;
  o["progress"] = (int)g_progress;
  o["hasNew"] = (bool)g_hasNew;
  o["auto"] = getConfig().autoOta;
  o["intervalHours"] = (unsigned long)(OTA_CHECK_INTERVAL_MS / 3600000UL);
  if (g_mtx) xSemaphoreTake(g_mtx, portMAX_DELAY);
  o["latest"] = g_latest;
  o["notes"] = g_notes;
  o["msg"] = g_msg;
  o["error"] = g_error;
  o["checked"] = (bool)g_checked;
  if (g_mtx) xSemaphoreGive(g_mtx);
  int ago = -1;
  if (g_lastCheckMs > 0) ago = (int)((millis() - g_lastCheckMs) / 1000UL);
  o["lastCheckAgo"] = ago;
}

String latestVersion() {
  String v;
  if (g_mtx) xSemaphoreTake(g_mtx, portMAX_DELAY);
  if (g_checked && g_latest[0] != '\0') v = g_latest;
  if (g_mtx) xSemaphoreGive(g_mtx);
  return v;
}

String downloadVersion() {
  String v = latestVersion();
  // 只有检测到比当前更新的版本时才下载新版本；否则下载当前版本固件（便于手动重装 / 传给其他设备）
  if (v.length() == 0 || !versionNewer(v.c_str(), FW_VERSION)) return String(FW_VERSION);
  return v;
}

}  // namespace OtaUpdate
