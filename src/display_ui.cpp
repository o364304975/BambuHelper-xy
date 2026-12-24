#include "display_ui.h"
#include "config.h"
#include "config_store.h"
#include "printer_store.h"
#include "printer_state.h"
#include "wifi_manager.h"
#include "ota_update.h"

#include <LovyanGFX.hpp>
#include <math.h>
#include <time.h>

// ============================ 显示驱动：ST7789 240x240 ============================
class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 _panel_instance;
  lgfx::Bus_SPI _bus_instance;

 public:
  LGFX() {
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host = SPI2_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;
      cfg.freq_read = 16000000;
      cfg.spi_3wire = true;
      cfg.use_lock = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = PIN_LCD_SCLK;
      cfg.pin_mosi = PIN_LCD_MOSI;
      cfg.pin_miso = -1;
      cfg.pin_dc = PIN_LCD_DC;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs = PIN_LCD_CS;
      cfg.pin_rst = PIN_LCD_RST;
      cfg.pin_busy = -1;
      cfg.memory_width = 240;
      cfg.memory_height = 240;
      cfg.panel_width = 240;
      cfg.panel_height = 240;
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      cfg.offset_rotation = 0;
      cfg.readable = false;
      cfg.invert = true;
      cfg.rgb_order = false;
      cfg.dlen_16bit = false;
      cfg.bus_shared = true;
      _panel_instance.config(cfg);
    }
    setPanel(&_panel_instance);
  }
};

