#include "ota_update.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include "config.h"
#include "net.h"

OtaCheckResult otaCheck(OtaInfo& info) {
  if (OTA_MANIFEST_URL[0] == '\0') {
    Serial.println("ota-update: manifest url not configured, skip");
    return OTA_UP_TO_DATE;
  }

  String body;
  if (!netHttpGet(OTA_MANIFEST_URL, body, HTTP_TIMEOUT_MS)) {
    Serial.println("ota-update: manifest fetch failed");
    return OTA_CHECK_FAILED;
  }

  JsonDocument doc;
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    Serial.println("ota-update: bad manifest");
    return OTA_CHECK_FAILED;
  }

  int version = doc["version"].as<int>();
  if (version <= FW_VERSION_NUM) {
    Serial.printf("ota-update: up to date (local %d, remote %d)\n",
                  FW_VERSION_NUM, version);
    return OTA_UP_TO_DATE;
  }

  const char* url = doc["url"].as<const char*>();
  if (!url || !url[0]) {
    Serial.println("ota-update: manifest has no url");
    return OTA_CHECK_FAILED;
  }

  info.version = version;
  info.url = url;
  info.size = doc["size"].as<size_t>();
  info.md5 = doc["md5"].as<String>();
  Serial.printf("ota-update: new version %d (local %d), %u bytes\n", version,
                FW_VERSION_NUM, (unsigned)info.size);
  return OTA_HAS_UPDATE;
}

bool otaApply(const OtaInfo& info) {
  WiFiClientSecure client;
  client.setInsecure();  // 与天气接口一致：原型阶段不校验证书
  client.setHandshakeTimeout(8);

  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  if (!http.begin(client, info.url)) {
    Serial.println("ota-update: begin failed");
    return false;
  }

  int status = http.GET();
  if (status != HTTP_CODE_OK) {
    Serial.printf("ota-update: download failed, status=%d\n", status);
    http.end();
    return false;
  }

  int size = http.getSize();
  if (size <= 0 && info.size > 0) {
    size = (int)info.size;
  }
  if (!Update.begin(size > 0 ? size : UPDATE_SIZE_UNKNOWN)) {
    Update.printError(Serial);
    http.end();
    return false;
  }
  if (info.md5.length() == 32) {
    Update.setMD5(info.md5.c_str());
  }

  WiFiClient* stream = http.getStreamPtr();
  uint8_t buffer[1024];
  size_t written = 0;
  uint32_t lastDataMs = millis();
  while (http.connected() && (info.size == 0 || written < info.size)) {
    size_t available = stream->available();
    if (available == 0) {
      if (millis() - lastDataMs > HTTP_TIMEOUT_MS) {
        Serial.println("ota-update: download stalled");
        break;
      }
      delay(1);
      continue;
    }
    size_t len = stream->readBytes(buffer, available < sizeof(buffer)
                                                   ? available
                                                   : sizeof(buffer));
    if (Update.write(buffer, len) != len) {
      Serial.println("ota-update: flash write failed");
      break;
    }
    written += len;
    lastDataMs = millis();
  }
  http.end();

  // Update.end() 内部会按 setMD5 校验整个镜像，不匹配时返回 false
  if (!Update.end(true)) {
    Serial.println("ota-update: apply failed (size/checksum mismatch)");
    Update.printError(Serial);
    Update.abort();
    return false;
  }

  Serial.printf("ota-update: applied %u bytes, rebooting\n",
                (unsigned)written);
  delay(500);
  ESP.restart();
  return true;  // 不可达：restart 后不会返回
}
