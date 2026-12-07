#pragma once

#include <Arduino.h>

// OTA 自动更新（方案①）：设备定时从 OTA_MANIFEST_URL 拉取 manifest，
// 版本号比本地新就下载固件写入备用槽位并重启。见 ADR-005。

struct OtaInfo {
  int version = 0;
  String url;
  String altUrl;  // 备用下载地址（jsDelivr，文件名带版本号防缓存）
  size_t size = 0;
  String md5;
};

enum OtaCheckResult {
  OTA_CHECK_FAILED = -1,  // 网络/解析失败，宜短间隔重试
  OTA_UP_TO_DATE = 0,
  OTA_HAS_UPDATE = 1,
};

// 查询 manifest；有新版本时返回 OTA_HAS_UPDATE 并填充 info。
OtaCheckResult otaCheck(OtaInfo& info);

// 下载并写入备用槽位；成功时设备会重启，不会返回。
bool otaApply(const OtaInfo& info);
