#pragma once

// 固件版本。发版用 scripts/release.py --bump 自动 +1，设备按这个整数判断是否更新。
#define FW_VERSION_NUM 4

// OTA 自动更新：设备开机 15 秒后检查一次，之后每 24 小时一次（失败 1 小时后重试）。
// 主源 raw（缓存约 5 分钟），备用源 jsDelivr（国内可达性好，但 manifest 缓存最长 12 小时）。
// 由 scripts/release.py 生成。留空 = 禁用自动更新。
#define OTA_MANIFEST_URL \
  "https://raw.githubusercontent.com/asdf42356/gift/main/firmware/releases/manifest.json"
#define OTA_MANIFEST_URL_FALLBACK \
  "https://cdn.jsdelivr.net/gh/asdf42356/gift@main/firmware/releases/manifest.json"

// 刷新节奏
#define REFRESH_INTERVAL_MS       (10UL * 60UL * 1000UL)
#define TOKEN_REFRESH_INTERVAL_MS (5UL * 60UL * 1000UL)
#define RETRY_INTERVAL_MS         (60UL * 1000UL)

// 超时
#define WIFI_TIMEOUT_MS (20000UL)
#define NTP_TIMEOUT_MS  (15000UL)
#define HTTP_TIMEOUT_MS (8000UL)

// 时区：中国标准时间
#define TIMEZONE_OFFSET_SEC (8 * 3600)
#define NTP_SERVER_1 "ntp.aliyun.com"
#define NTP_SERVER_2 "ntp.tencent.com"
#define NTP_SERVER_3 "pool.ntp.org"

// 位置：1 = 使用下方手动坐标（桌面设备位置固定，推荐；手机热点下 IP 定位
// 经常漂到运营商出口城市，不可靠）；0 = 自动 IP 定位
#define USE_MANUAL_LOCATION 1
#define MANUAL_CITY "临桂"
#define MANUAL_LAT  25.2478f
#define MANUAL_LON  110.2054f

// IP 定位失败时使用的兜底位置
#define FALLBACK_CITY "柳州"
#define FALLBACK_LAT  24.3255f
#define FALLBACK_LON  109.4150f
