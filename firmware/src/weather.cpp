#include "weather.h"

#include <ArduinoJson.h>
#include <math.h>
#include <string.h>

#include "config.h"
#include "net.h"

#if !USE_MANUAL_LOCATION
static bool parseLocationIpApi(float& lat, float& lon, String& city) {
  String body;
  const String url =
      "http://ip-api.com/json/?fields=status,message,city,regionName,lat,lon&lang=zh-CN";
  if (!netHttpGet(url, body, HTTP_TIMEOUT_MS)) {
    return false;
  }

  JsonDocument doc;
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    return false;
  }
  if (doc["status"] != "success") {
    Serial.printf("geo: ip-api status=%s\n", doc["message"].as<const char*>());
    return false;
  }

  lat = doc["lat"].as<float>();
  lon = doc["lon"].as<float>();
  city = doc["city"].as<String>();
  if (city.isEmpty()) {
    city = doc["regionName"].as<String>();
  }
  return lat != 0.0f && lon != 0.0f;
}

static bool parseLocationIpWho(float& lat, float& lon, String& city) {
  String body;
  if (!netHttpGet("https://ipwho.is/", body, HTTP_TIMEOUT_MS)) {
    return false;
  }

  JsonDocument doc;
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    return false;
  }
  if (!doc["success"].as<bool>()) {
    return false;
  }

  lat = doc["latitude"].as<float>();
  lon = doc["longitude"].as<float>();
  city = doc["city"].as<String>();
  return lat != 0.0f && lon != 0.0f;
}
#endif  // !USE_MANUAL_LOCATION

// Open-Meteo returns local ISO strings ("2026-12-06T20:00") when timezone=auto.
static int parseIsoHour(const char* iso) {
  if (!iso) return 0;
  const char* t = strchr(iso, 'T');
  if (!t || strlen(t) < 3) return 0;
  int hour = (t[1] - '0') * 10 + (t[2] - '0');
  return (hour >= 0 && hour < 24) ? hour : 0;
}

static int parseIsoMinuteOfDay(const char* iso) {
  if (!iso) return -1;
  const char* t = strchr(iso, 'T');
  if (!t || strlen(t) < 6) return -1;
  int hour = (t[1] - '0') * 10 + (t[2] - '0');
  int minute = (t[4] - '0') * 10 + (t[5] - '0');
  if (hour < 0 || hour > 23 || minute < 0 || minute > 59) return -1;
  return hour * 60 + minute;
}

static int parseIsoWeekday(const char* iso) {
  int year = 0, month = 0, day = 0;
  if (!iso || sscanf(iso, "%d-%d-%d", &year, &month, &day) != 3) {
    return 0;
  }
  struct tm timeinfo = {};
  timeinfo.tm_year = year - 1900;
  timeinfo.tm_mon = month - 1;
  timeinfo.tm_mday = day;
  timeinfo.tm_hour = 12;
  mktime(&timeinfo);
  return timeinfo.tm_wday;
}

static uint8_t clampPercent(int value) {
  if (value < 0) return 0;
  if (value > 100) return 100;
  return (uint8_t)value;
}

