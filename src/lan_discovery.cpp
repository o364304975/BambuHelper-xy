#include "lan_discovery.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include <string.h>
#include <strings.h>

namespace LanDiscovery {
namespace {

WiFiUDP g_udp;

bool headerValue(const char* buf, const char* key, char* out, size_t outSize) {
  size_t klen = strlen(key);
  const char* line = buf;
  while (line && *line) {
    const char* eol = strchr(line, '\n');
    size_t len = eol ? (size_t)(eol - line) : strlen(line);
    while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == ' ' || line[len - 1] == '\t')) len--;
    if (len > klen) {
      // 行首匹配 key（不区分大小写）
      bool match = true;
      for (size_t i = 0; i < klen; i++) {
        char a = line[i], b = key[i];
        if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
        if (a != b) { match = false; break; }
      }
      if (match) {
        size_t i = klen;
        while (i < len && (line[i] == ' ' || line[i] == '\t')) i++;
        if (i < len && line[i] == ':') {
          i++;
          while (i < len && (line[i] == ' ' || line[i] == '\t')) i++;
          size_t vlen = len - i;
          if (vlen >= outSize) vlen = outSize - 1;
          memcpy(out, line + i, vlen);
          out[vlen] = '\0';
          return vlen > 0;
        }
      }
    }
    if (!eol) break;
    line = eol + 1;
  }
  return false;
}

void cleanSerial(char* s) {
  // 去掉可能的 uuid: 前缀与 :: 后缀
  char* p = strstr(s, "::");
  if (p) *p = '\0';
  if (strncasecmp(s, "uuid:", 5) == 0) memmove(s, s + 5, strlen(s + 5) + 1);
  // 去首尾空白
  size_t n = strlen(s);
  while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t')) s[--n] = '\0';
  size_t start = 0;
  while (s[start] == ' ' || s[start] == '\t') start++;
  if (start > 0) memmove(s, s + start, strlen(s + start) + 1);
}

bool validIpv4(const char* s) {
  int parts = 0;
  const char* p = s;
  while (*p && parts < 4) {
    if (*p < '0' || *p > '9') return false;
    int v = 0, digits = 0;
    while (*p >= '0' && *p <= '9') {
      v = v * 10 + (*p - '0');
      p++;
      digits++;
      if (digits > 3 || v > 255) return false;
    }
    parts++;
    if (*p == '.') {
      if (parts >= 4) return false;
      p++;
    } else if (*p != '\0') {
      return false;
    }
  }
  return parts == 4 && *p == '\0';
}

void parsePacket(const char* buf, IPAddress remote, Device* out, size_t& count, size_t maxCount) {
  Device d;
  memset(&d, 0, sizeof(d));

  if (!headerValue(buf, "Location", d.ip, sizeof(d.ip)) || !validIpv4(d.ip)) {
    snprintf(d.ip, sizeof(d.ip), "%u.%u.%u.%u", (unsigned)remote[0], (unsigned)remote[1],
             (unsigned)remote[2], (unsigned)remote[3]);
  }
  if (!validIpv4(d.ip)) return;

  if (!headerValue(buf, "USN", d.serial, sizeof(d.serial))) d.serial[0] = '\0';
  cleanSerial(d.serial);

  if (!headerValue(buf, "DevName.bambu.com", d.name, sizeof(d.name))) d.name[0] = '\0';
  if (!headerValue(buf, "DevModel.bambu.com", d.model, sizeof(d.model))) d.model[0] = '\0';
  if (!headerValue(buf, "DevConnect.bambu.com", d.mode, sizeof(d.mode))) d.mode[0] = '\0';
  if (!headerValue(buf, "DevBind.bambu.com", d.bind, sizeof(d.bind))) d.bind[0] = '\0';

  // 序列号兜底：若 USN 不是序列号格式，尝试用 DevName（部分固件 DevName 即序列号）
  if (d.serial[0] == '\0' && d.name[0] != '\0') {
    const char* m = d.name;
    bool looksSerial = strlen(m) >= 6;
    for (const char* q = m; *q && looksSerial; q++) {
      if (!((*q >= '0' && *q <= '9') || (*q >= 'A' && *q <= 'Z') || (*q >= 'a' && *q <= 'z'))) looksSerial = false;
    }
    if (looksSerial) strlcpy(d.serial, m, sizeof(d.serial));
  }

  // 去重（同 IP 或同序列号更新）
  for (size_t i = 0; i < count; i++) {
    bool sameIp = strcmp(out[i].ip, d.ip) == 0;
    bool sameSn = d.serial[0] && strcmp(out[i].serial, d.serial) == 0;
    if (sameIp || sameSn) {
      // 用新信息覆盖（新报文可能来自 M-SEARCH 响应，信息更全）
      if (d.serial[0] == '\0') strlcpy(d.serial, out[i].serial, sizeof(d.serial));
      if (d.name[0] == '\0') strlcpy(d.name, out[i].name, sizeof(d.name));
      if (d.model[0] == '\0') strlcpy(d.model, out[i].model, sizeof(d.model));
      if (d.mode[0] == '\0') strlcpy(d.mode, out[i].mode, sizeof(d.mode));
      if (d.bind[0] == '\0') strlcpy(d.bind, out[i].bind, sizeof(d.bind));
      out[i] = d;
      return;
    }
  }
  if (count < maxCount) out[count++] = d;
}

}  // namespace

size_t scan(Device* out, size_t maxCount, uint16_t timeoutMs) {
  if (!out || maxCount == 0) return 0;
  if (WiFi.status() != WL_CONNECTED) return 0;
  if (maxCount > MAX_DEVICES) maxCount = MAX_DEVICES;

  bool started = false;
  if (g_udp.begin(2021)) started = true;
  else if (g_udp.begin(0)) started = true;   // 端口被占用时退回临时端口
  if (!started) return 0;

  static const char* kMsearch =
      "M-SEARCH * HTTP/1.1\r\n"
      "HOST: 239.255.255.250:2021\r\n"
      "MAN: \"ssdp:discover\"\r\n"
      "ST: urn:bambulab-com:device:3dprinter:1\r\n"
      "MX: 1\r\n\r\n";

  size_t count = 0;
  uint32_t startMs = millis();
  uint32_t lastSend = 0;
  bool mcastOk = false;

  while ((uint32_t)(millis() - startMs) < timeoutMs) {
    uint32_t now = millis();
    if (now - lastSend >= 800 || lastSend == 0) {
      lastSend = now;
      // 广播 + 组播各发一次
      g_udp.beginPacket(IPAddress(255, 255, 255, 255), 2021);
      g_udp.write((const uint8_t*)kMsearch, strlen(kMsearch));
      g_udp.endPacket();
      if (!mcastOk) {
        if (g_udp.beginPacket(IPAddress(239, 255, 255, 250), 2021)) {
          g_udp.write((const uint8_t*)kMsearch, strlen(kMsearch));
          g_udp.endPacket();
          mcastOk = true;
        }
      }
    }

    int sz = g_udp.parsePacket();
    if (sz > 0) {
      char buf[768];
      int len = g_udp.read(buf, sizeof(buf) - 1);
      if (len > 0) {
        buf[len] = '\0';
        // 只接受拓竹打印机报文（过滤自身发出的 M-SEARCH 与无关 SSDP 设备）
        if (strstr(buf, "bambu.com") || strstr(buf, "bambulab")) {
          parsePacket(buf, g_udp.remoteIP(), out, count, maxCount);
        }
      }
    } else {
      delay(4);
    }
  }
  g_udp.stop();
  return count;
}

}  // namespace LanDiscovery
