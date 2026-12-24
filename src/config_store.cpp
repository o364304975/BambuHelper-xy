#include "config_store.h"
#include "config.h"
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace {

Preferences prefs;
AppConfig g_cfg;
SemaphoreHandle_t g_mutex = nullptr;

void clampConfig(AppConfig& c) {
  c.wifiSsid[sizeof(c.wifiSsid) - 1] = 0;
  c.wifiPass[sizeof(c.wifiPass) - 1] = 0;
  c.hostname[sizeof(c.hostname) - 1] = 0;
  c.staticIp[sizeof(c.staticIp) - 1] = 0;
  c.gateway[sizeof(c.gateway) - 1] = 0;
  c.subnet[sizeof(c.subnet) - 1] = 0;
  c.dns[sizeof(c.dns) - 1] = 0;

  if (c.subnet[0] == '\0') strlcpy(c.subnet, "255.255.255.0", sizeof(c.subnet));
  if (c.activePrinter >= MAX_PRINTERS) c.activePrinter = 0;
  if (c.brightness < 10) c.brightness = 10;
  if (c.brightness > 100) c.brightness = 100;
  if (c.theme > 3) c.theme = 0;
  if (c.rotateSec > 60) c.rotateSec = 60;
  if (c.rotateSec > 0 && c.rotateSec < 3) c.rotateSec = 3;
  if (c.hostname[0] == '\0') strlcpy(c.hostname, DEF_HOSTNAME, sizeof(c.hostname));

  if (c.timeFormat > 1) c.timeFormat = 0;
  if (c.dateFormat > 2) c.dateFormat = 0;
  if (c.nightStart > 23) c.nightStart = DEF_NIGHT_START;
  if (c.nightEnd > 23) c.nightEnd = DEF_NIGHT_END;
  if (c.nightBrightness < 5) c.nightBrightness = 5;
  if (c.nightBrightness > 100) c.nightBrightness = 100;
  if (c.screenFields > 0x0F) c.screenFields = 0x0F;
  if (c.progressStyle > 2) c.progressStyle = 1;
  if (c.ledFinish > 3) c.ledFinish = 1;
  if (c.ledError > 3) c.ledError = 3;
  if (c.ioBtnPin > MAX_GPIO_NUM) c.ioBtnPin = DEF_IO_BTN_PIN;
  if (c.ioLedPin > MAX_GPIO_NUM) c.ioLedPin = DEF_IO_LED_PIN;
  if (c.ioBuzzerPin > MAX_GPIO_NUM) c.ioBuzzerPin = DEF_IO_BUZZER_PIN;
  if (c.ledActiveLow > 1) c.ledActiveLow = DEF_LED_ACTIVE_LOW;
  if (c.ledBrightness > 100) c.ledBrightness = 100;   // 允许 0（关闭指示灯）
}

void fillDefaults(AppConfig& c) {
  memset(&c, 0, sizeof(c));
  strlcpy(c.hostname, DEF_HOSTNAME, sizeof(c.hostname));
  c.useStatic = false;
  strlcpy(c.subnet, "255.255.255.0", sizeof(c.subnet));
  c.activePrinter = 0;
  c.brightness = DEF_BRIGHTNESS;
  c.theme = DEF_THEME;
  c.rotateSec = DEF_ROTATE_SEC;
  c.timeFormat = 0;
  c.dateFormat = 0;
  c.standbyClock = true;
  c.nightStart = DEF_NIGHT_START;
  c.nightEnd = DEF_NIGHT_END;
  c.nightBrightness = DEF_NIGHT_BRI;
  c.screenFields = 0x0F;
  c.progressStyle = 1;
  c.ledFinish = 1;
  c.ledError = 3;
  c.buzzerOn = false;
  c.ioBtnPin = DEF_IO_BTN_PIN;
  c.ioLedPin = DEF_IO_LED_PIN;
  c.ioBuzzerPin = DEF_IO_BUZZER_PIN;
  c.ledActiveLow = DEF_LED_ACTIVE_LOW;
  c.ledBrightness = 100;
  c.autoOta = true;
}

void loadString(const char* key, char* dst, size_t dstSize) {
  String v = prefs.getString(key, "");
  if (v.length() == 0) return;
  strlcpy(dst, v.c_str(), dstSize);
}

void persist(const AppConfig& c) {
  if (!prefs.begin("bambu", false)) return;
  prefs.putString("ssid", c.wifiSsid);
  prefs.putString("pass", c.wifiPass);
  prefs.putString("host", c.hostname);
  prefs.putBool("usest", c.useStatic);
  prefs.putString("sip", c.staticIp);
  prefs.putString("gw", c.gateway);
  prefs.putString("mask", c.subnet);
  prefs.putString("dns", c.dns);
  prefs.putUChar("act", c.activePrinter);
  prefs.putUChar("bri", c.brightness);
  prefs.putUChar("theme", c.theme);
  prefs.putUShort("rot", c.rotateSec);
  prefs.putUChar("tfmt", c.timeFormat);
  prefs.putUChar("dfmt", c.dateFormat);
  prefs.putBool("sclk", c.standbyClock);
  prefs.putUChar("nstart", c.nightStart);
  prefs.putUChar("nend", c.nightEnd);
  prefs.putUChar("nbri", c.nightBrightness);
  prefs.putUChar("fields", c.screenFields);
  prefs.putUChar("pstyle", c.progressStyle);
  prefs.putUChar("ledf", c.ledFinish);
  prefs.putUChar("lede", c.ledError);
  prefs.putBool("buz", c.buzzerOn);
  prefs.putUChar("iobtn", c.ioBtnPin);
  prefs.putUChar("ioled", c.ioLedPin);
  prefs.putUChar("iobuz", c.ioBuzzerPin);
  prefs.putUChar("ledal", c.ledActiveLow);
  prefs.putUChar("ledbri", c.ledBrightness);
  prefs.putBool("autoOta", c.autoOta);
  prefs.end();
}

}  // namespace