namespace {

LGFX lcd;
lgfx::LGFX_Sprite canvas(&lcd);   // 全屏离屏缓冲（优先放 PSRAM），整帧推送避免闪烁
bool g_blReady = false;           // 屏幕背光 PWM 是否就绪（独立用 LEDC 控制，避免 LovyanGFX 背光无输出）
uint8_t g_blPin = PIN_LCD_BL;      // 当前背光引脚
lgfx::LovyanGFX* g = &lcd;        // 当前绘制目标：canvas 可用时指向离屏缓冲
bool g_useCanvas = false;

// ============================ 字体 ============================
const lgfx::IFont* const FCN = &lgfx::fonts::efontCN_16;             // 中文 16px
const lgfx::IFont* const FBIG = &lgfx::fonts::FreeSansBold24pt7b;    // 大号数字
const lgfx::IFont* const FMED = &lgfx::fonts::FreeSansBold18pt7b;    // 中号数字 / IP
const lgfx::IFont* const FSM = &lgfx::fonts::FreeSans9pt7b;          // 小号字母数字

// ============================ 颜色（RGB565） ============================
constexpr uint16_t col(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
constexpr uint16_t C_BG = col(11, 15, 20);
constexpr uint16_t C_CARD = col(24, 31, 41);
constexpr uint16_t C_CARD2 = col(40, 52, 68);
constexpr uint16_t C_TEXT = col(232, 238, 246);
constexpr uint16_t C_MUTED = col(138, 151, 168);
constexpr uint16_t C_LINE = col(46, 58, 74);
constexpr uint16_t C_DANGER = col(244, 67, 54);
constexpr uint16_t C_WARN = col(255, 179, 0);
constexpr uint16_t C_OK = col(0, 200, 83);
constexpr uint16_t C_PILL_DARK = col(8, 14, 12);

uint16_t rgbTo565(uint32_t rgb) {
  return col((uint8_t)((rgb >> 16) & 0xFF), (uint8_t)((rgb >> 8) & 0xFF), (uint8_t)(rgb & 0xFF));
}

uint16_t themeColor(uint8_t theme) {
  switch (theme) {
    case 1: return col(41, 121, 255);
    case 2: return col(255, 109, 0);
    case 3: return col(170, 0, 255);
    default: return C_OK;
  }
}

uint16_t stateColor(const char* s, uint16_t accent) {
  if (!s) return col(100, 110, 125);
  if (!strcmp(s, "PAUSE")) return C_WARN;
  if (!strcmp(s, "FINISH")) return C_OK;
  if (!strcmp(s, "FAILED")) return C_DANGER;
  if (!strcmp(s, "IDLE") || !strcmp(s, "OFFLINE")) return col(100, 110, 125);
  if (!strcmp(s, "PREPARE") || !strcmp(s, "SLICING")) return col(41, 182, 246);
  return accent;
}

// ============================ 屏幕状态 ============================
enum class Scr : uint8_t { Splash, WifiConn, Ap, PrinterConn, Dash };
// 仪表盘模式：0 日期时间  1 单台打印中（含 AMS）  2 两台打印中（上下分屏）
const uint8_t MODE_CLOCK = 0;
const uint8_t MODE_SINGLE = 1;
const uint8_t MODE_SPLIT = 2;

Scr g_scr = Scr::Splash;
uint8_t g_mode = 255;
uint32_t g_lastDrawMs = 0;
uint32_t g_bootMs = 0;
int g_lastBrightness = -1;
bool g_forceFull = true;
uint32_t g_cfgSig = 0;
uint32_t g_lastSig = 0;
char g_clockKey[32] = "";

// IO（按钮 / 指示灯 / 蜂鸣器）与告警状态
uint8_t g_pinBtn = DEF_IO_BTN_PIN;
uint8_t g_pinLed = DEF_IO_LED_PIN;
uint8_t g_pinBuz = DEF_IO_BUZZER_PIN;
bool g_ioReady = false;
uint8_t g_ledActiveLow = DEF_LED_ACTIVE_LOW;
uint8_t g_ledBri = 100;
int g_lastLedDuty = -1;

// 手工切换画面：0 自动（按打印状态） 1 日期时间 2+ 已绑定打印机（按槽位顺序）
uint8_t g_page = 0;

// 触摸按钮（TTP223）：短按翻页，长按调节指示灯亮度（松开后保存到 NVS），快速连点 8 次重新配网
bool g_btnRawLast = false;
bool g_btnDown = false;        // 消抖后的按下状态
bool g_btnLong = false;        // 本次按下已进入长按
uint32_t g_btnRawAt = 0;
uint32_t g_btnDownAt = 0;
uint32_t g_btnStepAt = 0;
bool g_briAdj = false;         // 是否正在长按调节亮度（亮度 0 为有效值，需单独标志）
uint8_t g_briAdjust = 0;       // 长按调节中的临时亮度 0~100
uint8_t g_clickCount = 0;      // 快速连点计数（进入重新配网模式用）
uint32_t g_clickFirstMs = 0;   // 本轮连点第一次点击的时间
const uint8_t BTN_PROVISION_CLICKS = 8;                 // 连点 8 次进入重新配网模式
const uint32_t BTN_CLICK_WINDOW_MS = 6000UL;            // 8 次点击需在 6 秒内完成

// 屏幕底部提示条（长按调节亮度时显示，如「指示灯亮度 50%」）
char g_toastTxt[32] = "";
uint32_t g_toastUntil = 0;
bool g_toastWas = false;

// Web 测试覆盖（/api/io/test）：临时预览指示灯模式 / 亮度，或单独触发蜂鸣器
bool g_prevLed = false;
uint8_t g_prevLedMode = 0;
uint8_t g_prevLedBri = 100;
uint32_t g_prevLedUntil = 0;

// OTA 固件升级进度画面状态
bool g_otaWas = false;          // 上一轮是否处于升级画面
int g_otaLastPct = -1;          // 上次绘制的进度百分比
uint8_t g_otaPhase = 255;       // 上次绘制的阶段（0 准备 / 1 下载写入 / 2 完成重启）
uint32_t g_otaDrawMs = 0;       // 上次绘制时间（限帧，避免进度刷新过频）
String g_otaVer;                // 升级目标版本

// 完成 / 错误告警状态
uint8_t g_prevKind[MAX_PRINTERS] = {0};
bool g_alertErr = false;
bool g_alertFin = false;

uint8_t g_beepLeft = 0;
uint8_t g_beepPhase = 0;
bool g_beepTest = false;
uint16_t g_beepOnMs = 0;
uint16_t g_beepOffMs = 0;
uint32_t g_beepAt = 0;

// ============================ 基础绘制 ============================
void drawTxtScaled(const char* s, int x, int y, uint16_t fg, uint16_t bg, const lgfx::IFont* font,
                   lgfx::textdatum_t datum, float scale) {
  g->setFont(font);
  g->setTextSize(scale);
  g->setTextDatum(datum);
  g->setTextColor(fg, bg);
  g->drawString(s, x, y);
}
void drawTxt(const char* s, int x, int y, uint16_t fg, uint16_t bg, const lgfx::IFont* font,
             lgfx::textdatum_t datum) {
  drawTxtScaled(s, x, y, fg, bg, font, datum, 1.0f);
}

// 屏幕底部提示条（覆盖在当前画面最上层，显示约 1.6 秒）
void drawToast(const char* txt) {
  g->setFont(FCN);
  g->setTextSize(1);
  int tw = (int)g->textWidth(txt);
  int w = tw + 30;
  if (w > 224) w = 224;
  int x = (240 - w) / 2;
  g->fillRoundRect(x, 200, w, 30, 15, C_CARD2);
  g->drawRoundRect(x, 200, w, 30, 15, C_LINE);
  drawTxt(txt, 120, 215, C_TEXT, C_CARD2, FCN, lgfx::textdatum_t::middle_center);
}

// ============================ 帧绘制（离屏画布 -> 整帧推送） ============================
void frameBegin() {
  g = g_useCanvas ? (lgfx::LovyanGFX*)&canvas : (lgfx::LovyanGFX*)&lcd;
  if (!g_useCanvas) lcd.startWrite();
  g->fillScreen(C_BG);
}
void frameEnd() {
  if (g_useCanvas) canvas.pushSprite(&lcd, 0, 0);
  else lcd.endWrite();
}

// 调用前需先 g->setFont(...)，按宽度截断并追加 ".."（始终按 1 倍字号测量）
String fitStr(String s, int maxW) {
  g->setTextSize(1);
  if ((int)g->textWidth(s.c_str()) <= maxW) return s;
  const char* dots = "..";
  while (s.length() > 0) {
    String t = s + dots;
    if ((int)g->textWidth(t.c_str()) <= maxW) return t;
    int i = (int)s.length() - 1;
    while (i > 0 && (((uint8_t)s[i]) & 0xC0) == 0x80) i--;
    s.remove(i);
  }
  return String(dots);
}

String fmtClockTime(const struct tm& t, uint8_t fmt) {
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

String fmtClockDate(const struct tm& t, uint8_t fmt) {
  char b[24];
  if (fmt == 1) snprintf(b, sizeof(b), "%02d/%02d", t.tm_mon + 1, t.tm_mday);
  else if (fmt == 2) snprintf(b, sizeof(b), "%02d/%02d", t.tm_mday, t.tm_mon + 1);
  else snprintf(b, sizeof(b), "%04d-%02d-%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
  return String(b);
}

void backlightInit(uint8_t pin) {
  if (g_blReady) ledcDetach(g_blPin);
  g_blPin = pin;
  pinMode(pin, OUTPUT);
  g_blReady = ledcAttachChannel(pin, 20000, 10, 0);   // 背光 PWM：20kHz / 10bit / 通道 0
  if (!g_blReady) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH);
  }
  Serial.printf("[LCD] 背光 PWM：GPIO%u（%s）\n", (unsigned)pin, g_blReady ? "LEDC 20kHz/10bit" : "仅开关（PWM 初始化失败）");
}

// 亮度 0~100：0 = 完全熄灭（duty 0），100 = 最亮（duty 1023），线性 10bit PWM；不再强制最低 5%
void applyBrightnessValue(uint8_t percent) {
  if (percent > 100) percent = 100;
  uint16_t duty = (uint16_t)((uint32_t)percent * 1023u / 100u);   // 10bit：0~1023
  if (g_blReady) {
    ledcWrite(g_blPin, duty);
  } else {
    digitalWrite(g_blPin, percent > 0 ? HIGH : LOW);
  }
  g_lastBrightness = percent;
  Serial.printf("[LCD] 屏幕亮度 %u%%（背光 GPIO%u duty=%u/1023）\n", (unsigned)percent, (unsigned)g_blPin, (unsigned)duty);
}

// 根据当前时间计算实际亮度（夜间时间段内使用夜间亮度）
uint8_t effectiveBrightness(const AppConfig& cfg, const struct tm* t) {
  uint8_t b = cfg.brightness;
  if (t && cfg.nightStart != cfg.nightEnd) {
    int h = t->tm_hour;
    bool night;
    if (cfg.nightStart < cfg.nightEnd) night = (h >= cfg.nightStart && h < cfg.nightEnd);
    else night = (h >= cfg.nightStart || h < cfg.nightEnd);
    if (night) b = cfg.nightBrightness;
  }
  return b;
}

uint32_t cfgSignature(const AppConfig& c) {
  uint32_t h = 2166136261u;
  uint32_t vals[] = {c.theme, c.progressStyle, c.timeFormat, c.dateFormat,
                     c.brightness, c.nightBrightness, c.nightStart, c.nightEnd,
                     c.ledFinish, c.ledError, (uint32_t)c.buzzerOn};
  for (size_t i = 0; i < sizeof(vals) / sizeof(vals[0]); i++) {
    h ^= vals[i];
    h *= 16777619u;
  }
  return h;
}

uint32_t mixHash(uint32_t h, uint32_t v) { h ^= v; h *= 16777619u; return h; }
uint32_t strHash(uint32_t h, const char* s) {
  if (!s) return mixHash(h, 0xFFFFFFFFu);
  while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; }
  return mixHash(h, 0xA5A5A5u);
}
// 画面内容签名：内容未变则跳过重绘，进一步消除无谓刷新
uint32_t dashSig(uint32_t mode, const AppConfig& cfg, const PrinterConfig* pcs, const PrinterState* sts) {
  uint32_t h = 2166136261u;
  h = mixHash(h, mode);
  h = mixHash(h, cfgSignature(cfg));
  for (int i = 0; i < MAX_PRINTERS; i++) {
    const PrinterState& st = sts[i];
    h = mixHash(h, (uint32_t)st.mqttConnected);
    h = mixHash(h, (uint32_t)st.hasReport);
    h = strHash(h, st.gcodeState);
    h = mixHash(h, (uint32_t)constrain(st.progress, 0, 100));
    h = mixHash(h, (uint32_t)lroundf(st.nozzleTemp));
    h = mixHash(h, (uint32_t)lroundf(st.nozzleTarget));
    h = mixHash(h, (uint32_t)lroundf(st.bedTemp));
    h = mixHash(h, (uint32_t)lroundf(st.bedTarget));
    h = mixHash(h, (uint32_t)st.layerNum);
    h = mixHash(h, (uint32_t)st.totalLayers);
    h = mixHash(h, (uint32_t)(st.remainingMin + 1));
    h = strHash(h, st.subtask);
    h = strHash(h, pcs[i].name);
    h = mixHash(h, (uint32_t)st.amsTemp);
    h = mixHash(h, (uint32_t)st.amsHumidity);
    h = mixHash(h, (uint32_t)st.amsUnits);
    for (int u = 0; u < AMS_MAX_UNITS; u++) h = mixHash(h, st.amsSlots[u]);
    for (int t = 0; t < AMS_MAX_TRAYS; t++) {
      const AmsTray& tr = st.trays[t];
      h = mixHash(h, tr.present ? 1u : 0u);
      if (tr.present) {
        h = mixHash(h, tr.color);
        h = mixHash(h, (uint32_t)(tr.remain + 2));
        h = strHash(h, tr.type);
      }
    }
  }
  return h;
}

// 正在打印（作业进行中，含暂停 / 准备 / 切片；不含完成、失败、空闲）
bool stateIsPrinting(const char* raw) {
  if (!raw) return false;
  return !strcmp(raw, "RUNNING") || !strcmp(raw, "PAUSE") ||
         !strcmp(raw, "PREPARE") || !strcmp(raw, "SLICING");
}

// 预计打印结束时间（本地时间 + 剩余分钟）：如 "22:15结束"；未在对时 / 无剩余时间时返回空
String printEndText(const PrinterState& st) {
  if (st.remainingMin <= 0 || !stateIsPrinting(st.gcodeState)) return String();
  struct tm t;
  if (!getLocalTime(&t, 0)) return String();
  int mins = (t.tm_hour * 60 + t.tm_min + st.remainingMin) % 1440;
  char b[24];
  snprintf(b, sizeof(b), "%02d:%02d结束", mins / 60, mins % 60);
  return String(b);
}

uint8_t countBound() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
    if (isPrinterBound(i)) n++;
  }
  return n;
}

