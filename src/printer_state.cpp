#include "printer_state.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace {
PrinterState g_states[MAX_PRINTERS];
SemaphoreHandle_t g_mutex = nullptr;
}

void printerStateFillDefaults(PrinterState& s) {
  memset(&s, 0, sizeof(s));
  strlcpy(s.gcodeState, "OFFLINE", sizeof(s.gcodeState));
  s.speedLevel = 2;
  for (int i = 0; i < AMS_MAX_TRAYS; i++) {
    s.trays[i].present = false;
    s.trays[i].remain = -1;
    s.trays[i].color = 0x808080;
    s.trays[i].type[0] = '\0';
  }
}

void printerStateInit() {
  if (!g_mutex) g_mutex = xSemaphoreCreateMutex();
  for (int i = 0; i < MAX_PRINTERS; i++) printerStateFillDefaults(g_states[i]);
}

void printerStateLock() {
  if (g_mutex) xSemaphoreTake(g_mutex, portMAX_DELAY);
}

void printerStateUnlock() {
  if (g_mutex) xSemaphoreGive(g_mutex);
}

PrinterState& printerStateRef(uint8_t idx) {
  if (idx >= MAX_PRINTERS) idx = 0;
  return g_states[idx];
}

void printerStateReset(uint8_t idx) {
  if (idx >= MAX_PRINTERS) return;
  printerStateLock();
  printerStateFillDefaults(g_states[idx]);
  printerStateUnlock();
}

PrinterState getPrinterState(uint8_t idx) {
  PrinterState s;
  if (idx >= MAX_PRINTERS) idx = 0;
  printerStateLock();
  s = g_states[idx];
  printerStateUnlock();
  return s;
}

const char* stateToChinese(const char* raw) {
  if (!raw || raw[0] == '\0') return "离线";
  if (!strcmp(raw, "IDLE")) return "空闲";
  if (!strcmp(raw, "RUNNING")) return "打印中";
  if (!strcmp(raw, "PAUSE")) return "已暂停";
  if (!strcmp(raw, "FINISH")) return "打印完成";
  if (!strcmp(raw, "FAILED")) return "打印失败";
  if (!strcmp(raw, "PREPARE")) return "准备中";
  if (!strcmp(raw, "SLICING")) return "切片中";
  if (!strcmp(raw, "OFFLINE")) return "离线";
  if (!strcmp(raw, "INIT")) return "初始化";
  return "未知状态";
}

bool stateIsJob(const char* raw) {
  if (!raw) return false;
  return !strcmp(raw, "RUNNING") || !strcmp(raw, "PAUSE") ||
         !strcmp(raw, "PREPARE") || !strcmp(raw, "SLICING") || !strcmp(raw, "FINISH");
}
