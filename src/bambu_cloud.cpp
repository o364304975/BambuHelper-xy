#include "bambu_cloud.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

namespace BambuCloud {
namespace {

// 拓竹云端（Cloudflare）会拦截 ESP32 HTTPClient 默认的 User-Agent（返回 403 HTML 挑战页），
// 必须使用 BambuStudio 风格的 User-Agent 与客户端标识头。
const char* kUserAgent = "BambuStudio/01.09.03.50";
const char* kClientVer = "01.09.03.50";

bool httpJson(const char* method, const String& url, const char* bearer, const String& body,
              JsonDocument& doc, int& status, String& err) {
  WiFiClientSecure client;
  client.setInsecure();          // 简化证书校验，仅用于访问 Bambu 官方云端 API
  client.setTimeout(8);
  HTTPClient http;
  http.setTimeout(9000);
  http.setConnectTimeout(9000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(client, url)) {
    err = "无法创建 HTTPS 连接";
    return false;
  }
  http.setUserAgent(kUserAgent);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Accept", "application/json");
  http.addHeader("Accept-Language", "zh-CN,zh;q=0.9");
  http.addHeader("X-BBL-Client-Name", "BambuStudio");
  http.addHeader("X-BBL-Client-Version", kClientVer);
  http.addHeader("X-BBL-Client-Type", "slicer");
  if (bearer && bearer[0]) http.addHeader("Authorization", String("Bearer ") + bearer);

  int code = 0;
  if (!strcmp(method, "POST")) code = http.POST(body);
  else code = http.GET();
  status = code;
  if (code <= 0) {
    err = String("网络请求失败：") + HTTPClient::errorToString(code);
    http.end();
    return false;
  }
  String resp = http.getString();
  http.end();

  DeserializationError de = deserializeJson(doc, resp);
  if (de) {
    String snip = resp.substring(0, 72);
    snip.replace("\r", " ");
    snip.replace("\n", " ");
    err = String("云端响应解析失败（HTTP ") + code + "）";
    if (resp.length() == 0) err += "：云端未返回内容";
    else err += "：" + snip;
    return false;
  }
  return true;
}

String errFromResp(JsonDocument& resp, int status) {
  const char* msg = resp["message"] | "";
  const char* er = resp["error"] | "";
  if (msg[0] != '\0' && strcmp(msg, "success") != 0) return String(msg);
  if (er[0] != '\0') return String(er);
  if (status == 401 || status == 403) return String("鉴权失败（HTTP ") + status + "），请检查账号密码或令牌";
  return String("云端返回错误（HTTP ") + status + "）";
}

// ---- 轻量 Base64Url 解码（用于从 JWT 中提取 username 作为 UID 兜底）----
int b64val(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '-') return 62;
  if (c == '_') return 63;
  return -1;
}

String decodeJwtPayload(const char* token) {
  if (!token) return String();
  const char* p1 = strchr(token, '.');
  if (!p1) return String();
  const char* start = p1 + 1;
  const char* end = strchr(start, '.');
  if (!end) return String();
  size_t len = (size_t)(end - start);
  if (len == 0 || len > 1024) return String();

  String out;
  out.reserve(len * 3 / 4 + 4);
  int val = 0, bits = 0;
  for (size_t i = 0; i < len; i++) {
    int d = b64val(start[i]);
    if (d < 0) continue;
    val = (val << 6) | d;
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      out += (char)((val >> bits) & 0xFF);
    }
  }
  return out;
}

String jwtClaim(const char* token, const char* key) {
  String payload = decodeJwtPayload(token);
  if (payload.length() == 0) return String();
  String pat = String("\"") + key + "\"";
  int idx = payload.indexOf(pat);
  if (idx < 0) return String();
  int colon = payload.indexOf(':', idx + pat.length());
  if (colon < 0) return String();
  int q1 = payload.indexOf('"', colon + 1);
  if (q1 < 0) return String();
  // 冒号与引号之间只允许空白
  for (int i = colon + 1; i < q1; i++) {
    char c = payload[i];
    if (c != ' ' && c != '\t' && c != '\r' && c != '\n') return String();
  }
  int q2 = payload.indexOf('"', q1 + 1);
  if (q2 < 0) return String();
  return payload.substring(q1 + 1, q2);
}

String stripUidPrefix(String uid) {
  uid.trim();
  if (uid.startsWith("u_")) uid = uid.substring(2);
  return uid;
}

}  // namespace

const char* apiBase(char region) {
  return (region == 'g') ? "https://api.bambulab.com" : "https://api.bambulab.cn";
}

const char* brokerHost(char region) {
  return (region == 'g') ? "us.mqtt.bambulab.com" : "cn.mqtt.bambulab.com";
}

bool sendCode(char region, const char* account, String& err) {
  err = "";
  if (!account || account[0] == '\0') {
    err = "账号为空";
    return false;
  }
  bool isEmail = (strchr(account, '@') != nullptr);
  JsonDocument req;
  if (isEmail) {
    req["email"] = account;
    req["type"] = "codeLogin";
  } else {
    req["phone"] = account;
    req["type"] = "codeLogin";
  }
  String body;
  serializeJson(req, body);

  String url = String(apiBase(region)) +
               (isEmail ? "/v1/user-service/user/sendemail/code" : "/v1/user-service/user/sendsmscode");
  JsonDocument resp;
  int status = 0;
  String herr;
  if (!httpJson("POST", url, nullptr, body, resp, status, herr)) {
    err = herr;
    return false;
  }
  if (status < 200 || status >= 300) {
    err = errFromResp(resp, status);
    return false;
  }
  return true;
}