// ============================ 日期时间画面（都没有打印时） ============================
void renderClock(const AppConfig& cfg, const struct tm& t, bool timeOk) {
  uint16_t accent = themeColor(cfg.theme);
  g->fillScreen(C_BG);

  String tmStr = timeOk ? fmtClockTime(t, cfg.timeFormat) : String("--:--");
  const lgfx::IFont* tf = (timeOk && cfg.timeFormat == 1) ? FMED : FBIG;
  g->setFont(tf);
  String tmFit = fitStr(tmStr, 224);
  drawTxt(tmFit.c_str(), 120, 102, accent, C_BG, tf, lgfx::textdatum_t::middle_center);

  static const char* kWeek[] = {"周日", "周一", "周二", "周三", "周四", "周五", "周六"};
  String dateLine;
  if (timeOk) {
    dateLine = fmtClockDate(t, cfg.dateFormat) + "  " +
               kWeek[(t.tm_wday >= 0 && t.tm_wday < 7) ? t.tm_wday : 0];
  } else {
    dateLine = "等待 NTP 对时";
  }
  g->setFont(FCN);
  dateLine = fitStr(dateLine, 224);
  drawTxt(dateLine.c_str(), 120, 158, timeOk ? C_TEXT : C_MUTED, C_BG, FCN,
          lgfx::textdatum_t::middle_center);
}

