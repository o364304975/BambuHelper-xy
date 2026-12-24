#include "wifi_manager.h"
#include "config.h"
#include "config_store.h"
#include <WiFi.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>

namespace WifiManager {
namespace {

DNSServer dnsServer;
String g_apSsid;

bool g_apStarted = false;
bool g_everConnected = false;
bool g_connecting = false;
uint32_t g_tryStartMs = 0;
uint32_t g_nextTryMs = 0;
uint32_t g_lastSeenMs = 0;
bool g_mdnsStarted = false;
uint16_t g_failCount = 0;      // 连续连接失败次数（成功后清零）

void startAp() {
  if (g_apStarted) return;
  WiFi.mode(WIFI_AP_STA);
  IPAddress ip(192, 168, 4, 1);
  IPAddress gw(192, 168, 4, 1);
  IPAddress mask(255, 255, 255, 0);
  WiFi.softAPConfig(ip, gw, mask);
  bool ok = WiFi.softAP(g_apSsid.c_str(), AP_PASSWORD);
  if (ok) {
    g_apStarted = true;
    dnsServer.start(53, "*", WiFi.softAPIP());
    Serial.printf("[WiFi] 配网热点已开启: %s / %s / %s\n",
                  g_apSsid.c_str(), AP_PASSWORD, WiFi.softAPIP().toString().c_str());
  } else {
    Serial.println("[WiFi] 配网热点启动失败");
  }
}

void stopAp() {
  if (!g_apStarted) return;
  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  g_apStarted = false;
  WiFi.mode(WIFI_STA);
  Serial.println("[WiFi] 已连接到路由器，配网热点关闭");
}

void startMdns() {
  AppConfig c = getConfig();
  String host = c.hostname;
  if (host.length() == 0) host = DEF_HOSTNAME;
  if (g_mdnsStarted) MDNS.end();
  g_mdnsStarted = MDNS.begin(host.c_str());
  if (g_mdnsStarted) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("[WiFi] mDNS: http://%s.local\n", host.c_str());
  }
}

bool parseIp4(const char* s, IPAddress& out) {
  if (!s || s[0] == '\0') return false;
  int parts[4] = {0, 0, 0, 0};
  int idx = 0;
  const char* p = s;
  while (*p && idx < 4) {
    if (*p < '0' || *p > '9') return false;
    int v = 0, digits = 0;
    while (*p >= '0' && *p <= '9' && digits < 3) {
      v = v * 10 + (*p - '0');
      p++;
      digits++;
    }
    if (v > 255) return false;
    parts[idx++] = v;
    if (*p == '.') p++;
    else if (*p != '\0') return false;
  }
  if (idx != 4 || *p != '\0') return false;
  out = IPAddress((uint8_t)parts[0], (uint8_t)parts[1], (uint8_t)parts[2], (uint8_t)parts[3]);
  return true;
}

void beginSta() {
  AppConfig c = getConfig();
  if (c.useStatic) {
    IPAddress ip, gw, mask, dns;
    if (parseIp4(c.staticIp, ip) && parseIp4(c.gateway, gw) && parseIp4(c.subnet, mask)) {
      if (parseIp4(c.dns, dns)) WiFi.config(ip, gw, mask, dns);
      else WiFi.config(ip, gw, mask);
      Serial.printf("[WiFi] 静态 IP: %s 网关: %s 掩码: %s\n", c.staticIp, c.gateway, c.subnet);
    } else {
      Serial.println("[WiFi] 静态 IP 配置无效，改用 DHCP");
    }
  }
  g_connecting = true;
  g_tryStartMs = millis();
  WiFi.disconnect();
  WiFi.begin(c.wifiSsid, c.wifiPass);
  Serial.printf("[WiFi] 正在连接: %s\n", c.wifiSsid);
}

}  // namespace

void begin() {
  // 热点名称后缀取 MAC 低 16 位
  char suffix[8];
  snprintf(suffix, sizeof(suffix), "%04X", (unsigned)(ESP.getEfuseMac() & 0xFFFF));
  g_apSsid = String(AP_SSID_PREFIX) + suffix;

  AppConfig c = getConfig();
  String host = c.hostname[0] ? String(c.hostname) : String(DEF_HOSTNAME);

  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(host.c_str());

  if (c.wifiSsid[0] == '\0') {
    Serial.println("[WiFi] 尚未配置 WiFi，进入配网模式");
    startAp();
  } else {
    beginSta();
  }
}

