#include <Arduino.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <math.h>

#include "config.h"
#include "net.h"
#include "ota_update.h"
#include "secrets.h"
#include "sensor_aht10.h"
#include "token.h"
#include "ui.h"
#include "weather.h"

// EC11: A=GPIO4, B=GPIO5, SW=GPIO6, C/2=GND, internal pull-ups
static const int PIN_ENC_A = 4;
static const int PIN_ENC_B = 5;
static const int PIN_ENC_SW = 6;

static const int8_t QUAD_TABLE[16] = {
    0, -1,  1,  0,
    1,  0,  0, -1,
   -1,  0,  0,  1,
    0,  1, -1,  0,
};

struct StableInput {
  uint8_t pin;
  bool stable;
  bool candidate;
  uint32_t candidateSince;
};

static StableInput inputA;
static StableInput inputB;
static uint8_t encoderHistory = 0;
static uint8_t lastEncodedState = 0xFF;
static int32_t quarterCount = 0;
static int32_t lastDetents = 0;
static bool buttonRaw = HIGH;
static bool buttonStable = HIGH;
static uint32_t buttonChangedMs = 0;

enum Page {
  PAGE_TOKEN = 0,
  PAGE_WEATHER = 1,
  PAGE_COUNT = 2,
};

// 旋钮还没接，默认直接显示天气页；接上 EC11 后可改回 PAGE_TOKEN。
static Page currentPage = PAGE_WEATHER;
static TokenSnapshot lastToken;
static WeatherData lastWeather;
static IndoorData lastIndoor;
static bool haveToken = false;
static bool haveWeather = false;
static uint32_t nextRunMs = 0;
static uint32_t lastDrawMs = 0;
static uint32_t nextOtaCheckMs = 15UL * 1000UL;  // 开机先渲染，再检查更新
static const uint32_t OTA_CHECK_INTERVAL = 24UL * 60UL * 60UL * 1000UL;
static const uint32_t OTA_RETRY_INTERVAL = 60UL * 60UL * 1000UL;

static void initInput(StableInput& input, uint8_t pin) {
  pinMode(pin, INPUT_PULLUP);
  input.pin = pin;
  input.stable = digitalRead(pin);
  input.candidate = input.stable;
  input.candidateSince = millis();
}

static bool readStable(StableInput& input) {
  bool raw = digitalRead(input.pin);
  uint32_t now = millis();
  if (raw != input.candidate) {
    input.candidate = raw;
    input.candidateSince = now;
  }
  if (input.candidate != input.stable && now - input.candidateSince >= 3) {
    input.stable = input.candidate;
  }
  return input.stable;
}