// ============================ 单台打印中（全屏 + AMS） ============================
void drawSingle(const PrinterState& st, const PrinterConfig& pc, const AppConfig& cfg, uint16_t accent) {
  // ---- 顶部：打印机名称 + 状态 / 进度 ----
  g->fillRect(0, 0, 240, 28, C_BG);
  g->setFont(FCN);
  String nm = fitStr(String(pc.name), 122);
  drawTxt(nm.c_str(), 10, 14, accent, C_BG, FCN, lgfx::textdatum_t::middle_left);

  char right[48];
  snprintf(right, sizeof(right), "%s %d%%", stateToChinese(st.gcodeState), constrain(st.progress, 0, 100));
  g->setFont(FCN);
  String rs = fitStr(String(right), 90);
  drawTxt(rs.c_str(), 230, 14, stateColor(st.gcodeState, accent), C_BG, FCN, lgfx::textdatum_t::middle_right);

  // ---- 打印模型名称 + 预计打印结束时间 ----
  g->fillRect(0, 28, 240, 26, C_BG);
  drawTxt("模型", 10, 32, C_MUTED, C_BG, FCN, lgfx::textdatum_t::top_left);
  g->setFont(FCN);
  g->setTextSize(1);
  String endTxt = printEndText(st);
  int endW = endTxt.length() ? (int)g->textWidth(endTxt.c_str()) : 0;
  int modelW = (endW > 0) ? (234 - 46 - endW - 6) : 188;
  if (modelW < 40) modelW = 40;
  String model = (st.subtask[0] != '\0') ? String(st.subtask) : String("--");
  model = fitStr(model, modelW);
  drawTxt(model.c_str(), 46, 32, C_TEXT, C_BG, FCN, lgfx::textdatum_t::top_left);
  if (endW > 0) {
    drawTxt(endTxt.c_str(), 234, 32, accent, C_BG, FCN, lgfx::textdatum_t::top_right);
  }

  // ---- 温度（喷嘴 / 热床 / 腔体三列等宽同一排）+ 进度条 ----
  g->fillRoundRect(6, 54, 228, 64, 10, C_CARD);
  char buf[32];
  const int colW = 76;   // 228 / 3，平均分配
  // 第 1 列：喷嘴
  int cx = 6 + colW / 2;
  drawTxt("喷嘴", cx, 58, C_MUTED, C_CARD, FCN, lgfx::textdatum_t::top_center);
  bool nHot = st.nozzleTarget > 0 && fabsf(st.nozzleTemp - st.nozzleTarget) <= 3.0f;
  snprintf(buf, sizeof(buf), "%.0f/%.0f°C", st.nozzleTemp, st.nozzleTarget);
  g->setFont(FCN);
  g->setTextSize(1);
  if ((int)g->textWidth(buf) > colW - 2) snprintf(buf, sizeof(buf), "%.0f/%.0f°", st.nozzleTemp, st.nozzleTarget);
  String t1 = fitStr(String(buf), colW - 2);
  drawTxt(t1.c_str(), cx, 76, nHot ? accent : C_TEXT, C_CARD, FCN, lgfx::textdatum_t::top_center);

  // 第 2 列：热床
  cx = 6 + colW + colW / 2;
  drawTxt("热床", cx, 58, C_MUTED, C_CARD, FCN, lgfx::textdatum_t::top_center);
  bool bHot = st.bedTarget > 0 && fabsf(st.bedTemp - st.bedTarget) <= 3.0f;
  snprintf(buf, sizeof(buf), "%.0f/%.0f°C", st.bedTemp, st.bedTarget);
  g->setFont(FCN);
  g->setTextSize(1);
  if ((int)g->textWidth(buf) > colW - 2) snprintf(buf, sizeof(buf), "%.0f/%.0f°", st.bedTemp, st.bedTarget);
  String t2 = fitStr(String(buf), colW - 2);
  drawTxt(t2.c_str(), cx, 76, bHot ? accent : C_TEXT, C_CARD, FCN, lgfx::textdatum_t::top_center);

  // 第 3 列：腔体（部分机型无腔体传感器，未上报时显示 --）
  cx = 6 + colW * 2 + colW / 2;
  drawTxt("腔体", cx, 58, C_MUTED, C_CARD, FCN, lgfx::textdatum_t::top_center);
  if (st.chamberTemp > 0.5f) snprintf(buf, sizeof(buf), "%.0f°C", st.chamberTemp);
  else strlcpy(buf, "--", sizeof(buf));
  drawTxt(buf, cx, 76, C_TEXT, C_CARD, FCN, lgfx::textdatum_t::top_center);

  int bh = (cfg.progressStyle == 2) ? 10 : 8;
  const int bx = 16, by = 102, bw = 146;
  g->fillRoundRect(bx, by, bw, bh, bh / 2, C_CARD2);
  int fw = bw * constrain(st.progress, 0, 100) / 100;
  if (fw > 0) {
    if (fw < bh) g->fillRect(bx, by, fw, bh, accent);
    else g->fillRoundRect(bx, by, fw, bh, bh / 2, accent);
  }
  // 打印层数（进度条右侧）
  char layerTxt[24];
  if (st.totalLayers > 0) snprintf(layerTxt, sizeof(layerTxt), "层 %d/%d", st.layerNum, st.totalLayers);
  else strlcpy(layerTxt, "层 --", sizeof(layerTxt));
  drawTxt(layerTxt, 233, 102 + bh / 2, accent, C_CARD, FCN, lgfx::textdatum_t::middle_right);

  // ---- AMS 耗材信息（1 台 AMS 显示 4 槽详情；多台 AMS 每个单元一行色块） ----
  g->fillRoundRect(6, 122, 228, 112, 10, C_CARD);
  bool anyTray = false;
  for (int i = 0; i < AMS_MAX_TRAYS; i++) {
    if (st.trays[i].present) anyTray = true;
  }
  int units = st.amsUnits;
  if (units <= 0 && anyTray) units = 1;
  if (units > AMS_MAX_UNITS) units = AMS_MAX_UNITS;

  char head[32];
  int maxSlots = 4;
  for (int u = 0; u < units && u < AMS_MAX_UNITS; u++) {
    int n = (int)st.amsSlots[u];
    if (n < 4) n = 4;
    if (n > AMS_MAX_SLOTS) n = AMS_MAX_SLOTS;
    if (n > maxSlots) maxSlots = n;
  }
  if (units > 1) snprintf(head, sizeof(head), "AMS 耗材 ×%d", units);
  else strlcpy(head, "AMS 耗材", sizeof(head));
  drawTxt(head, 16, 126, C_MUTED, C_CARD, FCN, lgfx::textdatum_t::top_left);

  if (!anyTray) {
    drawTxt(units > 0 ? "AMS 槽位均为空" : "未检测到 AMS 耗材", 120, 180, C_MUTED, C_CARD, FCN,
            lgfx::textdatum_t::middle_center);
    return;
  }
  snprintf(buf, sizeof(buf), "%d°C %d%%", st.amsTemp, st.amsHumidity);
  drawTxt(buf, 230, 126, C_MUTED, C_CARD, FCN, lgfx::textdatum_t::top_right);

  // 多台 AMS，或单台多槽（AMS 3H 支持 9 盘料）：每台一行色块，按实际槽位数排布
  if (units > 1 || maxSlots > 4) {
    int rows = (units > 1) ? units : 1;
    bool detail = (units == 1);
    int rowArea = detail ? 20 : 84;
    int rowH = rowArea / rows;
    if (rowH > 16) rowH = 16;
    if (rowH < 9) rowH = 9;
    for (int u = 0; u < rows && u < AMS_MAX_UNITS; u++) {
      int n = (int)st.amsSlots[u];
      if (n < 4) n = 4;
      if (n > AMS_MAX_SLOTS) n = AMS_MAX_SLOTS;
      int top = 144 + u * rowH;
      char lb[10];
      snprintf(lb, sizeof(lb), "AMS%d", u + 1);
      // AMS 标签字号缩小为原来的一半，避免与右侧耗材色块重叠
      drawTxtScaled(lb, 10, top + rowH / 2, C_MUTED, C_CARD, FSM, lgfx::textdatum_t::middle_left, 0.5f);
      const int x0 = 42, x1 = 227, gap = 2;
      int cw = (x1 - x0 - (n - 1) * gap) / n;
      int ch = rowH - 5;
      if (ch < 6) ch = 6;
      int cy = top + (rowH - ch) / 2;
      for (int t = 0; t < n; t++) {
        const AmsTray& tr = st.trays[u * AMS_MAX_SLOTS + t];
        int cx = x0 + t * (cw + gap);
        g->fillRoundRect(cx, cy, cw, ch, 3, C_CARD2);
        if (tr.present) {
          uint16_t tc = rgbTo565(tr.color);
          int fillW = (tr.remain >= 0) ? (cw * constrain(tr.remain, 0, 100) / 100) : cw;
          if (fillW < 3) fillW = 3;
          g->fillRoundRect(cx, cy, fillW, ch, 3, tc);
        }
        g->drawRoundRect(cx, cy, cw, ch, 3, col(70, 84, 100));
      }
    }
    if (detail) {
      // 单台多槽（AMS 3H 9 盘料）：下方两列文字明细 "1 PLA 65%"
      int n = (int)st.amsSlots[0];
      if (n < 4) n = 4;
      if (n > AMS_MAX_SLOTS) n = AMS_MAX_SLOTS;
      int perCol = (n + 1) / 2;
      const int y0 = 166;
      int rowh = (230 - y0) / perCol;
      if (rowh > 16) rowh = 16;
      g->setFont(FSM);
      for (int t = 0; t < n; t++) {
        const AmsTray& tr = st.trays[t];
        int cc = t / perCol, rr = t % perCol;
        int x = 14 + cc * 110;
        int y = y0 + rr * rowh;
        char line[28];
        if (tr.present) {
          if (tr.remain >= 0) snprintf(line, sizeof(line), "%d %s %d%%", t + 1, tr.type, constrain(tr.remain, 0, 100));
          else snprintf(line, sizeof(line), "%d %s --", t + 1, tr.type);
        } else {
          snprintf(line, sizeof(line), "%d --", t + 1);
        }
        drawTxt(line, x, y, tr.present ? C_TEXT : C_MUTED, C_CARD, FSM, lgfx::textdatum_t::top_left);
      }
    }
    return;
  }

  // 单台 4 槽 AMS：4 槽详情
  for (int i = 0; i < 4; i++) {
    int top = 146 + i * 22;
    const AmsTray& t = st.trays[i];
    if (!t.present) {
      char empty[24];
      snprintf(empty, sizeof(empty), "槽位 %d 空", i + 1);
      drawTxt(empty, 16, top + 11, C_MUTED, C_CARD, FCN, lgfx::textdatum_t::middle_left);
      continue;
    }
    g->fillRoundRect(14, top + 3, 16, 16, 4, rgbTo565(t.color));
    g->drawRoundRect(14, top + 3, 16, 16, 4, col(78, 92, 110));

    g->setFont(FCN);
    String ty = fitStr((t.type[0] != '\0') ? String(t.type) : String("--"), 68);
    drawTxt(ty.c_str(), 36, top + 2, C_TEXT, C_CARD, FCN, lgfx::textdatum_t::top_left);

    const int ax = 110, ay = top + 7, aw = 72, ah = 8;
    g->fillRoundRect(ax, ay, aw, ah, 4, C_CARD2);
    int rem = constrain(t.remain, 0, 100);
    int fw2 = (t.remain > 0) ? aw * rem / 100 : 0;
    if (fw2 > 0) {
      if (fw2 < ah) g->fillRect(ax, ay, fw2, ah, accent);
      else g->fillRoundRect(ax, ay, fw2, ah, 4, accent);
    }
    char pb[12];
    if (t.remain >= 0) snprintf(pb, sizeof(pb), "%d%%", constrain(t.remain, 0, 100));
    else strlcpy(pb, "--", sizeof(pb));
    drawTxt(pb, 230, top + 2, C_TEXT, C_CARD, FCN, lgfx::textdatum_t::top_right);
  }
}

