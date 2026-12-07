#pragma once

#include <Arduino.h>
#include <time.h>
#include <vector>

struct TokenWindow {
  String key;
  String label;
  int minutes = 0;
  float usedPercent = NAN;
  float remainingPercent = NAN;
  uint32_t resetsAt = 0;
};

struct TokenProvider {
  String id;
  String label;
  String state;
  String plan;
  String capturedAt;
  String currency;
  String balanceTotal;
  String balanceGranted;
  String balanceToppedUp;
  bool balanceAvailable = false;
  std::vector<TokenWindow> windows;
  bool hasUsage = false;
  uint64_t inputTokens = 0;
  uint64_t outputTokens = 0;
  uint64_t totalTokens = 0;
};

struct TokenSnapshot {
  std::vector<TokenProvider> providers;
  time_t serverTime = 0;
  bool valid = false;
};

bool tokenFetch(TokenSnapshot& out);
const TokenProvider* tokenFind(const TokenSnapshot& snapshot, const char* id);