void loop() {
  if (g_apStarted) dnsServer.processNextRequest();

  AppConfig c = getConfig();
  uint32_t now = millis();

  // 未配置 WiFi：保持配网热点
  if (c.wifiSsid[0] == '\0') {
    if (!g_apStarted) startAp();
    return;
  }

  wl_status_t st = WiFi.status();

  if (st == WL_CONNECTED) {
    g_lastSeenMs = now;
    if (!g_everConnected) {
      g_everConnected = true;
      g_connecting = false;
      g_failCount = 0;
      Serial.printf("[WiFi] 已连接 %s，IP=%s\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
      startMdns();
      // 启动 NTP 对时（中国标准时间 UTC+8），供待机时钟 / 夜间亮度使用
      configTzTime("CST-8", "ntp.aliyun.com", "ntp.tencent.com", "pool.ntp.org");
      Serial.println("[时间] 已启动 NTP 对时（CST-8）");
    }
    if (g_apStarted) stopAp();
    return;
  }

  // 曾经连接过但已断开：自动重连，同时开启配网热点方便重新配网；重连成功后热点自动关闭
  if (g_everConnected) {
    if (now - g_lastSeenMs > 8000) {
      Serial.println("[WiFi] 连接断开，自动重连并开启配网热点");
      g_everConnected = false;
      g_connecting = false;
      g_nextTryMs = now;
      if (!g_apStarted) startAp();
    }
    return;
  }

  // 正在连接中：超时后保持配网热点，定时自动重连
  if (g_connecting) {
    if (now - g_tryStartMs >= 15000) {
      g_connecting = false;
      g_failCount++;
      WiFi.disconnect();
      g_nextTryMs = now + 5000;     // 5 秒后自动重连
      if (!g_apStarted) startAp();
      Serial.printf("[WiFi] 连接 %s 失败（第 %u 次），5 秒后自动重连（配网热点保持开启，可重新配网）\n",
                    c.wifiSsid, (unsigned)g_failCount);
    }
    return;
  }

  // 定时重试
  if ((int32_t)(now - g_nextTryMs) >= 0) {
    beginSta();
  }
}

bool isConnected() {
  return WiFi.status() == WL_CONNECTED;
}

bool isApMode() {
  return g_apStarted;
}

String staIp() {
  if (!isConnected()) return String("0.0.0.0");
  return WiFi.localIP().toString();
}

String staSsid() {
  if (!isConnected()) return String();
  return WiFi.SSID();
}

String apSsid() {
  return g_apSsid;
}

// 重新配网模式：清空已保存的 WiFi 配置并立即开启配网热点（之后 /setup 页面重新填写 WiFi）
void startProvision() {
  AppConfig c = getConfig();
  c.wifiSsid[0] = '\0';
  c.wifiPass[0] = '\0';
  setConfig(c);
  g_everConnected = false;
  g_connecting = false;
  g_failCount = 0;
  WiFi.disconnect(false, false);
  startAp();
  Serial.println("[WiFi] 已进入重新配网模式（已清空 WiFi 配置）");
}

int rssi() {
  if (!isConnected()) return 0;
  return WiFi.RSSI();
}

String scanJson() {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();

  int n = WiFi.scanNetworks(false, true);
  for (int i = 0; i < n && arr.size() < 30; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.length() == 0) continue;
    int r = WiFi.RSSI(i);
    bool merged = false;
    for (JsonObject o : arr) {
      if (String((const char*)(o["ssid"] | "")) == ssid) {
        if (r > (int)(o["rssi"] | -127)) o["rssi"] = r;
        merged = true;
        break;
      }
    }
    if (merged) continue;
    JsonObject o = arr.add<JsonObject>();
    o["ssid"] = ssid;
    o["rssi"] = r;
    o["sec"] = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
  }
  WiFi.scanDelete();

  String out;
  serializeJson(doc, out);
  return out;
}

}  // namespace WifiManager
