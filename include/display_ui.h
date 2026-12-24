#pragma once
#include <Arduino.h>

namespace DisplayUI {
void begin();
void loop();
void nextPage();
// Web 测试接口：临时预览指示灯（0 关闭 1 常亮 2 呼吸 3 快闪，亮度 5~100，时长 ms）与蜂鸣器（0 完成 3 声 / 1 报错长响 3 秒）
void previewLed(uint8_t mode, uint8_t briPercent, uint16_t durationMs);
void previewBeep(uint8_t kind);
}
