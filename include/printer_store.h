#pragma once
#include <Arduino.h>
#include "config.h"

// 打印机绑定方式
enum PrinterBindType : uint8_t {
  BIND_LAN = 0,      // 局域网：IP + 序列号 + 访问码
  BIND_TOKEN = 1,    // 令牌：云端 Access Token + 序列号（自动解析 UID）
  BIND_ACCOUNT = 2,  // 账号：Bambu 账号密码登录后获取令牌
};

// 单台打印机绑定信息（最多 MAX_PRINTERS 台，保存在 NVS）
struct PrinterConfig {
  bool bound;
  uint8_t bindType;      // PrinterBindType
  char region;           // 'c' 中国区 / 'g' 国际区
  char name[32];         // 显示名称
  char ip[40];           // 局域网 IP（bindType=LAN）
  char serial[32];       // 打印机序列号（设备 ID）
  char accessCode[17];   // 局域网访问码（8 位）
  char token[768];       // 云端访问令牌（bindType=TOKEN/ACCOUNT）
  char uid[24];          // 云端 MQTT 用户名（u_<uid>）
  char account[64];      // Bambu 账号（bindType=ACCOUNT）
  char password[64];     // 账号密码（用于重新登录，仅保存在本机）
};

void printerStoreInit();
PrinterConfig getPrinterConfig(uint8_t idx);
void setPrinterConfig(uint8_t idx, const PrinterConfig& c);
void clearPrinterConfig(uint8_t idx);
void printerStoreClearAll();
bool printerConfigValid(const PrinterConfig& c);
uint32_t printerStoreVersion();       // 全局版本号：任一槽位变化即自增
uint32_t printerSlotVersion(uint8_t idx);  // 单槽位版本号：只重建发生变化的槽位，不影响另一台已连接打印机
const char* bindTypeName(uint8_t type);
bool isPrinterBound(uint8_t idx);
int firstBoundPrinter();                          // 返回第一台已绑定槽位，无则 -1
int findPrinterBySerial(const char* serial, uint8_t excludeIdx);  // 查找相同序列号的其它槽位，无则 -1