static bool tokenUnchanged(const TokenSnapshot& a, const TokenSnapshot& b) {
  if (a.providers.size() != b.providers.size()) {
    return false;
  }
  for (size_t i = 0; i < a.providers.size(); i++) {
    const TokenProvider& left = a.providers[i];
    const TokenProvider& right = b.providers[i];
    if (left.id != right.id || left.state != right.state || left.plan != right.plan ||
        left.balanceTotal != right.balanceTotal || left.balanceGranted != right.balanceGranted) {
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

static bool weatherUnchanged(const WeatherData& a, const WeatherData& b) {
  if (a.city != b.city || a.code != b.code || a.isDay != b.isDay ||
      a.aqiValid != b.aqiValid || a.aqi != b.aqi ||
      a.hourlyCount != b.hourlyCount || a.dailyCount != b.dailyCount) {
    return false;
  }
  if (lroundf(a.temperature) != lroundf(b.temperature) ||
      lroundf(a.apparent) != lroundf(b.apparent) ||
      lroundf(a.humidity) != lroundf(b.humidity) ||
      lroundf(a.windSpeed) != lroundf(b.windSpeed) ||
      lroundf(a.tempMax) != lroundf(b.tempMax) ||
      lroundf(a.tempMin) != lroundf(b.tempMin) ||
      lroundf(a.windGust) != lroundf(b.windGust) ||
      lroundf(a.pressure) != lroundf(b.pressure) ||
      lroundf(a.uvIndex) != lroundf(b.uvIndex) ||
      ((a.windDirection + 22) % 360) / 45 !=
          ((b.windDirection + 22) % 360) / 45 ||
      a.sunriseMin != b.sunriseMin || a.sunsetMin != b.sunsetMin ||
      a.todayRain != b.todayRain ||
      fabsf(a.precipitation - b.precipitation) >= 0.05f) {
    return false;
  }
  for (uint8_t i = 0; i < a.hourlyCount; i++) {
    if (a.hourly[i].hour != b.hourly[i].hour ||
        a.hourly[i].temp != b.hourly[i].temp ||
        a.hourly[i].rain != b.hourly[i].rain) {
      return false;
    }
  }
  for (uint8_t i = 0; i < a.dailyCount; i++) {
    if (a.daily[i].weekday != b.daily[i].weekday ||
        a.daily[i].code != b.daily[i].code || a.daily[i].hi != b.daily[i].hi ||
        a.daily[i].lo != b.daily[i].lo || a.daily[i].rain != b.daily[i].rain) {
      return false;
    }
  }
  return true;
}

static bool indoorUnchanged(const IndoorData& a, const IndoorData& b) {
  if (a.valid != b.valid) {
    return false;
  }
  if (!a.valid) {
    return true;
  }
  return lroundf(a.temperature) == lroundf(b.temperature) &&
         lroundf(a.humidity) == lroundf(b.humidity);
}

static uint32_t pageIntervalMs() {
  return currentPage == PAGE_TOKEN ? TOKEN_REFRESH_INTERVAL_MS : REFRESH_INTERVAL_MS;
}

static bool refreshTokenPage(bool force) {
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

  bool redraw = force || !haveToken || !tokenUnchanged(lastToken, snapshot) ||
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

static bool refreshWeatherPage(bool force) {
  IndoorData indoor;
  if (!aht10Read(indoor)) {
    indoor = IndoorData();
  }

  WeatherData data;
  if (!weatherFetch(data)) {
    Serial.println("weather: fetch failed");
    if (haveWeather) {
      uiDrawWeather(lastWeather, "缓存", lastIndoor);
      lastDrawMs = millis();
    } else {
      uiDrawMessage("天气获取失败", "请检查网络后重试");
    }
    return false;
  }

  bool redraw = force || !haveWeather || !weatherUnchanged(lastWeather, data) ||
                !indoorUnchanged(lastIndoor, indoor) ||
                millis() - lastDrawMs > 60UL * 60UL * 1000UL;

  lastWeather = data;
  lastIndoor = indoor;
  haveWeather = true;

  if (redraw) {
    uiDrawWeather(data, "实时", indoor);
    lastDrawMs = millis();
  } else {
    Serial.println("weather: unchanged, skip screen refresh");
  }
  return true;
}

static bool renderCurrentPage(bool force) {
  if (currentPage == PAGE_TOKEN) {
    return refreshTokenPage(force);
  }
  return refreshWeatherPage(force);
}

static void checkFirmwareUpdate() {
  Serial.println("ota-update: checking");
  OtaInfo info;
  OtaCheckResult result = otaCheck(info);
  if (result == OTA_UP_TO_DATE) {
    nextOtaCheckMs = millis() + OTA_CHECK_INTERVAL;
    return;
  }
  if (result == OTA_CHECK_FAILED) {
    nextOtaCheckMs = millis() + OTA_RETRY_INTERVAL;
    return;
  }

  // 更新期间屏幕提示；固件约 1.8MB，下载加写入需要几十秒
  uiDrawMessage("固件更新中", "检测到新版本，请勿断电");
  if (!otaApply(info)) {
    Serial.println("ota-update: update failed, keeping current firmware");
    renderCurrentPage(true);
    nextOtaCheckMs = millis() + OTA_RETRY_INTERVAL;
    return;
  }
  // otaApply 成功时设备已重启，不会走到这里
  nextOtaCheckMs = millis() + OTA_CHECK_INTERVAL;
}

static void changePage(int8_t delta) {
  currentPage = (Page)(((int)currentPage + delta + PAGE_COUNT) % PAGE_COUNT);
  Serial.printf("page: %s\n", currentPage == PAGE_TOKEN ? "token" : "weather");

  bool ok = renderCurrentPage(true);
  lastDetents = quarterCount / 4;
  nextRunMs = millis() + (ok ? pageIntervalMs() : RETRY_INTERVAL_MS);
}

static void pollEncoder() {
  bool a = readStable(inputA);
  bool b = readStable(inputB);
  uint8_t state = (uint8_t)((a << 1) | b);

  if (state == lastEncodedState) {
    return;
  }
  encoderHistory = (uint8_t)(((encoderHistory << 2) | state) & 0x0F);
  quarterCount += QUAD_TABLE[encoderHistory];
  lastEncodedState = state;

  int32_t detents = quarterCount / 4;
  if (detents != lastDetents) {
    int8_t delta = detents > lastDetents ? 1 : -1;
    lastDetents = detents;
    changePage(delta);
  }
}

static bool pollButton() {
  bool raw = digitalRead(PIN_ENC_SW);
  uint32_t now = millis();
  if (raw != buttonRaw) {
    buttonRaw = raw;
    buttonChangedMs = now;
  }
  if (now - buttonChangedMs > 30 && raw != buttonStable) {
    buttonStable = raw;
    return buttonStable == LOW;
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println();
  Serial.println("=== Gift desk terminal v0.1 ===");
  Serial.printf("fw: v%d\n", FW_VERSION_NUM);

  initInput(inputA, PIN_ENC_A);
  initInput(inputB, PIN_ENC_B);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);
  lastEncodedState = (uint8_t)((inputA.stable << 1) | inputB.stable);
  encoderHistory = lastEncodedState;

  uiBegin();
  aht10Begin();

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

  ArduinoOTA.setHostname("gift-terminal");
  if (strlen(OTA_PASSWORD) > 0) {
    ArduinoOTA.setPassword(OTA_PASSWORD);
  }
  ArduinoOTA.begin();
  if (MDNS.begin("gift-terminal")) {
    Serial.println("mdns: gift-terminal.local");
  }
  Serial.printf("ota: ready, ip=%s\n", WiFi.localIP().toString().c_str());

  netSyncTime(NTP_TIMEOUT_MS);
  bool ok = renderCurrentPage(true);
  nextRunMs = millis() + (ok ? pageIntervalMs() : RETRY_INTERVAL_MS);
}

void loop() {
  ArduinoOTA.handle();

  if (strlen(WIFI_SSID) == 0) {
    delay(1000);
    return;
  }

  pollEncoder();

  if (pollButton()) {
    Serial.println("button: manual refresh");
    bool ok = renderCurrentPage(true);
    nextRunMs = millis() + (ok ? pageIntervalMs() : RETRY_INTERVAL_MS);
  }

  if (WiFi.status() == WL_CONNECTED && millis() >= nextOtaCheckMs) {
    checkFirmwareUpdate();
  }

  if (millis() < nextRunMs) {
    delay(1);
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    netConnectWifi(WIFI_TIMEOUT_MS);
  }

  bool ok = renderCurrentPage(false);
  nextRunMs = millis() + (ok ? pageIntervalMs() : RETRY_INTERVAL_MS);
}