static bool parseOpenMeteo(float lat, float lon, WeatherData& out) {
  String url = "https://api.open-meteo.com/v1/forecast?latitude=";
  url += String(lat, 4);
  url += "&longitude=";
  url += String(lon, 4);
  url += "&current=temperature_2m,relative_humidity_2m,apparent_temperature,"
         "weather_code,wind_speed_10m,wind_direction_10m,wind_gusts_10m,"
         "precipitation,pressure_msl,is_day";
  url += "&hourly=temperature_2m,precipitation_probability,weather_code";
  url += "&daily=weather_code,temperature_2m_max,temperature_2m_min,sunrise,"
         "sunset,uv_index_max,precipitation_probability_max";
  url += "&timezone=auto&forecast_days=4&forecast_hours=12";

  String body;
  if (!netHttpGet(url, body, HTTP_TIMEOUT_MS)) {
    Serial.println("weather: open-meteo request failed");
    return false;
  }
  Serial.println("weather: parsing open-meteo response");

  JsonDocument doc;
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    return false;
  }

  JsonObject current = doc["current"].as<JsonObject>();
  JsonObject daily = doc["daily"].as<JsonObject>();
  if (current.isNull() || daily.isNull()) {
    return false;
  }

  out.temperature = current["temperature_2m"].as<float>();
  out.apparent = current["apparent_temperature"].as<float>();
  out.humidity = current["relative_humidity_2m"].as<float>();
  out.windSpeed = current["wind_speed_10m"].as<float>();
  out.precipitation = current["precipitation"].as<float>();
  out.code = current["weather_code"].as<int>();
  out.tempMax = daily["temperature_2m_max"][0].as<float>();
  out.tempMin = daily["temperature_2m_min"][0].as<float>();
  out.windDirection = current["wind_direction_10m"].as<int>();
  out.windGust = current["wind_gusts_10m"].as<float>();
  out.pressure = current["pressure_msl"].as<float>();
  out.isDay = current["is_day"].as<int>() != 0;
  out.uvIndex = daily["uv_index_max"][0].as<float>();
  out.todayRain = clampPercent(daily["precipitation_probability_max"][0].as<int>());
  out.sunriseMin = parseIsoMinuteOfDay(daily["sunrise"][0].as<const char*>());
  out.sunsetMin = parseIsoMinuteOfDay(daily["sunset"][0].as<const char*>());
  out.updated = time(nullptr);

  JsonArray hourlyTime = doc["hourly"]["time"].as<JsonArray>();
  JsonArray hourlyTemp = doc["hourly"]["temperature_2m"].as<JsonArray>();
  JsonArray hourlyRain =
      doc["hourly"]["precipitation_probability"].as<JsonArray>();
  out.hourlyCount = 0;
  if (!hourlyTime.isNull() && !hourlyTemp.isNull()) {
    size_t count = hourlyTime.size();
    if (count > 12) count = 12;
    for (size_t i = 0; i < count; i++) {
      const char* iso = hourlyTime[i].as<const char*>();
      if (!iso) continue;
      HourlyForecast& point = out.hourly[out.hourlyCount++];
      point.hour = (uint8_t)parseIsoHour(iso);
      point.temp = (int16_t)lroundf(hourlyTemp[i].as<float>());
      point.rain =
          clampPercent(hourlyRain.isNull() ? 0 : hourlyRain[i].as<int>());
    }
  }

  JsonArray dailyTime = daily["time"].as<JsonArray>();
  JsonArray dailyCode = daily["weather_code"].as<JsonArray>();
  JsonArray dailyMax = daily["temperature_2m_max"].as<JsonArray>();
  JsonArray dailyMin = daily["temperature_2m_min"].as<JsonArray>();
  JsonArray dailyRain =
      daily["precipitation_probability_max"].as<JsonArray>();
  out.dailyCount = 0;
  if (!dailyTime.isNull()) {
    size_t count = dailyTime.size();
    if (count > 4) count = 4;
    for (size_t i = 1; i < count; i++) {
      const char* iso = dailyTime[i].as<const char*>();
      if (!iso) continue;
      DailyForecast& day = out.daily[out.dailyCount++];
      day.weekday = (uint8_t)parseIsoWeekday(iso);
      day.code = dailyCode.isNull() ? -1 : dailyCode[i].as<int>();
      day.hi = dailyMax.isNull()
                   ? 0
                   : (int16_t)lroundf(dailyMax[i].as<float>());
      day.lo = dailyMin.isNull()
                   ? 0
                   : (int16_t)lroundf(dailyMin[i].as<float>());
      day.rain =
          clampPercent(dailyRain.isNull() ? 0 : dailyRain[i].as<int>());
    }
  }

  return true;
}

static bool parseAirQuality(float lat, float lon, WeatherData& out) {
  String url = "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=";
  url += String(lat, 4);
  url += "&longitude=";
  url += String(lon, 4);
  url += "&current=us_aqi,pm2_5&timezone=auto";

  String body;
  if (!netHttpGet(url, body, HTTP_TIMEOUT_MS)) {
    Serial.println("weather: air-quality request failed");
    return false;
  }

  JsonDocument doc;
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    return false;
  }

  int aqi = doc["current"]["us_aqi"].as<int>();
  if (aqi < 0) {
    return false;
  }
  out.aqi = aqi;
  out.aqiValid = true;
  return true;
}

bool weatherFetch(WeatherData& out) {
  float lat;
  float lon;
  String city;
  bool located;

#if USE_MANUAL_LOCATION
  lat = MANUAL_LAT;
  lon = MANUAL_LON;
  city = MANUAL_CITY;
  located = true;
#else
  lat = FALLBACK_LAT;
  lon = FALLBACK_LON;
  city = FALLBACK_CITY;
  located = parseLocationIpApi(lat, lon, city);
  if (!located) {
    located = parseLocationIpWho(lat, lon, city);
  }
  if (!located) {
    Serial.println("geo: both providers failed, using fallback location");
  } else {
    Serial.printf("geo: %s (%.4f, %.4f)\n", city.c_str(), lat, lon);
  }
#endif

  out.city = city;
  out.located = located;

  if (!parseOpenMeteo(lat, lon, out)) {
    return false;
  }
  out.description = weatherDescriptionZh(out.code);

  if (!parseAirQuality(lat, lon, out)) {
    Serial.println("weather: air quality unavailable, continuing without AQI");
    out.aqiValid = false;
  }

  Serial.printf("weather: %.1f C, %s, hum %.0f%%, wind %.1f km/h, aqi %d\n",
                out.temperature, out.description.c_str(), out.humidity,
                out.windSpeed, out.aqiValid ? out.aqi : -1);
  return true;
}

String weatherDescriptionZh(int code) {
  if (code == 0) return "晴";
  if (code == 1) return "晴间多云";
  if (code == 2) return "多云";
  if (code == 3) return "阴";
  if (code == 45 || code == 48) return "雾";
  if (code >= 51 && code <= 55) return "毛毛雨";
  if (code == 56 || code == 57) return "冻毛毛雨";
  if (code == 61) return "小雨";
  if (code == 63) return "中雨";
  if (code == 65) return "大雨";
  if (code == 66 || code == 67) return "冻雨";
  if (code == 71) return "小雪";
  if (code == 73) return "中雪";
  if (code == 75) return "大雪";
  if (code == 77) return "米雪";
  if (code == 80) return "阵雨";
  if (code == 81) return "强阵雨";
  if (code == 82) return "暴雨";
  if (code == 85) return "阵雪";
  if (code == 86) return "强阵雪";
  if (code == 95) return "雷阵雨";
  if (code == 96 || code == 99) return "雷暴冰雹";
  return "未知";
}
