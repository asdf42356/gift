#include "token.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>

#include "secrets.h"

bool tokenFetch(TokenSnapshot& out) {
  out = TokenSnapshot();

  WiFiClient client;
  HTTPClient http;
  http.setTimeout(8000);
  http.setConnectTimeout(8000);

  String url = String(BRIDGE_URL) + "/api/snapshot";
  if (!http.begin(client, url)) {
    Serial.println("token: http.begin failed");
    return false;
  }
  http.addHeader("Authorization", String("Bearer ") + BRIDGE_TOKEN);

  int status = http.GET();
  if (status != HTTP_CODE_OK) {
    Serial.printf("token: bridge HTTP %d\n", status);
    http.end();
    return false;
  }

  String body = http.getString();
  http.end();

  JsonDocument doc;
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    Serial.println("token: JSON parse failed");
    return false;
  }

  out.serverTime = time(nullptr);
  for (JsonObject provider : doc["providers"].as<JsonArray>()) {
    TokenProvider item;
    item.id = provider["id"].as<String>();
    item.label = provider["label"].as<String>();
    item.state = provider["state"].as<String>();
    item.plan = provider["plan"].as<String>();
    item.capturedAt = provider["captured_at"].as<String>();

    for (JsonObject window : provider["windows"].as<JsonArray>()) {
      TokenWindow entry;
      entry.key = window["key"].as<String>();
      entry.label = window["label"].as<String>();
      entry.minutes = window["minutes"].as<int>();
      entry.usedPercent = window["used_percent"].as<float>();
      entry.remainingPercent = window["remaining_percent"].as<float>();
      entry.resetsAt = window["resets_at"].as<uint32_t>();
      item.windows.push_back(entry);
    }

    JsonVariant usage = provider["usage"];
    if (!usage.isNull()) {
      item.hasUsage = true;
      item.inputTokens = usage["input_tokens"].as<uint64_t>();
      item.outputTokens = usage["output_tokens"].as<uint64_t>();
      item.totalTokens = usage["total_tokens"].as<uint64_t>();
    }

    JsonVariant balance = provider["balance"];
    if (!balance.isNull()) {
      item.balanceAvailable = true;
      item.currency = balance["currency"].as<String>();
      item.balanceTotal = balance["total"].as<String>();
      item.balanceGranted = balance["granted"].as<String>();
      item.balanceToppedUp = balance["topped_up"].as<String>();
    }

    out.providers.push_back(item);
  }

  out.valid = true;
  Serial.printf("token: %u providers, %u bytes\n",
                (unsigned)out.providers.size(), (unsigned)body.length());
  return true;
}

const TokenProvider* tokenFind(const TokenSnapshot& snapshot, const char* id) {
  for (const TokenProvider& provider : snapshot.providers) {
    if (provider.id == id) {
      return &provider;
    }
  }
  return nullptr;
}
