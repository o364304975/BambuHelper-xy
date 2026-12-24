#pragma once
#include <Arduino.h>
#include "config.h"

#define AMS_MAX_UNITS       6                          // 最多支持 6 台 AMS 单元（AMS / AMS 2 Pro / AMS HT / AMS 3H）
#define AMS_MAX_SLOTS       9                          // 单台 AMS 最多槽位：AMS 3H 支持 9 盘料，普通 AMS / AMS 2 Pro 为 4 槽
#define AMS_MAX_TRAYS       (AMS_MAX_UNITS * AMS_MAX_SLOTS)

struct AmsTray {
  char type[12];     // 耗材类型，如 PLA / PETG
  uint32_t color;    // 0xRRGGBB
  int remain;        // 剩余百分比，-1 = 未知
  bool present;      // 槽位是否有耗材
};

struct PrinterState {
  bool mqttConnected;
  bool hasReport;
  bool stateKnown;       // 是否已收到 gcode_state（未收到前不显示「离线」）
  char gcodeState[20];   // IDLE / RUNNING / PAUSE / FINISH / FAILED / PREPARE / SLICING ...
  int progress;          // 0 ~ 100
  int remainingMin;      // 剩余分钟
  int layerNum;
  int totalLayers;
  float nozzleTemp;
  float nozzleTarget;
  float bedTemp;
  float bedTarget;
  float chamberTemp;
  int speedLevel;        // 1 静音 / 2 标准 / 3 运动 / 4 狂暴
  char subtask[64];      // 当前打印文件名
  int printError;        // 打印错误码（HMS）
  int fanCooling;        // 冷却风扇百分比
  int amsTemp;           // AMS 温度（第一台 AMS）
  int amsHumidity;       // AMS 湿度（第一台 AMS）
  int amsUnits;          // 检测到的 AMS 单元数量（0~6）
  int trayCount;         // 有效耗材槽数量
  uint8_t amsSlots[AMS_MAX_UNITS];   // 每台 AMS 的槽位数量（4 = 普通 AMS；9 = AMS 3H）
  AmsTray trays[AMS_MAX_TRAYS];   // 按 AMS 单元顺序排列：unit * AMS_MAX_SLOTS + slot
  uint32_t lastReportMs;
};

void printerStateInit();
PrinterState getPrinterState(uint8_t idx);   // 线程安全拷贝
void printerStateReset(uint8_t idx);         // 重置指定打印机状态
void printerStateLock();
void printerStateUnlock();
PrinterState& printerStateRef(uint8_t idx);  // 仅可在加锁期间访问
void printerStateFillDefaults(PrinterState& s);

const char* stateToChinese(const char* raw);
bool stateIsJob(const char* raw);            // 是否处于作业相关状态（含完成/暂停）