int loginStart(char region, const char* account, const char* password, String& tokenOut, String& err) {
  tokenOut = "";
  err = "";
  if (!account || account[0] == '\0' || !password || password[0] == '\0') {
    err = "账号和密码不能为空";
    return LOGIN_FAILED;
  }
  JsonDocument req;
  req["account"] = account;
  req["password"] = password;
  req["apiError"] = "";
  String body;
  serializeJson(req, body);

  JsonDocument resp;
  int status = 0;
  String url = String(apiBase(region)) + "/v1/user-service/user/login";
  if (!httpJson("POST", url, nullptr, body, resp, status, err)) return LOGIN_FAILED;

  const char* tok = resp["accessToken"] | "";
  if (tok && tok[0] != '\0') {
    tokenOut = tok;
    return LOGIN_OK;
  }
  const char* loginType = resp["loginType"] | "";
  if (!strcmp(loginType, "verifyCode")) {
    // 触发云端发送验证码（若云端在登录请求时已自动发送，此调用失败也不影响）
    String sendErr;
    sendCode(region, account, sendErr);
    return LOGIN_NEED_CODE;
  }
  if (!strcmp(loginType, "tfa")) {
    err = "该账号启用了两步验证（2FA），无法直接密码登录，请改用「令牌」方式绑定";
    return LOGIN_NEED_TFA;
  }
  err = String("登录失败：") + errFromResp(resp, status);
  return LOGIN_FAILED;
}

bool loginWithCode(char region, const char* account, const char* code, String& tokenOut, String& err) {
  tokenOut = "";
  err = "";
  if (!account || account[0] == '\0') {
    err = "账号不能为空";
    return false;
  }
  if (!code || code[0] == '\0') {
    err = "验证码不能为空";
    return false;
  }
  JsonDocument req;
  req["account"] = account;
  req["code"] = code;
  String body;
  serializeJson(req, body);

  JsonDocument resp;
  int status = 0;
  String url = String(apiBase(region)) + "/v1/user-service/user/login";
  if (!httpJson("POST", url, nullptr, body, resp, status, err)) return false;

  const char* tok = resp["accessToken"] | "";
  if (tok && tok[0] != '\0') {
    tokenOut = tok;
    return true;
  }
  const char* loginType = resp["loginType"] | "";
  if (!strcmp(loginType, "tfa")) {
    err = "该账号启用了两步验证（2FA），请改用「令牌」方式绑定";
    return false;
  }
  err = String("验证码登录失败：") + errFromResp(resp, status);
  return false;
}

bool login(char region, const char* account, const char* password, String& tokenOut, String& err) {
  int r = loginStart(region, account, password, tokenOut, err);
  if (r == LOGIN_NEED_CODE) {
    err = "该账号登录需要邮箱/短信验证码，请打开打印机绑定页输入验证码，或改用「令牌」方式绑定";
    return false;
  }
  return r == LOGIN_OK;
}

bool resolveUid(char region, const char* token, String& uidOut, String& err) {
  uidOut = "";
  if (!token || token[0] == '\0') {
    err = "令牌为空";
    return false;
  }

  // 1) 优先从令牌 JWT 负载中解析 username / preferred_username
  String claim = jwtClaim(token, "preferred_username");
  if (claim.length() == 0) claim = jwtClaim(token, "username");
  if (claim.length() > 0) {
    claim = stripUidPrefix(claim);
    if (claim.length() > 0) {
      uidOut = String("u_") + claim;
      return true;
    }
  }

  // 2) 调用云端接口获取数字 uid
  JsonDocument resp;
  int status = 0;
  String url = String(apiBase(region)) + "/v1/design-user-service/my/preference";
  String httpErr;
  if (httpJson("GET", url, token, "", resp, status, httpErr)) {
    String uid;
    if (resp["uid"].is<const char*>()) {
      uid = resp["uid"].as<const char*>();
    } else if (resp["uid"].is<double>()) {
      char buf[24];
      snprintf(buf, sizeof(buf), "%.0f", resp["uid"].as<double>());
      uid = buf;
    } else if (resp["uid"].is<long long>()) {
      uid = String((long long)resp["uid"].as<long long>());
    }
    uid = stripUidPrefix(uid);
    if (uid.length() > 0) {
      uidOut = String("u_") + uid;
      return true;
    }
  }

  err = (status == 401 || status == 403)
            ? "令牌无效或已过期，请重新获取访问令牌"
            : "无法从令牌解析用户 ID，请检查网络或手动填写 UID（u_ 开头的 MQTT 用户名）";
  return false;
}

bool listDevices(char region, const char* token, JsonDocument& out, String& err) {
  int status = 0;
  JsonDocument resp;
  String url = String(apiBase(region)) + "/v1/iot-service/api/user/bind";
  if (!httpJson("GET", url, token, "", resp, status, err)) return false;

  JsonArray arr = resp["devices"].as<JsonArray>();
  if (arr.isNull()) {
    if (status == 401 || status == 403) err = "令牌无效或已过期，无法获取设备列表";
    else err = String("未获取到账号下的打印机列表（HTTP ") + status + "）";
    return false;
  }
  out.clear();
  JsonArray oarr = out.to<JsonArray>();
  for (JsonObject d : arr) {
    JsonObject o = oarr.add<JsonObject>();
    o["id"] = d["dev_id"] | "";
    o["name"] = d["name"] | "";
    o["model"] = d["dev_model_name"] | "";
    o["online"] = d["online"] | false;
  }
  return true;
}

}  // namespace BambuCloud
