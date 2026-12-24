#include <Arduino.h>
#include <nvs.h>
#include <esp_system.h>
#include "config.h"
#include "config_store.h"
#include "printer_store.h"
#include "printer_state.h"
#include "display_ui.h"
#include "wifi_manager.h"
#include "mqtt_client.h"
#include "ota_update.h"
#include "web_config.h"

namespace {

const char* resetReasonName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "上电复位";
    case ESP_RST_EXT: return "外部复位";
    case ESP_RST_SW: return "软件重启";
    case ESP_RST_PANIC: return "程序崩溃（Panic）";
    case ESP_RST_INT_WDT: return "中断看门狗";
    case ESP_RST_TASK_WDT: return "任务看门狗";
    case ESP_RST_WDT: return "看门狗";
    case ESP_RST_DEEPSLEEP: return "深度睡眠唤醒";
    case ESP_RST_BROWNOUT: return "电压过低（Brownout）";
    case ESP_RST_SDIO: return "SDIO 复位";
    case ESP_RST_USB: return "USB 复位";
    case ESP_RST_JTAG: return "JTAG 复位";
    default: return "未知";
  }
}

void logSystemInfo() {
  esp_reset_reason_t rr = esp_reset_reason();
  Serial.printf("[系统] 复位原因：%s（%d）\n", resetReasonName(rr), (int)rr);
  nvs_stats_t st;
  if (nvs_get_stats(NULL, &st) == ESP_OK) {
    int pct = st.total_entries ? (int)((uint64_t)st.used_entries * 100 / st.total_entries) : 0;
    Serial.printf("[NVS] 条目占用：%u / %u（%d%%），可用 %u，命名空间 %u\n", (unsigned)st.used_entries,
                  (unsigned)st.total_entries, pct, (unsigned)st.available_entries, (unsigned)st.namespace_count);
  }
  Serial.printf("[内存] FreeHeap=%u 最小空闲=%u FreePSRAM=%u\n", (unsigned)ESP.getFreeHeap(),
                (unsigned)ESP.getMinFreeHeap(), (unsigned)ESP.getFreePsram());
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(150);
  Serial.println();
  Serial.println("======================================");
  Serial.println("  " FW_NAME " v" FW_VERSION);
  Serial.println("  Bambu Lab 打印机状态监视器（中文版）");
  Serial.println("======================================");

  logSystemInfo();

  configStoreInit();
  printerStoreInit();
  printerStateInit();

  DisplayUI::begin();    // 先点亮屏幕（显示开机画面）
  WifiManager::begin();  // 连接 WiFi 或开启配网热点
  BambuMqtt::begin();    // 启动 MQTT 后台任务（管理最多 2 台打印机）
  WebConfig::begin();    // 启动网页配置服务
  OtaUpdate::begin();    // 启动自动检测升级后台任务（每 6 小时检查 GitHub 仓库）

  Serial.println("启动完成");
}

void loop() {
  WifiManager::loop();
  WebConfig::loop();
  DisplayUI::loop();
  delay(2);
}
