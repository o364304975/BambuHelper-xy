#pragma once
#include <Arduino.h>

// 云端登录凭据持久化（与打印机槽位解耦，保存在 NVS）
// 目的：令牌 / 账号只需登录一次，之后绑定 / 解绑 / 重新绑定打印机都无需再次登录或输入令牌
struct CloudCred {
  uint8_t mode;        // 1 = 令牌（BIND_TOKEN），2 = 账号（BIND_ACCOUNT）
  char region;         // 'c' 中国区 / 'g' 国际区
  char token[768];     // 云端访问令牌（JWT）
  char uid[24];        // 云端用户 UID（u_<uid>）
  char account[64];    // Bambu 账号（账号模式）
  char password[64];   // 账号密码（账号模式，仅保存在本机，用于令牌过期时自动重新登录）
};

void cloudStoreInit();

// 读取指定模式保存的凭据（mode：1 令牌 / 2 账号）；有记录返回 true（token 可能为空）
bool cloudStoreGet(uint8_t mode, CloudCred& out);

// 按账号查找已保存的账号凭据（忽略大小写）
bool cloudStoreFindForAccount(const char* account, CloudCred& out);

// 查找任意可复用的已保存令牌（优先同区域），token 必须非空
bool cloudStoreFindAnyToken(char region, CloudCred& out);

// 取最近保存的账号凭据（账号非空即可），用于回填账号输入框
bool cloudStoreAnyAccount(CloudCred& out);

// 保存 / 合并凭据：非空字段覆盖，账号变化时清空旧令牌与旧密码
void cloudStoreSave(uint8_t mode, const char* region, const char* token, const char* uid,
                    const char* account, const char* password);

// 仅刷新已保存记录的令牌与 UID（令牌过期自动重新登录后调用）
bool cloudStoreUpdateToken(uint8_t mode, const char* token, const char* uid);

// 清空全部云端凭据（恢复出厂时调用）
void cloudStoreClear();
