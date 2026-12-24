#pragma once
#include <Arduino.h>

#define FW_NAME    "BambuHelper-CN"
#define FW_VERSION "0.8"

// ======================= 自动检测升级（GitHub 仓库） =======================
// 仓库 https://github.com/<owner>/<repo>（main 分支根目录的 version.json 描述最新版本与固件地址）
#define OTA_REPO_OWNER "o364304975"
#define OTA_REPO_NAME  "BambuHelper-xy"
#define OTA_BRANCH     "main"
#define OTA_CHECK_INTERVAL_MS (6UL * 3600UL * 1000UL)   // 每 6 小时自动检测一次
#define OTA_BOOT_DELAY_MS     (25UL * 1000UL)           // 开机联网稳定后延迟检测

#define MAX_PRINTERS 2   // 最多绑定打印机数量（2 通道）

// ======================= 屏幕引脚（ST7789 240x240） =======================
// 两种主控引脚不同，按编译目标自动选择；可按实际接线修改对应分支
#if defined(CONFIG_IDF_TARGET_ESP32S3)
// ---- ESP32-S3 Super Mini（ESP32-S3FH4R2）----
// 避开 GPIO19/20（USB）、GPIO0（BOOT 键）、GPIO3/45/46（启动配置脚）、GPIO26~37（内部 Flash/PSRAM）
#define PIN_LCD_MOSI 11   // 接屏幕 SDA / MOSI
#define PIN_LCD_SCLK 12   // 接屏幕 SCL / SCLK
#define PIN_LCD_CS   10   // 接屏幕 CS
#define PIN_LCD_DC   9    // 接屏幕 DC
#define PIN_LCD_RST  8    // 接屏幕 RES / RST
#define PIN_LCD_BL   7    // 接屏幕 BLK / BL（背光，PWM 调光）
#define LCD_WIDTH    240
#define LCD_HEIGHT   240

// ======================= IO 默认引脚（可在 Web「IO 接口」页面修改） =======================
#define DEF_IO_BTN_PIN     4    // TTP223 触摸按钮输出脚（点击切换屏幕画面）
#define DEF_IO_LED_PIN     2    // 指示灯（PWM 亮度 / 常亮 / 呼吸 / 快闪）
#define DEF_IO_BUZZER_PIN  5    // 蜂鸣器（有源蜂鸣器，高电平响）
#define DEF_LED_ACTIVE_LOW 0    // 指示灯点亮电平：0 = 高电平点亮，1 = 低电平点亮
#define MAX_GPIO_NUM       48   // 允许配置的最大 GPIO 编号
#else
// ---- ESP32-C3 Super Mini ----
#define PIN_LCD_MOSI 20   // 接屏幕 SDA / MOSI
#define PIN_LCD_SCLK 21   // 接屏幕 SCL / SCLK
#define PIN_LCD_CS   6    // 接屏幕 CS
#define PIN_LCD_DC   7    // 接屏幕 DC
#define PIN_LCD_RST  10   // 接屏幕 RES / RST
#define PIN_LCD_BL   5    // 接屏幕 BLK / BL（背光，PWM 调光）
#define LCD_WIDTH    240
#define LCD_HEIGHT   240

// ======================= IO 默认引脚（可在 Web「IO 接口」页面修改） =======================
#define DEF_IO_BTN_PIN     9    // C3：保留原按键脚（GPIO9）
#define DEF_IO_LED_PIN     8    // C3：保留原板载 LED 脚（GPIO8，低电平点亮）
#define DEF_IO_BUZZER_PIN  4    // C3：保留原蜂鸣器脚（GPIO4）
#define DEF_LED_ACTIVE_LOW 1
#define MAX_GPIO_NUM       21   // C3 允许配置的最大 GPIO 编号
#endif

// 蜂鸣器有效电平：高电平响的蜂鸣器模块保持 HIGH；低电平触发的模块改为 LOW
#define BUZZER_ON    HIGH
#define BUZZER_OFF   LOW

// ======================= 配网热点 =======================
#define AP_SSID_PREFIX "BambuHelper-CN-"
#define AP_PASSWORD    "12345678"
#define AP_DEFAULT_IP  "192.168.4.1"

// ======================= Bambu 局域网 MQTT =======================
#define BAMBU_MQTT_PORT   8883
#define MQTT_BUFFER_SIZE  40960   // 报告报文较大：多台 AMS 打印机全量快照可达 28KB+（超出缓冲会被静默丢弃），必须放大接收缓冲

// ======================= 默认设置 =======================
#define DEF_BRIGHTNESS 80
#define DEF_THEME      0
#define DEF_ROTATE_SEC 5
#define DEF_HOSTNAME   "bambuhelper"
#define DEF_NIGHT_START 22
#define DEF_NIGHT_END   7
#define DEF_NIGHT_BRI   20
