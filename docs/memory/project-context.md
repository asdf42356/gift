# 项目长期记忆

## 项目目标

制作一个放在桌面上的实体信息终端，显示 Token 用量、温度、湿度、天气和二氧化碳浓度。

## 当前阶段

v0.1 bring-up。墨水屏、中文天气仪表盘、Token 主机桥接、DeepSeek 页面、EC11 切页、AHT10 室内温湿度和 OTA 已完成。旋钮尚未接线，默认页面是天气页。

## 已确认的硬件事实（2026-11-26）

- ESP32-S3 SuperMini 通过原生 USB-Serial/JTAG 连接，esptool 识别为 ESP32-S3 (QFN56) rev v0.2。
- 内置 4 MB Flash（XMC）和 2 MB PSRAM，Flash 电压 3.3V，40 MHz 晶振。
- 串口冒烟测试已通过（2026-11-26）：4 MB Flash、2 MB PSRAM、心跳稳定，见 `tests/logs/2026-11-26-serial-smoke.md`。
- 构建必须设置 `PLATFORMIO_CORE_DIR=C:/pio`，并用 `-DBOARD_HAS_PSRAM` 启用 PSRAM。
- 墨水屏为 4.2 英寸 400×300 黑白红三色 SSD1683，24 针 0.5 mm FPC；确切商品型号待拍照确认。
- 墨水屏已点亮（2026-11-26），使用 GxEPD2 `GxEPD2_420c_GDEY042Z98`，整页刷新约 5.16 秒。
- 局部黑白刷新约 4.18 秒且有残影、影响红色，v0.1 只用整页刷新，天气按 10 分钟节奏更新。
- 天气界面已跑通（2026-11-26）：ip-api 中文定位 + ipwho.is 兜底，Open-Meteo 天气，NTP 校时；数据未变化时跳过重绘。
- Token 桥接已跑通（2026-11-26）：`software/bridge` 监听 8787，设备用 Bearer token 读取 `/api/snapshot`；Token 页默认显示。
- Codex 数据来自 `~/.codex/sessions` 的最后一次 `token_count`（5 小时/7 天额度 + 会话 token），当前标记 `cached`。
- Token 页默认只显示 DeepSeek 余额；Codex 适配器保留在桥接中但默认关闭。
- DeepSeek 适配器读取 `config/local/deepseek-key` 并请求 `/user/balance`；已验证，快照状态为 `live`，屏幕显示余额。
- 各来源没有统一协议，适配器设计见 `docs/decisions/ADR-004-token-bridge.md`。
- 固件约 1.56 MB，必须使用 `huge_app.csv` 分区；HTTPS 需要 `ARDUINO_LOOP_STACK_SIZE=16384`。
- Wi-Fi 凭据和桥接 token 只放在 `firmware/include/secrets.h`，该文件已被 `.gitignore` 忽略。
- EC11 已接入：旋转在 DeepSeek 页和天气页之间切换，按压手动刷新；A/B 每通道 3ms 去抖。（注：2026-12-07 旋钮暂未接线，默认页改为天气页，见 main.cpp 注释）
- 引脚分配已冻结，见 `hardware/pinout/v0.1-pin-map.md`。
- 天气页 2026-12-07 重做（见 ADR-003 附录与 ADR-005）：日出日落弧线 + 3 日预报 + 12 小时曲线 + AQI；状态标签移除；室内温湿度显示在底栏居中。
- 定位改为 `config.h` 手动坐标（桂林临桂，25.2478/110.2054）；手机热点下 IP 定位会漂到运营商出口城市（实测漂到北京西城区）。
- AHT10 已接入（GPIO1/2，0x38），自写驱动 `firmware/src/sensor_aht10.cpp`；兼容 AHT20 初始化。
- 分区表改为 `partitions_ota.csv`（2 x 1.92MB OTA 槽），固件 1.81MB，占单槽 92%；OTA 已实测可用（ArduinoOTA，主机名 gift-terminal）。
- OTA 后再用 USB 烧录必须先 `pio run -t erase`，否则 otadata 指向旧槽位。
- 远程自动更新已上线（ADR-006）：设备从 GitHub 仓库 `asdf42356/gift` 拉 manifest，raw 主源 + jsDelivr 备源（版本化文件名防缓存），开机 15s 首查、之后每 24h、失败 1h 重试；发版用 `python scripts/release.py --bump` 后 git push。仓库公开，git push 走本机代理 127.0.0.1:7897（仓库级配置）。
- PC 预览器 `scripts/weather-preview/preview.py` 与固件共用 `weather_view.cpp` 布局，可离线验证排版。
- U8g2_for_Adafruit_GFX 的 `setFont()` 会重置不透明模式，画字前必须 `setFontMode(1)`，否则白字在红底上变白方块。

## 需要持续记录的内容

- 已确定的硬件型号和替代方案
- Token 数据来源、接口格式和刷新频率
- 天气 API、地点和网络配置
- 传感器校准方法
- 功耗、外壳尺寸和摆放方式
- 每次关键变更的原因
