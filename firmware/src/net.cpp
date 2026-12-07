#include "net.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>

#include "config.h"
#include "secrets.h"

bool netConnectWifi(uint32_t timeoutMs) {
  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.printf("wifi: connecting to \"%s\"", WIFI_SSID);
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("wifi: connected, ip=%s rssi=%d\n",
                  WiFi.localIP().toString().c_str(), WiFi.RSSI());
    return true;
  }

  Serial.printf("wifi: failed, status=%d\n", (int)WiFi.status());
  return false;
}

bool netSyncTime(uint32_t timeoutMs) {
  configTime(TIMEZONE_OFFSET_SEC, 0, NTP_SERVER_1, NTP_SERVER_2, NTP_SERVER_3);

  struct tm timeinfo;
  uint32_t start = millis();
  while (millis() - start < timeoutMs) {
    if (getLocalTime(&timeinfo, 1000) && timeinfo.tm_year + 1900 >= 2024) {
      Serial.printf("ntp: %04d-%02d-%02d %02d:%02d:%02d\n",
                    timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                    timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
      return true;
    }
  }

  Serial.println("ntp: sync failed");
  return false;
}

bool netHttpGet(const String& url, String& body, uint32_t timeoutMs) {
  HTTPClient http;
  http.setTimeout(timeoutMs);
  http.setConnectTimeout(timeoutMs);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  bool started = false;
  if (url.startsWith("https://")) {
    static WiFiClientSecure secureClient;
    secureClient.setInsecure();  // 原型阶段不校验证书
    secureClient.setHandshakeTimeout(8);  // seconds; avoid 120s stalls
    started = http.begin(secureClient, url);
  } else {
    static WiFiClient plainClient;
    plainClient.setTimeout(timeoutMs);
    started = http.begin(plainClient, url);
  }

  if (!started) {
    Serial.printf("http: begin failed for %s\n", url.c_str());
    return false;
  }

  http.setUserAgent("GiftTokenTerminal/0.1");
  Serial.printf("http: GET %s (heap %u)\n", url.c_str(), (unsigned)ESP.getFreeHeap());
  uint32_t startedAt = millis();
  int status = http.GET();
  Serial.printf("http: status=%d in %lu ms (heap %u)\n",
                status, (unsigned long)(millis() - startedAt), (unsigned)ESP.getFreeHeap());
  if (status == HTTP_CODE_OK) {
    body = http.getString();
    Serial.printf("http: body %u bytes\n", (unsigned)body.length());
  } else {
    Serial.printf("http: error %s\n", http.errorToString(status).c_str());
  }
  http.end();
  return status == HTTP_CODE_OK;
}
