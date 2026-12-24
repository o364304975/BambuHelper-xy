#pragma once
#include <Arduino.h>
#include "config.h"

namespace BambuMqtt {

// 创建 MQTT 后台任务（在 WiFi 初始化之后调用），自动管理最多 MAX_PRINTERS 台打印机
void begin();

// 指定槽位的打印机是否已连接 MQTT
bool isConnected(uint8_t idx);

// 发送控制指令到指定槽位：pause / resume / stop / speed(value 1~4) / light_on / light_off / refresh
// 返回 true 表示指令已成功发布到 MQTT
bool sendAction(uint8_t idx, const String& action, int value = 0);

// 配置变化后请求指定槽位立即重连（线程安全）
void requestReconnect(uint8_t idx);
void requestReconnectAll();

// 固件更新前暂停全部连接并释放 TLS 内存；更新失败时调用恢复
void suspendForOta();
void resumeAfterOta();

}  // namespace BambuMqtt