void configStoreInit() {
  if (!g_mutex) g_mutex = xSemaphoreCreateMutex();

  fillDefaults(g_cfg);
  bool needIoMigrate = false;
  if (prefs.begin("bambu", true)) {
    loadString("ssid", g_cfg.wifiSsid, sizeof(g_cfg.wifiSsid));
    loadString("pass", g_cfg.wifiPass, sizeof(g_cfg.wifiPass));
    loadString("host", g_cfg.hostname, sizeof(g_cfg.hostname));
    g_cfg.useStatic = prefs.getBool("usest", false);
    loadString("sip", g_cfg.staticIp, sizeof(g_cfg.staticIp));
    loadString("gw", g_cfg.gateway, sizeof(g_cfg.gateway));
    loadString("mask", g_cfg.subnet, sizeof(g_cfg.subnet));
    loadString("dns", g_cfg.dns, sizeof(g_cfg.dns));
    g_cfg.activePrinter = prefs.getUChar("act", 0);
    g_cfg.brightness = prefs.getUChar("bri", DEF_BRIGHTNESS);
    g_cfg.theme = prefs.getUChar("theme", DEF_THEME);
    g_cfg.rotateSec = prefs.getUShort("rot", DEF_ROTATE_SEC);
    g_cfg.timeFormat = prefs.getUChar("tfmt", 0);
    g_cfg.dateFormat = prefs.getUChar("dfmt", 0);
    g_cfg.standbyClock = prefs.getBool("sclk", true);
    g_cfg.nightStart = prefs.getUChar("nstart", DEF_NIGHT_START);
    g_cfg.nightEnd = prefs.getUChar("nend", DEF_NIGHT_END);
    g_cfg.nightBrightness = prefs.getUChar("nbri", DEF_NIGHT_BRI);
    g_cfg.screenFields = prefs.getUChar("fields", 0x0F);
    g_cfg.progressStyle = prefs.getUChar("pstyle", 1);
    g_cfg.ledFinish = prefs.getUChar("ledf", 1);
    g_cfg.ledError = prefs.getUChar("lede", 3);
    g_cfg.buzzerOn = prefs.getBool("buz", false);
    g_cfg.ioBtnPin = prefs.getUChar("iobtn", DEF_IO_BTN_PIN);
    g_cfg.ioLedPin = prefs.getUChar("ioled", DEF_IO_LED_PIN);
    g_cfg.ioBuzzerPin = prefs.getUChar("iobuz", DEF_IO_BUZZER_PIN);
    g_cfg.ledActiveLow = prefs.getUChar("ledal", DEF_LED_ACTIVE_LOW);
    g_cfg.ledBrightness = prefs.getUChar("ledbri", 100);
    g_cfg.autoOta = prefs.getBool("autoOta", true);
    needIoMigrate = !prefs.getBool("iomig", false);
    prefs.end();
  }
  if (needIoMigrate) {
    // 旧版灯光 2 = 闪烁；新版 2 = 呼吸、3 = 快闪：升级后统一为 完成常亮 / 错误快闪
    g_cfg.ledFinish = 1;
    g_cfg.ledError = 3;
    if (prefs.begin("bambu", false)) {
      prefs.putBool("iomig", true);
      prefs.putUChar("ledf", g_cfg.ledFinish);
      prefs.putUChar("lede", g_cfg.ledError);
      prefs.end();
    }
  }
  clampConfig(g_cfg);
}

AppConfig getConfig() {
  AppConfig c;
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  c = g_cfg;
  if (g_mutex) xSemaphoreGive(g_mutex);
  return c;
}

void setConfig(const AppConfig& c) {
  AppConfig copy = c;
  clampConfig(copy);
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  g_cfg = copy;
  if (g_mutex) xSemaphoreGive(g_mutex);
  persist(copy);
}

void resetConfig() {
  AppConfig d;
  fillDefaults(d);
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
  g_cfg = d;
  if (g_mutex) xSemaphoreGive(g_mutex);
  if (prefs.begin("bambu", false)) {
    prefs.clear();
    prefs.end();
  }
}
