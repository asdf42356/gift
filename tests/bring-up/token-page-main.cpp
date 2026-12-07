#include <Arduino.h>
#include <WiFi.h>
#include <math.h>

#include "config.h"
#include "net.h"
#include "secrets.h"
#include "token.h"
#include "ui.h"

static TokenSnapshot lastToken;
static bool haveToken = false;
static uint32_t nextRunMs = 0;
static uint32_t lastDrawMs = 0;

static bool tokenUnchanged(const TokenSnapshot& a, const TokenSnapshot& b) {
  if (a.providers.size() != b.providers.size()) {
    return false;
  }
  for (size_t i = 0; i < a.providers.size(); i++) {
    const TokenProvider& left = a.providers[i];
    const TokenProvider& right = b.providers[i];
    if (left.id != right.id || left.state != right.state || left.plan != right.plan ||
        left.balanceTotal != right.balanceTotal) {
      return false;
    }
    if (left.windows.size() != right.windows.size()) {
      return false;
    }
    for (size_t j = 0; j < left.windows.size(); j++) {
      if (lroundf(left.windows[j].usedPercent) != lroundf(right.windows[j].usedPercent) ||
          lroundf(left.windows[j].remainingPercent) != lroundf(right.windows[j].remainingPercent)) {
        return false;
      }
    }
  }
  return true;
}

static bool refreshToken() {
  TokenSnapshot snapshot;
  if (!tokenFetch(snapshot)) {
    Serial.println("token: fetch failed");
    if (haveToken) {
      uiDrawToken(lastToken, false);
      lastDrawMs = millis();
    } else {
      uiDrawMessage("Token 获取失败", "请检查主机桥接地址与 token");
    }
    return false;
  }

  bool redraw = !haveToken || !tokenUnchanged(lastToken, snapshot) ||
                millis() - lastDrawMs > 60UL * 60UL * 1000UL;

  lastToken = snapshot;
  haveToken = true;

  if (redraw) {
    uiDrawToken(snapshot, true);
    lastDrawMs = millis();
  } else {
    Serial.println("token: unchanged, skip screen refresh");
  }
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println();
  Serial.println("=== Gift token display v0.1 ===");

  uiBegin();

  if (strlen(WIFI_SSID) == 0) {
    Serial.println("wifi: credentials empty");
    uiDrawMessage("未配置 Wi-Fi", "请编辑 firmware/include/secrets.h");
    return;
  }

  if (!netConnectWifi(WIFI_TIMEOUT_MS)) {
    uiDrawMessage("网络连接失败", "请检查 secrets.h 中的 Wi-Fi 信息");
    nextRunMs = millis() + RETRY_INTERVAL_MS;
    return;
  }

  netSyncTime(NTP_TIMEOUT_MS);
  bool ok = refreshToken();
  nextRunMs = millis() + (ok ? TOKEN_REFRESH_INTERVAL_MS : RETRY_INTERVAL_MS);
}

void loop() {
  if (strlen(WIFI_SSID) == 0) {
    delay(1000);
    return;
  }

  if (millis() < nextRunMs) {
    delay(200);
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    netConnectWifi(WIFI_TIMEOUT_MS);
  }

  bool ok = refreshToken();
  nextRunMs = millis() + (ok ? TOKEN_REFRESH_INTERVAL_MS : RETRY_INTERVAL_MS);
}
