#pragma once
#include <Arduino.h>

// 局域网拓竹打印机发现（SSDP，UDP 2021，M-SEARCH / NOTIFY 广播）
namespace LanDiscovery {

struct Device {
  char ip[16];
  char serial[32];
  char model[24];
  char name[48];
  char mode[12];    // lan = 仅局域网模式, cloud = 云端模式
  char bind[12];    // occupied / free
};

const size_t MAX_DEVICES = 8;

// 阻塞扫描，最多等待 timeoutMs 毫秒，返回发现的打印机数量（按 IP/序列号去重）
size_t scan(Device* out, size_t maxCount, uint16_t timeoutMs = 5500);

}  // namespace LanDiscovery
