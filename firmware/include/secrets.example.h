#pragma once

// 复制本文件为 secrets.h 后填写。secrets.h 已被 .gitignore 忽略，不会进入版本库。
#define WIFI_SSID ""
#define WIFI_PASSWORD ""

// 主机桥接地址和 token（token 见 config/local/bridge-token）
#define BRIDGE_URL "http://192.168.1.10:8787"
#define BRIDGE_TOKEN "paste-token-here"

// OTA 密码（局域网无线烧录）。留空 = 不设密码，仅建议在可信家庭局域网使用。
#define OTA_PASSWORD ""
