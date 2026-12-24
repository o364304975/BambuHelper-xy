#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// Bambu Lab 云端接口（登录 / 验证码登录 / 解析 UID / 设备列表）
// 区域：'c' = 中国（api.bambulab.cn / cn.mqtt.bambulab.com）
//       'g' = 国际（api.bambulab.com / us.mqtt.bambulab.com）
namespace BambuCloud {

const char* apiBase(char region);
const char* brokerHost(char region);

// 账号密码登录结果码
enum LoginCode {
  LOGIN_OK = 0,          // 直接登录成功，tokenOut 有效
  LOGIN_NEED_CODE = 1,   // 需要邮箱/短信验证码，已尝试发送验证码，调用 loginWithCode
  LOGIN_NEED_TFA = 2,    // 需要两步验证（2FA），建议改用令牌方式
  LOGIN_FAILED = -1      // 失败，err 为原因
};

// 第一步：账号密码登录
int loginStart(char region, const char* account, const char* password, String& tokenOut, String& err);

// 第二步：验证码登录（账号 + 验证码，验证码由拓竹云端发送到邮箱/手机）
bool loginWithCode(char region, const char* account, const char* code, String& tokenOut, String& err);

// 请求云端向账号（邮箱/手机号）发送登录验证码
bool sendCode(char region, const char* account, String& err);

// 兼容旧接口：仅账号密码直接登录（需要验证码时返回 false）
bool login(char region, const char* account, const char* password, String& tokenOut, String& err);

// 用令牌查询用户 UID，返回 MQTT 用户名（u_<uid>）
bool resolveUid(char region, const char* token, String& uidOut, String& err);

// 用令牌查询账号下已绑定的打印机，返回数组 [{"id","name","model","online"}]
bool listDevices(char region, const char* token, JsonDocument& out, String& err);

}  // namespace BambuCloud
