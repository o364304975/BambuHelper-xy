#pragma once
#include <Arduino.h>

namespace WifiManager {

void begin();
void loop();

bool isConnected();       // 已连接路由器
bool isApMode();          // 配网热点是否开启
String staIp();           // 路由器侧 IP，未连接返回 "0.0.0.0"
String staSsid();         // 当前连接的 WiFi 名称
String apSsid();          // 配网热点名称
int rssi();               // 信号强度 dBm，未连接返回 0
String scanJson();        // 扫描附近 WiFi，返回 JSON 数组 [{"ssid","rssi","sec"}]
void startProvision();    // 进入重新配网模式：清空已保存的 WiFi 配置并开启配网热点

}  // namespace WifiManager