// ============================ 两台都在打印（上下分屏） ============================
void drawHalf(const PrinterState& st, const PrinterConfig& pc, const AppConfig& cfg, int y0, uint16_t accent) {
  g->fillRect(0, y0, 240, 120, C_BG);
  g->fillRoundRect(6, y0 + 4, 228, 112, 10, C_CARD);

  // 打印机名称 + 状态 / 进度
  g->setFont(FCN);
  String nm = fitStr(String(pc.name), 120);
  drawTxt(nm.c_str(), 14, y0 + 9, accent, C_CARD, FCN, lgfx::textdatum_t::top_left);

  char right[48];
  snprintf(right, sizeof(right), "%s %d%%", stateToChinese(st.gcodeState), constrain(st.progress, 0, 100));
  g->setFont(FCN);
  String rs = fitStr(String(right), 88);
  drawTxt(rs.c_str(), 226, y0 + 9, stateColor(st.gcodeState, accent), C_CARD, FCN, lgfx::textdatum_t::top_right);

  // 模型名称 + 预计打印结束时间
  drawTxt("模型", 14, y0 + 31, C_MUTED, C_CARD, FCN, lgfx::textdatum_t::top_left);
  g->setFont(FCN);
  g->setTextSize(1);
  String endTxt = printEndText(st);
  int endW = endTxt.length() ? (int)g->textWidth(endTxt.c_str()) : 0;
  int modelW = (endW > 0) ? (234 - 46 - endW - 6) : 180;
  if (modelW < 40) modelW = 40;
  String model = (st.subtask[0] != '\0') ? String(st.subtask) : String("--");
  model = fitStr(model, modelW);
  drawTxt(model.c_str(), 46, y0 + 31, C_TEXT, C_CARD, FCN, lgfx::textdatum_t::top_left);
  if (endW > 0) {
    drawTxt(endTxt.c_str(), 234, y0 + 31, accent, C_CARD, FCN, lgfx::textdatum_t::top_right);
  }

  // 喷嘴 / 热床温度
  char tb[48];
  snprintf(tb, sizeof(tb), "喷嘴 %.0f/%.0f° 热床 %.0f/%.0f°",
           st.nozzleTemp, st.nozzleTarget, st.bedTemp, st.bedTarget);
  g->setFont(FCN);
  String ts = fitStr(String(tb), 212);
  drawTxt(ts.c_str(), 14, y0 + 53, C_TEXT, C_CARD, FCN, lgfx::textdatum_t::top_left);

  // 打印层数
  char lyr[24];
  if (st.totalLayers > 0) snprintf(lyr, sizeof(lyr), "层 %d/%d", st.layerNum, st.totalLayers);
  else strlcpy(lyr, "层 --", sizeof(lyr));
  drawTxt(lyr, 14, y0 + 70, accent, C_CARD, FCN, lgfx::textdatum_t::top_left);

  // 进度条
  int bh = (cfg.progressStyle == 2) ? 12 : 9;
  const int bx = 14, by = y0 + 92, bw = 212;
  g->fillRoundRect(bx, by, bw, bh, bh / 2, C_CARD2);
  int fw = bw * constrain(st.progress, 0, 100) / 100;
  if (fw > 0) {
    if (fw < bh) g->fillRect(bx, by, fw, bh, accent);
    else g->fillRoundRect(bx, by, fw, bh, bh / 2, accent);
  }
}

// ============================ OTA 固件升级进度画面 ============================
void renderOtaProgress(const AppConfig& cfg, int pct, const String& ver) {
  uint16_t accent = themeColor(cfg.theme);
  g->fillScreen(C_BG);

  drawTxt("固件升级中", 120, 12, accent, C_BG, FCN, lgfx::textdatum_t::top_center);

  char vb[48];
  if (ver.length() > 0) snprintf(vb, sizeof(vb), "v%s → v%s", FW_VERSION, ver.c_str());
  else snprintf(vb, sizeof(vb), "当前版本 v%s", FW_VERSION);
  g->setFont(FCN);
  String vs = fitStr(String(vb), 220);
  drawTxt(vs.c_str(), 120, 40, C_TEXT, C_BG, FCN, lgfx::textdatum_t::top_center);

  // 百分比大字
  char pb[12];
  if (pct >= 100) strlcpy(pb, "100%", sizeof(pb));
  else snprintf(pb, sizeof(pb), "%d%%", pct);
  const lgfx::IFont* pfar = (pct >= 100) ? FMED : FBIG;   // 100% 三位数用中号字，避免超出屏幕
  g->setFont(pfar);
  g->setTextSize(1);
  if ((int)g->textWidth(pb) > 216) pfar = FMED;
  drawTxt(pb, 120, 106, accent, C_BG, pfar, lgfx::textdatum_t::middle_center);

  // 进度条
  const int bx = 20, by = 148, bw = 200, bh = 14;
  g->fillRoundRect(bx, by, bw, bh, bh / 2, C_CARD2);
  int fw = bw * constrain(pct, 0, 100) / 100;
  if (fw > 0) {
    if (fw < bh) g->fillRect(bx, by, fw, bh, accent);
    else g->fillRoundRect(bx, by, fw, bh, bh / 2, accent);
  }

  const char* phase = (pct >= 100) ? "升级完成，正在重启..." : (pct <= 0 ? "正在准备升级..." : "正在下载并写入固件...");
  drawTxt(phase, 120, 178, C_TEXT, C_BG, FCN, lgfx::textdatum_t::top_center);
  drawTxt("升级过程中请勿断电", 120, 208, C_WARN, C_BG, FCN, lgfx::textdatum_t::top_center);
}

// ============================ 非仪表盘屏幕 ============================
void renderSplash() {
  uint16_t accent = themeColor(getConfig().theme);
  g->fillScreen(C_BG);
  drawTxt("BambuHelper", 120, 86, accent, C_BG, FMED, lgfx::textdatum_t::top_center);
  drawTxt("中文版", 120, 124, C_TEXT, C_BG, FCN, lgfx::textdatum_t::top_center);
  drawTxt("3D 打印机状态监视器", 120, 156, C_MUTED, C_BG, FCN, lgfx::textdatum_t::top_center);
  drawTxt("v" FW_VERSION, 120, 190, C_MUTED, C_BG, FSM, lgfx::textdatum_t::top_center);
}

void renderWifiConnecting(const AppConfig& cfg) {
  uint16_t accent = themeColor(cfg.theme);
  g->fillScreen(C_BG);
  drawTxt("正在连接 WiFi", 120, 68, C_TEXT, C_BG, FCN, lgfx::textdatum_t::top_center);
  g->setFont(FCN);
  String s = fitStr(String(cfg.wifiSsid), 220);
  drawTxt(s.c_str(), 120, 102, accent, C_BG, FCN, lgfx::textdatum_t::top_center);
  drawTxt("请稍候...", 120, 138, C_MUTED, C_BG, FCN, lgfx::textdatum_t::top_center);
  drawTxt("连接失败将自动开启配网热点", 120, 194, C_MUTED, C_BG, FCN, lgfx::textdatum_t::top_center);
}

void renderApScreen() {
  uint16_t accent = themeColor(getConfig().theme);
  g->fillScreen(C_BG);

  drawTxt("配网模式", 120, 14, accent, C_BG, FCN, lgfx::textdatum_t::top_center);
  drawTxt("请连接以下 WiFi 热点", 120, 46, C_MUTED, C_BG, FCN, lgfx::textdatum_t::top_center);

  g->setFont(FCN);
  String ssid = fitStr(WifiManager::apSsid(), 226);
  drawTxt(ssid.c_str(), 120, 68, accent, C_BG, FCN, lgfx::textdatum_t::top_center);

  drawTxt("密码: " AP_PASSWORD, 120, 94, C_TEXT, C_BG, FCN, lgfx::textdatum_t::top_center);

  g->fillRect(30, 121, 180, 1, C_LINE);

  drawTxt("连接热点后自动弹出配网页", 120, 130, C_MUTED, C_BG, FCN, lgfx::textdatum_t::top_center);
  drawTxt(AP_DEFAULT_IP, 120, 156, accent, C_BG, FMED, lgfx::textdatum_t::top_center);
  drawTxt("配置 WiFi 并绑定打印机", 120, 200, C_MUTED, C_BG, FCN, lgfx::textdatum_t::top_center);
  drawTxt("未弹出请用浏览器打开以上地址", 120, 220, C_MUTED, C_BG, FCN, lgfx::textdatum_t::top_center);
}

// 尚未绑定任何打印机：只显示标题胶囊 + 提示 + 本机 IP
void renderUnbound(const AppConfig& cfg) {
  uint16_t accent = themeColor(cfg.theme);
  const uint16_t pillBg = col(30, 42, 58);
  g->fillScreen(C_BG);

  const char* title = "尚未绑定打印机";
  g->setFont(FCN);
  int tw = (int)g->textWidth(title);
  int pillW = tw + 32;
  if (pillW > 220) pillW = 220;
  int px = (240 - pillW) / 2;
  g->fillRoundRect(px, 12, pillW, 28, 14, pillBg);
  drawTxt(title, 120, 26, C_TEXT, pillBg, FCN, lgfx::textdatum_t::middle_center);

  drawTxt("请用浏览器打开下方地址", 120, 96, C_TEXT, C_BG, FCN, lgfx::textdatum_t::top_center);
  String ip = WifiManager::isConnected() ? WifiManager::staIp() : String("0.0.0.0");
  drawTxt(ip.c_str(), 120, 128, accent, C_BG, FMED, lgfx::textdatum_t::top_center);
}

