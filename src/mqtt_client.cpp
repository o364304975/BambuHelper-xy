#include "mqtt_client.h"
#include "config.h"
#include "printer_store.h"
#include "printer_state.h"
#include "wifi_manager.h"
#include "bambu_cloud.h"

#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <math.h>

namespace BambuMqtt {
namespace {

struct Slot {
  bool created;
  uint32_t seenVersion;
  PrinterConfig cfg;
  WiFiClientSecure* tls;
  PubSubClient* mqtt;
  bool connected;
  bool hasTried;
  uint8_t backoff;
  uint32_t lastAttemptMs;
  bool gotFull;             // 本次连接是否已收到全量快照（msg:0）
  uint8_t pushAllTries;     // 未收到全量快照时的重发次数
  uint32_t lastPushAllMs;
  volatile bool reconnectRequested;
};

Slot g_slots[MAX_PRINTERS];
JsonDocument g_filter;                    // 常驻 JSON 过滤器：只解析需要的字段
SemaphoreHandle_t g_mqttMutex = nullptr;  // 保护 mqtt 对象（网络任务与 Web 控制共用）
volatile bool g_otaSuspend = false;
volatile int g_activeSlots = 0;
uint32_t g_seq = 0;

const uint32_t BACKOFF_TABLE[] = {3000, 5000, 10000, 20000, 30000, 60000, 120000, 120000};
uint32_t backoffDelay(uint8_t step) {
  if (step >= sizeof(BACKOFF_TABLE) / sizeof(BACKOFF_TABLE[0])) {
    return BACKOFF_TABLE[sizeof(BACKOFF_TABLE) / sizeof(BACKOFF_TABLE[0]) - 1];
  }
  return BACKOFF_TABLE[step];
}

void setMqttConnected(uint8_t idx, bool connected) {
  printerStateLock();
  printerStateRef(idx).mqttConnected = connected;
  if (!connected) printerStateRef(idx).hasReport = false;
  printerStateUnlock();
}

int jInt(JsonVariant v, int def) {
  if (v.isNull()) return def;
  if (v.is<const char*>()) {
    const char* s = v.as<const char*>();
    return s ? atoi(s) : def;
  }
  if (v.is<bool>()) return v.as<bool>() ? 1 : 0;
  if (v.is<int>() || v.is<long>() || v.is<float>() || v.is<double>()) {
    return (int)lroundf(v.as<float>());
  }
  return def;
}

float jFloat(JsonVariant v, float def) {
  if (v.isNull()) return def;
  if (v.is<const char*>()) {
    const char* s = v.as<const char*>();
    return s ? (float)atof(s) : def;
  }
  if (v.is<int>() || v.is<long>() || v.is<float>() || v.is<double>()) {
    return v.as<float>();
  }
  return def;
}

uint32_t parseHexColor(const char* s) {
  if (!s || strlen(s) < 6) return 0x808080;
  char buf[7];
  memcpy(buf, s, 6);
  buf[6] = '\0';
  return (uint32_t)strtoul(buf, nullptr, 16);
}

// 构建 JSON 过滤器，避免解析整包（含 AMS 的大报文）造成内存峰值
void buildFilter() {
  g_filter.clear();
  g_filter["print"]["command"] = true;
  g_filter["print"]["msg"] = true;
  g_filter["print"]["gcode_state"] = true;
  g_filter["print"]["mc_percent"] = true;
  g_filter["print"]["mc_remaining_time"] = true;
  g_filter["print"]["layer_num"] = true;
  g_filter["print"]["total_layer_num"] = true;
  g_filter["print"]["nozzle_temper"] = true;
  g_filter["print"]["nozzle_target_temper"] = true;
  g_filter["print"]["bed_temper"] = true;
  g_filter["print"]["bed_target_temper"] = true;
  g_filter["print"]["chamber_temper"] = true;
  // 新型号（H2D / H3C / P2S / X2D 等）腔体温度在 print.device.ctc.info.temp（整数，摄氏度）
  g_filter["print"]["device"]["ctc"]["info"]["temp"] = true;
  g_filter["print"]["device"]["ctc"]["state"] = true;
  g_filter["print"]["spd_lvl"] = true;
  g_filter["print"]["subtask_name"] = true;
  g_filter["print"]["print_error"] = true;
  g_filter["print"]["cooling_fan_speed"] = true;

  // AMS：最多 6 台 AMS 单元，每台最多 9 个料槽（AMS 3H 为 9 槽，普通 AMS 为 4 槽；字段均为 tray_type / tray_color / remain）
  for (int u = 0; u < AMS_MAX_UNITS; u++) {
    JsonObject unit = g_filter["print"]["ams"]["ams"][u].to<JsonObject>();
    unit["temp"] = true;
    unit["humidity"] = true;
    unit["id"] = true;
    for (int t = 0; t < AMS_MAX_SLOTS; t++) {
      JsonObject tray = unit["tray"][t].to<JsonObject>();
      tray["id"] = true;
      tray["tray_type"] = true;
      tray["tray_color"] = true;
      tray["remain"] = true;
    }
  }
}

// 将上报报文写入指定打印机状态
void applyReport(uint8_t idx, JsonObject p) {
  printerStateLock();
  PrinterState& st = printerStateRef(idx);

  if (!p["gcode_state"].isNull()) {
    const char* v = p["gcode_state"] | "";
    if (v[0] != '\0') {
      strlcpy(st.gcodeState, v, sizeof(st.gcodeState));
      st.stateKnown = true;
    }
  }
  if (!p["mc_percent"].isNull()) {
    st.progress = constrain(jInt(p["mc_percent"], st.progress), 0, 100);
  }
  if (!p["mc_remaining_time"].isNull()) {
    st.remainingMin = jInt(p["mc_remaining_time"], st.remainingMin);
    if (st.remainingMin < 0) st.remainingMin = 0;
  }
  if (!p["layer_num"].isNull()) st.layerNum = jInt(p["layer_num"], st.layerNum);
  if (!p["total_layer_num"].isNull()) st.totalLayers = jInt(p["total_layer_num"], st.totalLayers);
  if (!p["nozzle_temper"].isNull()) st.nozzleTemp = jFloat(p["nozzle_temper"], st.nozzleTemp);
  if (!p["nozzle_target_temper"].isNull()) st.nozzleTarget = jFloat(p["nozzle_target_temper"], st.nozzleTarget);
  if (!p["bed_temper"].isNull()) st.bedTemp = jFloat(p["bed_temper"], st.bedTemp);
  if (!p["bed_target_temper"].isNull()) st.bedTarget = jFloat(p["bed_target_temper"], st.bedTarget);
  // 腔体温度：新型号上报 print.device.ctc.info.temp（优先），传统型号上报 print.chamber_temper（回退）
  {
    float oldChamber = st.chamberTemp;
    bool fromCtc = false;
    JsonVariant ctcTemp = p["device"]["ctc"]["info"]["temp"];
    if (!ctcTemp.isNull()) {
      float v = jFloat(ctcTemp, NAN);
      if (isfinite(v) && v >= -20.0f && v <= 150.0f) {
        if (v < 0) v = 0;
        st.chamberTemp = v;
        fromCtc = true;
      }
    }
    if (!fromCtc && !p["chamber_temper"].isNull()) {
      float v = jFloat(p["chamber_temper"], NAN);
      if (isfinite(v) && v >= -20.0f && v <= 150.0f) {
        if (v < 0) v = 0;
        st.chamberTemp = v;
      }
    }
    if (st.chamberTemp != oldChamber) {
      Serial.printf("[MQTT] 打印机 %d 腔体温度 %.1f -> %.1f（来源 %s）\n", idx + 1, oldChamber, st.chamberTemp,
                    fromCtc ? "device.ctc" : "chamber_temper");
    }
  }
  if (!p["spd_lvl"].isNull()) st.speedLevel = constrain(jInt(p["spd_lvl"], st.speedLevel), 1, 4);
  if (!p["print_error"].isNull()) st.printError = jInt(p["print_error"], 0);
  if (!p["cooling_fan_speed"].isNull()) st.fanCooling = jInt(p["cooling_fan_speed"], st.fanCooling);

  if (!p["subtask_name"].isNull()) {
    const char* name = p["subtask_name"] | "";
    if (name[0] != '\0') strlcpy(st.subtask, name, sizeof(st.subtask));
  }

  // AMS 耗材（支持多台 AMS 单元；差量报文中的 ams 只有 version 字段时保持原值）
  if (!p["ams"].isNull()) {
    JsonObject ams = p["ams"].as<JsonObject>();
    if (!ams.isNull() && !ams["ams"].isNull()) {
      // 差量报文中 ams.ams 可能为空数组或缺少 tray 字段：此时保持已有 AMS 信息不变
      JsonArray units = ams["ams"].as<JsonArray>();
      bool hasTrayData = false;
      for (JsonObject unit : units) {
        if (!unit["tray"].isNull()) {
          hasTrayData = true;
          break;
        }
      }
      if (hasTrayData) {
        for (int i = 0; i < AMS_MAX_TRAYS; i++) {
          st.trays[i].present = false;
          st.trays[i].remain = -1;
          st.trays[i].color = 0x808080;
          st.trays[i].type[0] = '\0';
        }
        int count = 0;
        int unitIdx = 0;
        for (int i = 0; i < AMS_MAX_UNITS; i++) st.amsSlots[i] = 0;
        for (JsonObject unit : units) {
          if (unitIdx >= AMS_MAX_UNITS) break;
          if (unitIdx == 0) {
            if (!unit["temp"].isNull()) st.amsTemp = (int)lroundf(jFloat(unit["temp"], (float)st.amsTemp));
            if (!unit["humidity"].isNull()) st.amsHumidity = jInt(unit["humidity"], st.amsHumidity);
          }
          JsonArray trays = unit["tray"].as<JsonArray>();
          int slots = 0;
          if (!trays.isNull()) {
            for (JsonObject t : trays) {
              int id = jInt(t["id"], -1);
              if (id < 0 || id >= AMS_MAX_SLOTS) continue;
              if (id + 1 > slots) slots = id + 1;
              const char* type = t["tray_type"] | "";
              if (type[0] == '\0') continue;   // 空槽
              AmsTray& tray = st.trays[unitIdx * AMS_MAX_SLOTS + id];
              strlcpy(tray.type, type, sizeof(tray.type));
              tray.color = parseHexColor(t["tray_color"] | "");
              tray.remain = jInt(t["remain"], -1);
              tray.present = true;
              count++;
            }
          }
          // 普通 AMS 固定 4 槽；AMS 3H 上报 9 个 tray（id 0~8）
          if (slots < 4) slots = 4;
          if (slots > AMS_MAX_SLOTS) slots = AMS_MAX_SLOTS;
          st.amsSlots[unitIdx] = (uint8_t)slots;
          unitIdx++;
        }
        st.amsUnits = unitIdx;
        st.trayCount = count;
      }
    }
  }

  st.hasReport = true;
  st.lastReportMs = millis();
  printerStateUnlock();
}

// 处理打印机上报：主题 device/<序列号>/report，按序列号匹配对应槽位
void onMqttMessage(char* topic, byte* payload, unsigned int len) {
  if (!topic) return;
  const char* p = strstr(topic, "device/");
  if (!p) return;
  p += 7;
  const char* slash = strchr(p, '/');
  if (!slash) return;
  size_t snLen = (size_t)(slash - p);
  if (snLen == 0 || snLen >= sizeof(PrinterConfig::serial)) return;
  if (strncmp(slash, "/report", 7) != 0) return;

  int idx = -1;
  for (int i = 0; i < MAX_PRINTERS; i++) {
    Slot& s = g_slots[i];
    if (!s.created || !s.cfg.bound) continue;
    if (strlen(s.cfg.serial) == snLen && strncmp(s.cfg.serial, p, snLen) == 0) {
      idx = i;
      break;
    }
  }
  if (idx < 0) return;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload, len, DeserializationOption::Filter(g_filter));
  if (err) {
    Serial.printf("[MQTT] 打印机 %d JSON 解析失败: %s (长度 %u)\n", idx + 1, err.c_str(), len);
    return;
  }
  JsonObject print = doc["print"].as<JsonObject>();
  if (print.isNull()) return;

