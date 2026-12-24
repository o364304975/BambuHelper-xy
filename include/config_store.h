#pragma once
#include <Arduino.h>

// 应用配置（全部保存在 NVS，掉电不丢）
// 打印机绑定信息单独保存在 printer_store（最多 MAX_PRINTERS 台）
struct AppConfig {
  char wifiSsid[33];     // 路由器 WiFi 名称
  char wifiPass[65];     // 路由器 WiFi 密码
  char hostname[33];     // mDNS 主机名：http://<hostname>.local
  bool useStatic;        // 是否使用静态 IP（false = DHCP 自动获取）
  char staticIp[16];     // 静态 IP 地址，如 192.168.1.35
  char gateway[16];      // 默认网关
  char subnet[16];       // 子网掩码
  char dns[16];          // DNS（可留空，默认使用网关）
  uint8_t activePrinter; // 屏幕当前显示的打印机槽位 0 ~ MAX_PRINTERS-1
  uint8_t brightness;    // 白天屏幕亮度 0 ~ 100（0 = 关闭背光）
  uint8_t theme;         // 主题色 0 翠绿 / 1 湖蓝 / 2 活力橙 / 3 紫罗兰
  uint16_t rotateSec;    // 页面自动轮播秒数，0 = 关闭

  // ---- 屏幕显示设置 ----
  uint8_t timeFormat;      // 时间格式：0 = 24 小时制，1 = 12 小时制
  uint8_t dateFormat;      // 日期格式：0 = YYYY-MM-DD，1 = MM/DD，2 = DD/MM
  bool standbyClock;       // 待机（空闲无打印任务）时显示日期时间
  uint8_t nightStart;      // 夜间开始小时 0~23
  uint8_t nightEnd;        // 夜间结束小时 0~23（可跨零点，如 22 → 7）
  uint8_t nightBrightness; // 夜间亮度 0 ~ 100（0 = 关闭背光）
  uint8_t screenFields;    // 主页显示内容位掩码：1 文件名/错误 2 温度 4 层数/剩余 8 进度百分比
  uint8_t progressStyle;   // 进度条样式：0 不显示 1 细条 2 粗条
  uint8_t ledFinish;       // 打印完成灯光：0 关闭 1 常亮 2 呼吸 3 快闪
  uint8_t ledError;        // 打印错误/失败灯光：0 关闭 1 常亮 2 呼吸 3 快闪
  bool buzzerOn;           // 蜂鸣器提示开关（完成响 3 声 3 秒 / 报错长响 3 秒）

  // ---- IO 设置（按钮 / 指示灯 / 蜂鸣器，可在 Web「IO 接口」页面修改）----
  uint8_t ioBtnPin;        // TTP223 触摸按钮输入脚（默认 GPIO4，S3）
  uint8_t ioLedPin;        // 指示灯输出脚（默认 GPIO2，S3）
  uint8_t ioBuzzerPin;     // 蜂鸣器输出脚（默认 GPIO5，S3）
  uint8_t ledActiveLow;    // 指示灯点亮电平：0 = 高电平点亮，1 = 低电平点亮
  uint8_t ledBrightness;   // 指示灯亮度 0 ~ 100（PWM；0 = 熄灭，长按按钮可 1% 步进调节）
  uint8_t lcdBlPin;        // 屏幕背光引脚（默认 PIN_LCD_BL = GPIO13；可在此改成实际接线）
  bool autoOta;            // 自动检测并升级固件（每 6 小时检测 GitHub 仓库 version.json）
};

void configStoreInit();
AppConfig getConfig();                 // 线程安全拷贝
void setConfig(const AppConfig& c);    // 规范化 + 写入 NVS（线程安全）
void resetConfig();                    // 恢复出厂（清空 NVS；调用方需同时清空打印机绑定）