// ============================ IO（按钮 / 指示灯 / 蜂鸣器）与告警 ============================
void ledSetLevel(uint8_t level) {
  uint8_t duty = g_ledActiveLow ? (uint8_t)(255 - level) : level;
  if (g_lastLedDuty == (int)duty) return;
  g_lastLedDuty = duty;
  analogWrite(g_pinLed, duty);
}

// 应用 IO 引脚配置（配置变化时自动重新初始化引脚）
void applyIoConfig(const AppConfig& cfg) {
  if (!g_ioReady) {
    g_pinBtn = cfg.ioBtnPin;
    g_pinLed = cfg.ioLedPin;
    g_pinBuz = cfg.ioBuzzerPin;
    g_ledActiveLow = cfg.ledActiveLow;
    g_ledBri = cfg.ledBrightness;
    pinMode(g_pinBtn, INPUT_PULLDOWN);          // TTP223 输出脚：触摸时输出高电平
    pinMode(g_pinLed, OUTPUT);
    ledcAttachChannel(g_pinLed, 5000, 8, 4);   // 指示灯 PWM：5kHz / 8bit / 固定通道 4（避开屏幕背光通道）
    pinMode(g_pinBuz, OUTPUT);
    digitalWrite(g_pinBuz, BUZZER_OFF);
    g_lastLedDuty = -1;
    ledSetLevel(0);
    g_ioReady = true;
    return;
  }
  if (cfg.ioBtnPin != g_pinBtn) {
    pinMode(g_pinBtn, INPUT_PULLDOWN);
    g_pinBtn = cfg.ioBtnPin;
    pinMode(g_pinBtn, INPUT_PULLDOWN);
    g_btnRawLast = false;
    g_btnDown = false;
    g_btnLong = false;
    g_briAdj = false;
    g_briAdjust = 0;
    g_clickCount = 0;
    Serial.printf("[IO] 按钮引脚 -> GPIO%u\n", g_pinBtn);
  }
  if (cfg.ioBuzzerPin != g_pinBuz) {
    digitalWrite(g_pinBuz, BUZZER_OFF);
    pinMode(g_pinBuz, INPUT);
    g_pinBuz = cfg.ioBuzzerPin;
    pinMode(g_pinBuz, OUTPUT);
    digitalWrite(g_pinBuz, BUZZER_OFF);
    g_beepPhase = 0;
    g_beepTest = false;
    Serial.printf("[IO] 蜂鸣器引脚 -> GPIO%u\n", g_pinBuz);
  }
  if (cfg.ioLedPin != g_pinLed) {
    analogWrite(g_pinLed, g_ledActiveLow ? 255 : 0);
    ledcDetach(g_pinLed);
    pinMode(g_pinLed, INPUT);
    g_pinLed = cfg.ioLedPin;
    pinMode(g_pinLed, OUTPUT);
    ledcAttachChannel(g_pinLed, 5000, 8, 4);
    g_lastLedDuty = -1;
    Serial.printf("[IO] 指示灯引脚 -> GPIO%u\n", g_pinLed);
  }
  if (cfg.ledActiveLow != g_ledActiveLow) {
    g_ledActiveLow = cfg.ledActiveLow;
    g_lastLedDuty = -1;
  }
  if (cfg.lcdBlPin != g_blPin) {
    // 背光引脚被修改：重新绑定 PWM 并立即按当前亮度输出
    Serial.printf("[LCD] 背光引脚改为 GPIO%u\n", (unsigned)cfg.lcdBlPin);
    backlightInit(cfg.lcdBlPin);
    g_lastBrightness = -1;
    g_forceFull = true;
  }
  g_ledBri = cfg.ledBrightness;
}

// 触摸按钮点击：自动 -> 日期时间 -> 打印机 1 -> 打印机 2 -> 自动
void cyclePage() {
  uint8_t nb = 0;
  for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
    if (isPrinterBound(i)) nb++;
  }
  uint8_t total = 2 + nb;      // 自动 + 时钟 + 每台已绑定打印机
  if (g_page >= total) g_page = 0;
  g_page = (g_page + 1) % total;
  g_forceFull = true;
  g_lastSig = 0;
  g_clockKey[0] = '\0';
  Serial.printf("[BTN] 切换画面 -> %u / %u\n", g_page, total);
}

// 触摸按钮：短按单击切换画面；长按（约 0.8 秒）调节指示灯亮度
// 长按进入调光后按住不放：每 50ms 亮度 +1%，范围 0% ~ 100%（到 100% 后回到 0% 继续循环），松开保存到 NVS 记忆
const uint32_t BTN_DEBOUNCE_MS = 25;
const uint32_t BTN_LONG_MS = 800;
const uint32_t BTN_STEP_MS = 50;

void showToast(const char* txt, uint32_t now) {
  strlcpy(g_toastTxt, txt, sizeof(g_toastTxt));
  g_toastUntil = now + 1600UL;
  g_forceFull = true;
}

void stepLedBrightness(uint32_t now) {
  if (!g_briAdj) {
    // 首次进入长按调光：从当前已保存亮度开始
    g_briAdj = true;
    g_briAdjust = getConfig().ledBrightness;
    if (g_briAdjust > 100) g_briAdjust = 100;
  }
  if (g_briAdjust >= 100) g_briAdjust = 0;   // 100% 之后从 0% 继续，最低 0 最高 100
  else g_briAdjust++;
  char msg[32];
  snprintf(msg, sizeof(msg), "指示灯亮度 %u%%", g_briAdjust);
  showToast(msg, now);
  Serial.printf("[BTN] 长按调节指示灯亮度 -> %u%%\n", g_briAdjust);
}

// 短按计数：6 秒内快速连点 8 次返回 true（进入重新配网模式）
bool registerShortClick(uint32_t now) {
  if (g_clickCount == 0 || (uint32_t)(now - g_clickFirstMs) > BTN_CLICK_WINDOW_MS) {
    g_clickCount = 1;
    g_clickFirstMs = now;
  } else {
    g_clickCount++;
  }
  if (g_clickCount >= BTN_PROVISION_CLICKS) {
    g_clickCount = 0;
    return true;
  }
  if (g_clickCount >= 4) {
    char msg[40];
    snprintf(msg, sizeof(msg), "再点 %u 次进入重新配网", (unsigned)(BTN_PROVISION_CLICKS - g_clickCount));
    showToast(msg, now);
  }
  cyclePage();
  return false;
}

void pollButton(uint32_t now) {
  bool raw = (digitalRead(g_pinBtn) == HIGH);   // TTP223 触摸时输出高电平
  if (raw != g_btnRawLast) {
    g_btnRawLast = raw;
    g_btnRawAt = now;
  }
  if ((uint32_t)(now - g_btnRawAt) < BTN_DEBOUNCE_MS) return;   // 消抖

  if (raw) {
    if (!g_btnDown) {
      g_btnDown = true;
      g_btnLong = false;
      g_btnDownAt = now;
    } else if (!g_btnLong) {
      if ((uint32_t)(now - g_btnDownAt) >= BTN_LONG_MS) {
        g_btnLong = true;
        g_btnStepAt = now;
        stepLedBrightness(now);
      }
    } else if ((uint32_t)(now - g_btnStepAt) >= BTN_STEP_MS) {
      g_btnStepAt = now;
      stepLedBrightness(now);
    }
  } else if (g_btnDown) {
    g_btnDown = false;
    if (g_btnLong) {
      // 长按结束（松开）：保存亮度设置，掉电不丢（0% 为有效值）
      if (g_briAdj) {
        AppConfig c = getConfig();
        c.ledBrightness = g_briAdjust;
        setConfig(c);
        char msg[32];
        snprintf(msg, sizeof(msg), "亮度 %u%% 已保存", g_briAdjust);
        showToast(msg, now);
        Serial.printf("[BTN] 长按设置指示灯亮度 -> %u%%（已保存）\n", g_briAdjust);
      }
    } else if (registerShortClick(now)) {
      // 快速连点 8 次：进入重新配网模式（清空 WiFi 配置并开启配网热点）
      Serial.println("[BTN] 快速点击 8 次：进入重新配网模式");
      WifiManager::startProvision();
    }
    g_btnLong = false;
    g_briAdj = false;
    g_briAdjust = 0;
  }
}

