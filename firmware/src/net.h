#pragma once

#include <Arduino.h>

bool netConnectWifi(uint32_t timeoutMs);
bool netSyncTime(uint32_t timeoutMs);
bool netHttpGet(const String& url, String& body, uint32_t timeoutMs);
