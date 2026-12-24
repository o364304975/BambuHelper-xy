#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// 固件自动检测升级：读取 GitHub 仓库根目录 version.json（jsDelivr / raw 多线路回退），
// 版本更高时按配置自动下载 .bin 并写入备用 OTA 分区，完成后自动重启。
namespace OtaUpdate {

void begin();                                   // 启动后台检测任务
void fillState(JsonObject o);                   // /api/status 中的 ota 字段
bool checkNow(String& latest, String& notes, bool& hasNew, String& err);  // 立即检查（同步，Web 手动检查）
void requestUpgrade();                          // 异步：下载并升级已检测到的新版本
bool isBusy();
bool requestCheck();                            // 异步：后台检查更新（不阻塞 Web / 屏幕）
bool isUpgrading();                             // 正在下载写入固件（屏幕显示升级进度用）
int upgradeProgress();                          // 升级进度 0~100
String upgradeVersion();                        // 正在升级的目标版本
String latestVersion();                        // 最近一次检测到的最新版本（未检测过返回空）
String downloadVersion();                      // 手动下载应使用的版本（有更新用最新，否则用当前版本）

}  // namespace OtaUpdate
