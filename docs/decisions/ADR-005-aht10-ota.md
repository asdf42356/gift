# ADR-005：AHT10 室内传感器与 OTA 无线烧录

- 状态：已验证
- 日期：2026-12-07
- 依据：[ADR-003 天气界面](ADR-003-weather-ui.md)、[v0.1 引脚表](../hardware/pinout/v0.1-pin-map.md)

## 背景

AHT10 温湿度传感器已接入（贴片，I²C：SDA=GPIO1，SCL=GPIO2，地址 0x38）。同时设备更新固件目前必须连 USB，希望支持局域网无线更新。

## 决策

### AHT10

- 自写驱动 `firmware/src/sensor_aht10.cpp`（约 100 行，不引入 Adafruit AHTX0 依赖）：读状态 `0x71` 判断校准位 `0x18`，未校准则依次尝试 AHT10 的 `0xE1` 和 AHT20 的 `0xBE` 初始化；测量 `0xAC 0x33 0x00`，等待 80ms 后读 7 字节，20 位原始值换算。
- 采样时机：每次天气页刷新前读一次（约 10 分钟），不做连续采样；读数失败时该次显示不含室内数据，不影响天气主数据。
- 显示位置：天气页底栏居中 `室内 24° 45%`（wqy12 小字）；传感器无效时不显示。

### OTA

- 分区表从 `huge_app.csv`（单 3MB）改为 `partitions_ota.csv`：nvs + otadata + 两个 1.92MB 应用槽（ota_0/ota_1）+ 192KB spiffs。
- 固件约 1.81MB，占单槽 92%；后续加中文字库/功能时余量有限，需要留意。
- 使用 ArduinoOTA（框架自带，无新依赖）+ ESPmDNS，主机名 `gift-terminal`；密码取 `secrets.h` 的 `OTA_PASSWORD`，留空则无密码（仅限可信局域网）。
- 两个环境：`esp32s3-supermini`（USB，默认）与 `esp32s3-ota`（`upload_protocol = espota`）。
- OTA 命令：`pio run -e esp32s3-ota -t upload --upload-port <设备IP>`（IP 见串口日志，或 `gift-terminal.local`）。
- 已实测：OTA 上传成功，设备重启后从新槽位正常启动。

### 其他

- 天气页右上角的 `实时`/`缓存` 标签已按用户要求移除；缓存状态改为底栏前缀 `缓存 · 更新 HH:MM`。
- 默认页面改为天气页（旋钮未接）；EC11 接好后把 [main.cpp](../../firmware/src/main.cpp) 的 `currentPage` 改回 `PAGE_TOKEN`。
- 定位改为 `config.h` 手动坐标（桂林临桂）：手机热点的运营商出口 IP 在北京，IP 定位不可用；`USE_MANUAL_LOCATION 0` 可切回自动。

## 后果

- USB 烧录前如果设备跑在 app1（OTA 过），必须先 `pio run -t erase`，否则 otadata 仍指向旧槽位，重启后还是旧固件。
- 应用槽位从 3MB 缩到 1.92MB；如果固件膨胀超过 1.92MB，需要回退单槽分区（放弃 OTA）或精简字库。
- OTA 密码为空时局域网内任何设备都可刷机；正式使用前应设置 `OTA_PASSWORD`。