void startBeep(uint8_t count, uint16_t onMs, uint16_t offMs) {
  g_beepLeft = count;
  g_beepOnMs = onMs;
  g_beepOffMs = offMs;
  g_beepPhase = 1;
  digitalWrite(g_pinBuz, BUZZER_ON);
  g_beepAt = millis();
}

void stopBeep() {
  g_beepPhase = 0;
  g_beepTest = false;
  digitalWrite(g_pinBuz, BUZZER_OFF);
}

void updateBuzzer(uint32_t now) {
  if (g_beepPhase == 0) return;
  uint16_t dur = (g_beepPhase == 1) ? g_beepOnMs : g_beepOffMs;
  if ((uint32_t)(now - g_beepAt) >= dur) {
    if (g_beepPhase == 1) {
      digitalWrite(g_pinBuz, BUZZER_OFF);
      g_beepLeft--;
      if (g_beepLeft == 0) {
        g_beepPhase = 0;
        g_beepTest = false;
        return;
      }
      g_beepPhase = 2;
    } else {
      g_beepPhase = 1;
      digitalWrite(g_pinBuz, BUZZER_ON);
    }
    g_beepAt = now;
  }
}

// 每 200ms 检测各打印机状态变化（完成 / 失败），触发蜂鸣器与告警状态
void updateAlerts(uint32_t now, const AppConfig& cfg) {
  if (!cfg.buzzerOn && g_beepPhase != 0 && !g_beepTest) stopBeep();

  bool errAny = false, finAny = false;
  for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
    uint8_t kind = 0;   // 0 空闲/离线 1 打印中 2 完成 3 失败
    if (isPrinterBound(i)) {
      PrinterState st = getPrinterState(i);
      if (st.mqttConnected && st.hasReport) {
        if (!strcmp(st.gcodeState, "FAILED")) kind = 3;
        else if (!strcmp(st.gcodeState, "FINISH")) kind = 2;
        else if (stateIsJob(st.gcodeState)) kind = 1;
      }
    }
    uint8_t prev = g_prevKind[i];
    if (kind != prev) {
      if (cfg.buzzerOn && prev != 0) {
        if (kind == 3) startBeep(1, 3000, 0);           // 打印报错/失败：长响 3 秒
        else if (kind == 2) startBeep(3, 600, 600);     // 打印完成：响 3 声，共 3 秒
        g_beepTest = false;
      }
      g_prevKind[i] = kind;
    }
    if (kind == 3) errAny = true;
    if (kind == 2) finAny = true;
  }
  g_alertErr = errAny;
  g_alertFin = finAny;
  updateBuzzer(now);
}

// 指示灯输出：0 灭 1 常亮 2 呼吸 3 快闪；告警优先于普通状态（错误 > 完成）
// 优先级：Web 测试预览 > 长按调节中的亮度 > 已保存配置
void updateLed(uint32_t now, const AppConfig& cfg) {
  if (g_prevLed && (int32_t)(now - g_prevLedUntil) >= 0) g_prevLed = false;

  uint8_t mode;
  uint8_t bri = g_briAdj ? g_briAdjust : cfg.ledBrightness;
  if (g_prevLed) {
    mode = g_prevLedMode;
    bri = g_prevLedBri;
  } else if (g_alertErr) mode = cfg.ledError;
  else if (g_alertFin) mode = cfg.ledFinish;
  else if (WifiManager::isConnected()) mode = 1;   // 已联网待机：常亮
  else if (WifiManager::isApMode()) mode = 3;      // 配网热点：快闪
  else mode = 0;

  uint16_t maxLv = (uint16_t)(255u * (uint16_t)constrain((int)bri, 0, 100) / 100u);
  uint16_t lv = 0;
  if (mode == 1) {
    lv = maxLv;
  } else if (mode == 3) {
    lv = ((now / 120UL) & 1UL) ? 0 : maxLv;        // 快闪：约 4Hz（120ms 亮 / 灭）
  } else if (mode == 2) {
    uint32_t t = now % 2400UL;                     // 呼吸：2.4 秒一个完整呼吸
    uint32_t ph = (t < 1200UL) ? t : (2400UL - t);
    uint16_t minLv = (uint16_t)(maxLv * 6 / 100);
    lv = (uint16_t)(minLv + (uint32_t)(maxLv - minLv) * ph / 1200UL);
  }
  ledSetLevel((uint8_t)constrain((int)lv, 0, 255));
}

}  // namespace