  // msg:0 = 全量快照（连接后由 pushall 触发）；msg:1 = 差量报文，需与已有状态合并
  bool full = ((print["msg"] | -1) == 0);
  if (full && !print["gcode_state"].isNull()) {
    // 全量快照先清空旧状态，避免残留上一次任务的信息（保留连接标志）
    printerStateLock();
    PrinterState& st = printerStateRef((uint8_t)idx);
    bool mc = st.mqttConnected;
    printerStateFillDefaults(st);
    st.mqttConnected = mc;
    printerStateUnlock();
    g_slots[idx].gotFull = true;
  }
  applyReport((uint8_t)idx, print);
}

void destroySlot(uint8_t idx, bool resetState) {
  Slot& s = g_slots[idx];
  if (g_mqttMutex) xSemaphoreTake(g_mqttMutex, portMAX_DELAY);
  if (s.mqtt) {
    if (s.mqtt->connected()) s.mqtt->disconnect();
    delete s.mqtt;
    s.mqtt = nullptr;
  }
  if (s.tls) {
    delete s.tls;
    s.tls = nullptr;
  }
  if (g_mqttMutex) xSemaphoreGive(g_mqttMutex);
  s.created = false;
  s.connected = false;
  s.hasTried = false;
  s.backoff = 0;
  s.gotFull = false;
  s.pushAllTries = 0;
  s.lastPushAllMs = 0;
  s.cfg.bound = false;
  if (resetState) {
    printerStateReset(idx);
  } else {
    setMqttConnected(idx, false);
  }
}

// MQTT 后台任务：统一管理最多 2 台打印机的 MQTT 连接
void mqttTask(void* arg) {
  (void)arg;
  uint8_t rr = 0;

  for (;;) {
    bool wifiOk = WifiManager::isConnected();
    bool suspended = g_otaSuspend;

    // Phase A：按配置变化重建 / 销毁槽位（按槽位独立版本号：绑定 / 编辑第 2 台不会影响第 1 台已连接的打印机）
    int active = 0;
    for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
      Slot& s = g_slots[i];
      uint32_t ver = printerSlotVersion(i);

      if (s.created && (s.seenVersion != ver || suspended)) {
        bool resetState = suspended ? false : true;
        destroySlot(i, resetState);
        if (suspended) s.seenVersion = 0;  // 恢复后按新配置重建
      }

      if (s.reconnectRequested) {
        s.reconnectRequested = false;
        if (s.created) {
          if (g_mqttMutex) xSemaphoreTake(g_mqttMutex, portMAX_DELAY);
          if (s.mqtt && s.mqtt->connected()) s.mqtt->disconnect();
          if (g_mqttMutex) xSemaphoreGive(g_mqttMutex);
          s.connected = false;
          s.hasTried = false;
          s.backoff = 0;
          s.gotFull = false;
          s.pushAllTries = 0;
          setMqttConnected(i, false);
          if (g_otaSuspend) continue;
        }
      }

      if (!s.created) {
        if (suspended || !wifiOk) continue;
        PrinterConfig pc = getPrinterConfig(i);
        if (pc.bound && pc.bindType != BIND_LAN && pc.token[0] != '\0' && pc.uid[0] == '\0') {
          // 绑定信息缺少云端 UID（异常绑定 / 旧数据可能遗留）：自动用已保存令牌解析并回写，避免一直离线
          static uint32_t lastUidTry[MAX_PRINTERS] = {0, 0};
          uint32_t nowMs = millis();
          if (lastUidTry[i] == 0 || nowMs - lastUidTry[i] >= 30000) {
            lastUidTry[i] = nowMs;
            String uid, uerr;
            if (BambuCloud::resolveUid(pc.region, pc.token, uid, uerr) && uid.length() > 0 &&
                uid.length() < sizeof(pc.uid)) {
              strlcpy(pc.uid, uid.c_str(), sizeof(pc.uid));
              setPrinterConfig(i, pc);
              Serial.printf("[绑定] 槽位 %d 缺少云端 UID，已从令牌自动恢复：%s\n", i + 1, pc.uid);
            } else {
              Serial.printf("[绑定] 槽位 %d 缺少云端 UID 且自动解析失败：%s\n", i + 1, uerr.c_str());
            }
          }
        }
        if (!pc.bound || !printerConfigValid(pc)) continue;

        if (g_mqttMutex) xSemaphoreTake(g_mqttMutex, portMAX_DELAY);
        WiFiClientSecure* tls = new WiFiClientSecure();
        if (tls) {
          tls->setInsecure();            // Bambu 打印机 / 云端使用自签或公共证书，简化校验
          tls->setHandshakeTimeout(6000);
        }
        PubSubClient* mqtt = tls ? new PubSubClient(*tls) : nullptr;
        bool bufOk = false;
        if (mqtt) {
          mqtt->setCallback(onMqttMessage);
          mqtt->setKeepAlive(30);
          mqtt->setSocketTimeout(8);
          bufOk = mqtt->setBufferSize(MQTT_BUFFER_SIZE);
        }
        if (g_mqttMutex) xSemaphoreGive(g_mqttMutex);

        if (!tls || !mqtt) {
          delete mqtt;
          delete tls;
          Serial.printf("[MQTT] 打印机 %d 内存不足（FreeHeap=%u FreePSRAM=%u），稍后重试\n", i + 1,
                        (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
          vTaskDelay(pdMS_TO_TICKS(2000));
          continue;
        }
        if (!bufOk) {
          Serial.printf("[MQTT] 警告：打印机 %d 接收缓冲 %u 字节分配失败（FreeHeap=%u FreePSRAM=%u），大报文可能被丢弃\n",
                        i + 1, (unsigned)MQTT_BUFFER_SIZE, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
        }
        Serial.printf("[MQTT] 打印机 %d 初始化完成：方式=%s FreeHeap=%u FreePSRAM=%u\n", i + 1,
                      pc.bindType == BIND_LAN ? "局域网" : "云端", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());

        s.tls = tls;
        s.mqtt = mqtt;
        s.cfg = pc;
        s.created = true;
        s.seenVersion = ver;
        s.connected = false;
        s.hasTried = false;
        s.backoff = 0;
        s.gotFull = false;
        s.pushAllTries = 0;
        s.lastPushAllMs = 0;
        s.reconnectRequested = false;
        printerStateReset(i);
      }
      if (s.created) active++;
    }
    g_activeSlots = active;

    if (suspended) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }

    // Phase B：已连接槽位收发数据；WiFi 断开则全部断开
    for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
      Slot& s = g_slots[i];
      if (!s.created) continue;
      if (!wifiOk) {
        if (s.connected) {
          if (g_mqttMutex) xSemaphoreTake(g_mqttMutex, portMAX_DELAY);
          if (s.mqtt && s.mqtt->connected()) s.mqtt->disconnect();
          if (g_mqttMutex) xSemaphoreGive(g_mqttMutex);
        }
        s.connected = false;
        s.hasTried = false;
        s.backoff = 0;
        setMqttConnected(i, false);
        continue;
      }
      if (!s.connected) continue;

      bool still = false;
      if (g_mqttMutex) xSemaphoreTake(g_mqttMutex, portMAX_DELAY);
      if (s.mqtt) {
        if (s.mqtt->connected()) s.mqtt->loop();
        still = s.mqtt->connected();
      }
      if (g_mqttMutex) xSemaphoreGive(g_mqttMutex);

      if (!still) {
        s.connected = false;
        s.hasTried = true;
        s.lastAttemptMs = millis();
        s.backoff = 1;
        s.gotFull = false;
        setMqttConnected(i, false);
        Serial.printf("[MQTT] 打印机 %d 连接已断开\n", i + 1);
        continue;
      }

      // 连接后若一直未收到全量快照（msg:0），每隔 4 秒重发一次 pushall（最多 6 次）
      if (!s.gotFull && s.pushAllTries < 6 &&
          (uint32_t)(millis() - s.lastPushAllMs) >= 4000UL) {
        s.pushAllTries++;
        s.lastPushAllMs = millis();
        if (g_mqttMutex) xSemaphoreTake(g_mqttMutex, portMAX_DELAY);
        if (s.mqtt && s.mqtt->connected()) {
          String req = String("device/") + s.cfg.serial + "/request";
          s.mqtt->publish(req.c_str(), "{\"pushing\":{\"sequence_id\":\"0\",\"command\":\"pushall\",\"version\":1,\"push_target\":1}}");
        }
        if (g_mqttMutex) xSemaphoreGive(g_mqttMutex);
      }
    }

    // Phase C：每次循环最多尝试连接一台处于退避到期的打印机，避免阻塞其它已连接设备
    if (wifiOk) {
      for (uint8_t k = 0; k < MAX_PRINTERS; k++) {
        uint8_t i = (uint8_t)((rr + k) % MAX_PRINTERS);
        Slot& s = g_slots[i];
        if (!s.created || s.connected || !s.mqtt) continue;

        uint32_t now = millis();
        if (s.hasTried && (uint32_t)(now - s.lastAttemptMs) < backoffDelay(s.backoff)) continue;

        const char* host = nullptr;
        const char* user = nullptr;
        const char* pass = nullptr;
        if (s.cfg.bindType == BIND_LAN) {
          host = s.cfg.ip;
          user = "bblp";
          pass = s.cfg.accessCode;
        } else {
          host = BambuCloud::brokerHost(s.cfg.region);
          user = s.cfg.uid;
          pass = s.cfg.token;
        }

        String clientId = String("bh-") + String((uint32_t)(ESP.getEfuseMac() & 0xFFFFFF), HEX) + "-" + String(i);
        bool ok = false;
        int rc = 0;
        Serial.printf("[MQTT] 打印机 %d 正在连接 %s（%s，uid=%s，token长度=%u，FreeHeap=%u FreePSRAM=%u）...\n", i + 1, host,
                      s.cfg.bindType == BIND_LAN ? "局域网" : "云端", s.cfg.bindType == BIND_LAN ? "bblp" : s.cfg.uid,
                      (unsigned)strlen(pass ? pass : ""), (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());

        if (g_mqttMutex) xSemaphoreTake(g_mqttMutex, portMAX_DELAY);
        if (s.mqtt) {
          s.mqtt->setServer(host, 8883);
          ok = s.mqtt->connect(clientId.c_str(), user, pass);
          rc = s.mqtt->state();
          if (ok) {
            String sub = String("device/") + s.cfg.serial + "/report";
            String req = String("device/") + s.cfg.serial + "/request";
            s.mqtt->subscribe(sub.c_str());
            // 请求全量状态 + 版本信息（多数机型连接后只推差量报文，需 pushall 触发一次全量快照）
            s.mqtt->publish(req.c_str(), "{\"pushing\":{\"sequence_id\":\"0\",\"command\":\"pushall\",\"version\":1,\"push_target\":1}}");
            s.mqtt->publish(req.c_str(), "{\"info\":{\"sequence_id\":\"0\",\"command\":\"get_version\"}}");
            s.lastPushAllMs = millis();
          }
        }
        if (g_mqttMutex) xSemaphoreGive(g_mqttMutex);

        if (ok) {
          s.connected = true;
          s.hasTried = false;
          s.backoff = 0;
          s.gotFull = false;
          s.pushAllTries = 0;
          printerStateLock();
          PrinterState& st = printerStateRef(i);
          printerStateFillDefaults(st);
          st.mqttConnected = true;
          printerStateUnlock();
          Serial.printf("[MQTT] 打印机 %d 已连接并订阅状态上报（FreeHeap=%u FreePSRAM=%u）\n", i + 1,
                        (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
        } else {
          s.hasTried = true;
          s.lastAttemptMs = millis();
          if (s.backoff < 7) s.backoff++;
          const char* rcText = "";
          switch (rc) {
            case -4: rcText = "连接超时"; break;
            case -3: rcText = "连接丢失"; break;
            case -2: rcText = "TLS/网络连接失败"; break;
            case -1: rcText = "已断开"; break;
            case 1: rcText = "协议版本不支持"; break;
            case 2: rcText = "客户端 ID 被拒绝"; break;
            case 3: rcText = "服务器不可用"; break;
            case 4: rcText = "用户名或密码错误（令牌/UID 无效或已过期）"; break;
            case 5: rcText = "未授权（令牌无效或已过期）"; break;
            default: break;
          }
          Serial.printf("[MQTT] 打印机 %d 连接失败 rc=%d（%s），%lu ms 后重试；方式=%s uid=%s token长度=%u\n", i + 1, rc,
                        rcText[0] ? rcText : "未知错误", (unsigned long)backoffDelay(s.backoff),
                        s.cfg.bindType == BIND_LAN ? "局域网" : "云端", s.cfg.bindType == BIND_LAN ? "bblp" : s.cfg.uid,
                        (unsigned)strlen(pass ? pass : ""));
        }
        rr = (uint8_t)((i + 1) % MAX_PRINTERS);
        break;  // 本轮只尝试一台
      }
    }

    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

const char* buildActionBody(const String& action, int value, uint32_t id, char* buf, size_t bufSize) {
  buf[0] = '\0';
  if (action == "pause") {
    snprintf(buf, bufSize, "{\"print\":{\"sequence_id\":\"%lu\",\"command\":\"pause\"}}", (unsigned long)id);
  } else if (action == "resume") {
    snprintf(buf, bufSize, "{\"print\":{\"sequence_id\":\"%lu\",\"command\":\"resume\"}}", (unsigned long)id);
  } else if (action == "stop") {
    snprintf(buf, bufSize, "{\"print\":{\"sequence_id\":\"%lu\",\"command\":\"stop\"}}", (unsigned long)id);
  } else if (action == "speed") {
    int sp = constrain(value, 1, 4);
    snprintf(buf, bufSize, "{\"print\":{\"sequence_id\":\"%lu\",\"command\":\"print_speed\",\"param\":\"%d\"}}",
             (unsigned long)id, sp);
  } else if (action == "light_on" || action == "light_off") {
    bool on = (action == "light_on");
    snprintf(buf, bufSize,
             "{\"system\":{\"sequence_id\":\"%lu\",\"command\":\"ledctrl\",\"led_node\":\"chamber_light\",\"led_mode\":\"%s\",\"led_switch\":%d}}",
             (unsigned long)id, on ? "on" : "off", on ? 1 : 0);
  } else if (action == "refresh") {
    snprintf(buf, bufSize, "{\"pushing\":{\"sequence_id\":\"%lu\",\"command\":\"pushall\",\"version\":1,\"push_target\":1}}", (unsigned long)id);
  }
  return buf;
}

}  // namespace

void begin() {
  if (!g_mqttMutex) g_mqttMutex = xSemaphoreCreateMutex();
  buildFilter();
  for (uint8_t i = 0; i < MAX_PRINTERS; i++) {
    g_slots[i].created = false;
    g_slots[i].seenVersion = 0;
    g_slots[i].tls = nullptr;
    g_slots[i].mqtt = nullptr;
    g_slots[i].connected = false;
    g_slots[i].hasTried = false;
    g_slots[i].backoff = 0;
    g_slots[i].lastAttemptMs = 0;
    g_slots[i].gotFull = false;
    g_slots[i].pushAllTries = 0;
    g_slots[i].lastPushAllMs = 0;
    g_slots[i].reconnectRequested = false;
    g_slots[i].cfg.bound = false;
  }
  xTaskCreate(mqttTask, "bambu_mqtt", 12288, nullptr, 2, nullptr);
}

bool isConnected(uint8_t idx) {
  return getPrinterState(idx).mqttConnected;
}

bool sendAction(uint8_t idx, const String& action, int value) {
  if (idx >= MAX_PRINTERS) return false;
  if (!g_mqttMutex) return false;
  if (xSemaphoreTake(g_mqttMutex, pdMS_TO_TICKS(120)) != pdTRUE) return false;

  Slot& s = g_slots[idx];
  bool ok = false;
  if (s.created && s.mqtt && s.mqtt->connected() && s.cfg.serial[0] != '\0') {
    String topic = String("device/") + s.cfg.serial + "/request";
    char buf[256];
    uint32_t id = ++g_seq;
    buildActionBody(action, value, id, buf, sizeof(buf));
    if (buf[0] != '\0') {
      ok = s.mqtt->publish(topic.c_str(), buf);
      if (ok) s.mqtt->loop();
    }
  }
  xSemaphoreGive(g_mqttMutex);
  return ok;
}

void requestReconnect(uint8_t idx) {
  if (idx < MAX_PRINTERS) g_slots[idx].reconnectRequested = true;
}

void requestReconnectAll() {
  for (uint8_t i = 0; i < MAX_PRINTERS; i++) g_slots[i].reconnectRequested = true;
}

void suspendForOta() {
  g_otaSuspend = true;
  uint32_t t0 = millis();
  while (g_activeSlots > 0 && (uint32_t)(millis() - t0) < 2000UL) {
    vTaskDelay(pdMS_TO_TICKS(20));
  }
  Serial.println("[MQTT] 已暂停全部打印机连接（为固件更新释放内存）");
}

void resumeAfterOta() {
  g_otaSuspend = false;
  Serial.println("[MQTT] 固件更新未完成，恢复打印机连接");
}

}  // namespace BambuMqtt