// ============================ 对外接口 ============================
namespace DisplayUI {

void begin() {
  lcd.init();
  lcd.setRotation(0);
  lcd.fillScreen(C_BG);
  backlightInit(getConfig().lcdBlPin);

  // 全屏离屏画布（240x240x16bit = 115KB）：优先 PSRAM，内存不足时退回直接绘制
  canvas.setColorDepth(16);
  canvas.setPsram(true);
  if (canvas.createSprite(LCD_WIDTH, LCD_HEIGHT)) {
    g_useCanvas = true;
  } else {
    canvas.setPsram(false);
    if (canvas.createSprite(LCD_WIDTH, LCD_HEIGHT)) {
      g_useCanvas = true;
    }
  }
  Serial.printf("[LCD] canvas=%d\n", g_useCanvas ? 1 : 0);

  applyIoConfig(getConfig());
  Serial.printf("[IO] 按钮=GPIO%u 指示灯=GPIO%u(%s) 蜂鸣器=GPIO%u\n",
                g_pinBtn, g_pinLed, g_ledActiveLow ? "低电平点亮" : "高电平点亮", g_pinBuz);

  g_bootMs = millis();
  g_scr = Scr::Splash;
  g_lastBrightness = -1;
  g_cfgSig = 0;
  g_mode = 255;
  g_lastSig = 0;
  // 开机画面（也走同一帧缓冲）
  frameBegin();
  renderSplash();
  frameEnd();
}

void nextPage() {
  cyclePage();
}

// Web「测试」按钮：临时预览指示灯模式 / 亮度（到时自动恢复正常状态）
void previewLed(uint8_t mode, uint8_t briPercent, uint16_t durationMs) {
  if (durationMs < 500) durationMs = 500;
  if (durationMs > 10000) durationMs = 10000;
  g_prevLedMode = (mode > 3) ? 3 : mode;
  g_prevLedBri = (uint8_t)constrain((int)briPercent, 5, 100);
  g_prevLedUntil = millis() + (uint32_t)durationMs;
  g_prevLed = true;
}

// Web「测试」按钮：kind = 0 完成提示音（3 声共 3 秒）/ 1 报错提示音（长响 3 秒）
void previewBeep(uint8_t kind) {
  if (kind == 1) startBeep(1, 3000, 0);
  else startBeep(3, 600, 600);
  g_beepTest = true;
}

void loop() {
  uint32_t now = millis();
  AppConfig cfg = getConfig();

  // 时间 / 夜间亮度 / 配置变化
  struct tm nowT;
  bool timeOk = getLocalTime(&nowT, 0);
  // 对时成功后记住最近一次有效时间：避免 NTP 短暂重同步失败时在白天/夜间亮度间来回跳
  static bool s_timeSynced = false;
  static struct tm s_lastTm = {};
  if (timeOk) {
    s_timeSynced = true;
    s_lastTm = nowT;
  }
  uint8_t effBri = effectiveBrightness(cfg, s_timeSynced ? &s_lastTm : nullptr);
  if ((int)effBri != g_lastBrightness) applyBrightnessValue(effBri);

  // IO：引脚配置同步 / 触摸按钮 / 告警检测（200ms）/ 指示灯输出
  applyIoConfig(cfg);
  pollButton(now);
  static uint32_t lastAlertMs = 0;
  if ((uint32_t)(now - lastAlertMs) >= 200) {
    lastAlertMs = now;
    updateAlerts(now, cfg);
  }
  updateLed(now, cfg);

  // 底部提示条：出现 / 消失时触发一次整帧重绘
  bool toastOn = g_toastUntil != 0 && (int32_t)(now - g_toastUntil) < 0;
  if (toastOn != g_toastWas) {
    g_toastWas = toastOn;
    g_forceFull = true;
    g_lastSig = 0;
  }

  // ---- OTA 固件升级：屏幕同步显示升级进度（优先于所有画面） ----
  if (OtaUpdate::isUpgrading()) {
    int pct = OtaUpdate::upgradeProgress();
    uint8_t phase = (pct >= 100) ? 2 : (pct <= 0 ? 0 : 1);
    bool entered = !g_otaWas;
    bool phaseChanged = phase != g_otaPhase;
    bool due = (uint32_t)(now - g_otaDrawMs) >= 120UL;
    if (entered || phaseChanged || (pct != g_otaLastPct && due)) {
      bool decile = (pct / 10) != (g_otaLastPct / 10);
      g_otaWas = true;
      g_otaLastPct = pct;
      g_otaPhase = phase;
      g_otaDrawMs = now;
      if (entered || g_otaVer.length() == 0) g_otaVer = OtaUpdate::upgradeVersion();
      frameBegin();
      renderOtaProgress(cfg, pct, g_otaVer);
      frameEnd();
      g_lastDrawMs = now;
      if (entered || phaseChanged || decile)
        Serial.printf("[LCD] 升级进度画面：v%s → v%s  %d%%\n", FW_VERSION, g_otaVer.length() ? g_otaVer.c_str() : "?", pct);
    }
    return;
  } else if (g_otaWas) {
    // 升级流程已结束但设备未重启：说明升级失败，退出进度画面并提示
    g_otaWas = false;
    g_otaLastPct = -1;
    g_otaPhase = 255;
    g_otaVer = "";
    g_forceFull = true;
    g_lastSig = 0;
    g_toastWas = false;      // 让下一轮按普通提示条逻辑触发重绘
    strlcpy(g_toastTxt, "固件升级失败", sizeof(g_toastTxt));
    g_toastUntil = now + 4000UL;
  }

  // 开机画面停留 1.8 秒
  if (g_scr == Scr::Splash && (uint32_t)(now - g_bootMs) < 1800UL) return;

  uint32_t sig = cfgSignature(cfg);
  if (sig != g_cfgSig) {
    g_cfgSig = sig;
    g_forceFull = true;
  }

  bool wifi = WifiManager::isConnected();
  bool ap = WifiManager::isApMode();

  // ---- WiFi 未连接：连接中 / 配网热点 ----
  if (!wifi) {
    Scr scr = ap ? Scr::Ap : Scr::WifiConn;
    if (scr != g_scr || g_forceFull) {
      g_forceFull = false;
      g_scr = scr;
      g_mode = 255;
      frameBegin();
      if (scr == Scr::WifiConn) renderWifiConnecting(cfg);
      else renderApScreen();
      frameEnd();
      g_lastDrawMs = now;
    }
    return;
  }

  uint8_t bound = countBound();

  // ---- 未绑定打印机：显示提示与本机 IP ----
  if (bound == 0) {
    if (g_scr != Scr::PrinterConn || g_forceFull) {
      g_forceFull = false;
      g_scr = Scr::PrinterConn;
      g_mode = 255;
      frameBegin();
      renderUnbound(cfg);
      frameEnd();
      g_lastDrawMs = now;
    }
    return;
  }

  // ---- 已绑定打印机：自动画面 + 触摸按钮手工切换 ----
  uint8_t boundSlots[MAX_PRINTERS];
  uint8_t nb = 0;
  for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
    if (isPrinterBound(i)) boundSlots[nb++] = i;
  }
  if (g_page >= 2 && (uint8_t)(g_page - 2) >= nb) {
    g_page = 0;
    g_forceFull = true;
  }

  // 自动模式：按正在打印的台数决定画面
  uint8_t printIdx[MAX_PRINTERS];
  uint8_t nPrint = 0;
  for (uint8_t i = 0; i < MAX_PRINTERS && nPrint < MAX_PRINTERS; i++) {
    if (!isPrinterBound(i)) continue;
    PrinterState s = getPrinterState(i);
    if (s.mqttConnected && s.hasReport && stateIsPrinting(s.gcodeState)) {
      printIdx[nPrint++] = i;
    }
  }
  uint8_t mode = (nPrint == 0) ? MODE_CLOCK : (nPrint == 1 ? MODE_SINGLE : MODE_SPLIT);
  if (g_page == 1) mode = MODE_CLOCK;
  else if (g_page >= 2) mode = MODE_SINGLE;    // 手工查看指定打印机

  bool switched = (g_scr != Scr::Dash) || (g_mode != mode);

  // 日期和时间
  if (mode == MODE_CLOCK) {
    char key[32];
    if (timeOk) {
      snprintf(key, sizeof(key), "%04d%02d%02d %02d:%02d",
               nowT.tm_year + 1900, nowT.tm_mon + 1, nowT.tm_mday, nowT.tm_hour, nowT.tm_min);
    } else {
      strlcpy(key, "nosync", sizeof(key));
    }
    bool need = switched || g_forceFull || strcmp(key, g_clockKey) != 0;
    if (!need) return;
    g_forceFull = false;
    g_scr = Scr::Dash;
    g_mode = MODE_CLOCK;
    strlcpy(g_clockKey, key, sizeof(g_clockKey));
    frameBegin();
    renderClock(cfg, nowT, timeOk);
    if (g_toastWas) drawToast(g_toastTxt);
    frameEnd();
    g_lastDrawMs = now;
    return;
  }

  uint16_t accent = themeColor(cfg.theme);

  // 组装要显示的一台 / 两台状态，计算画面签名（内容没变不重绘）
  uint8_t dispIdx[MAX_PRINTERS];
  uint8_t nDisp = 0;
  if (g_page >= 2) {
    dispIdx[0] = boundSlots[g_page - 2];
    nDisp = 1;
  } else if (mode == MODE_SINGLE) {
    dispIdx[0] = printIdx[0];
    nDisp = 1;
  } else {
    dispIdx[0] = printIdx[0];
    dispIdx[1] = printIdx[1];
    nDisp = 2;
  }

  PrinterState sts[MAX_PRINTERS];
  PrinterConfig pcs[MAX_PRINTERS];
  PrinterState emptySt;
  printerStateFillDefaults(emptySt);
  for (int i = 0; i < MAX_PRINTERS; i++) {
    sts[i] = emptySt;
    memset(&pcs[i], 0, sizeof(pcs[i]));
  }
  for (int i = 0; i < nDisp; i++) {
    sts[i] = getPrinterState(dispIdx[i]);
    pcs[i] = getPrinterConfig(dispIdx[i]);
  }
  uint32_t frameSig = dashSig(mode, cfg, pcs, sts) ^ ((uint32_t)g_page * 2654435761u);
  bool needRedraw = switched || g_forceFull || frameSig != g_lastSig;
  if (!needRedraw) return;
  if (!switched && !g_forceFull && (uint32_t)(now - g_lastDrawMs) < 250UL) return;  // 最高 4Hz

  g_forceFull = false;
  g_scr = Scr::Dash;
  g_mode = mode;
  g_clockKey[0] = '\0';
  g_lastSig = frameSig;
  g_lastDrawMs = now;

  frameBegin();
  if (mode == MODE_SINGLE) {
    drawSingle(sts[0], pcs[0], cfg, accent);
  } else {
    drawHalf(sts[0], pcs[0], cfg, 0, accent);
    drawHalf(sts[1], pcs[1], cfg, 120, accent);
  }
  if (g_toastWas) drawToast(g_toastTxt);
  frameEnd();
}

}  // namespace DisplayUI
