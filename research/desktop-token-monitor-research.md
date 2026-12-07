# 桌面 Token + 环境信息显示器调研

> 调研日期：2026-11-08
>
> 目标：为桌面实体设备寻找可复用的 Token/额度获取方式、ESP32 显示架构、温湿度/CO₂ 传感器、天气 API 和外壳实现。GitHub 与官方文档作为主要证据，B 站案例只用于观察产品形态和功能组合。

## 结论先行

1. **最可行的系统边界是“主机桥接 + ESP32 终端”**：电脑上的小型服务读取 Codex/ChatGPT 本地登录态或 API 使用数据，整理成无密钥 JSON；ESP32 只通过局域网（或 BLE）接收快照，同时读取 SCD40/SCD41。这样不会把 OAuth、Cookie 或 Admin API key 放进桌面设备。
2. **Token 必须先定义语义**：OpenAI Admin Usage API 提供组织 API 活动（请求数、输入/输出 token、成本等），而 ChatGPT/Codex 订阅的 5 小时/7 天额度来自本地 Codex app-server 或未公开接口，两者不是同一个指标。CodexMeter 和 Codex Usage Display 都明确区分了这两类数据。
3. **硬件第一版应使用 ESP32-S3 + 彩色 SPI 屏 + SCD40**。ESP32-S3 有 2.4 GHz Wi‑Fi、Bluetooth LE 5、240 MHz 双核和较多 GPIO，足够驱动 LVGL；SCD40 同时输出 CO₂、温度和湿度，省去额外温湿度传感器。若后续追求低功耗，再换 e-paper。
4. **天气建议先用 Open-Meteo**（无需 API key，适合原型）；如果需要商业 SLA、更多数据或中文天气描述，再切换 OpenWeather。天气轮询应以 10–30 分钟为主，Token 快照与室内传感器分别采用不同刷新周期。
5. **第一阶段不要自制 PCB**：先用开发板和现成模块验证数据语义、屏幕布局、网络协议和 SCD40 校准；验证后再画原理图/PCB 和外壳。

## GitHub：Token/AI 用量显示器

| 项目 | 已验证的实现 | 可复用点 | 主要风险/限制 |
|---|---|---|---|
| [Zhaor3/tokenjar](https://github.com/Zhaor3/tokenjar) | ESP32-S3 SuperMini + 2 英寸 ST7789 240×320 SPI LCD + EC11 旋钮；约 8 美元硬件。支持 Anthropic/OpenAI Admin API，也支持 Claude/ChatGPT/Codex 订阅会话；Admin API 默认 60 秒刷新，订阅会话 5 分钟刷新。 | 屏幕分页、旋钮交互、预算条、NVS 配置门户、OTA、mDNS；代码同时展示 API token 和订阅额度。 | 订阅数据使用 OAuth/Cookie 或未公开接口，凭据管理复杂；项目把密钥输入到设备配网页面，安全边界需要重新设计。 |
| [waveshareteam/codex-meter](https://github.com/waveshareteam/codex-meter) | Windows 主机服务读取 ChatGPT Desktop 随附 Codex app-server 的 `account/rateLimits/read`，本地缓存后用 Wi‑Fi HMAC HTTP 或 BLE GATT 发送到 Waveshare ESP32-S3-Touch-AMOLED-2.16（480×480 AMOLED）。主机约 60 秒上游轮询，设备读取缓存。 | **推荐的 Token 传输思路**：凭据留在电脑，设备只收快照；带缓存、断线回退、重连、模拟器和物理验证。 | 只覆盖 Codex/Agent 额度，不是所有 ChatGPT Plus/Pro 对话的统一 API；app-server/协议可能变化。 |
| [jayyao97/codex-usage-display](https://github.com/jayyao97/codex-usage-display) | Waveshare 同款屏幕，Arduino 固件 + macOS companion；BLE Secure Connections，显示剩余额度、今日/7 天 token、任务数和重置倒计时。macOS companion 每 60 秒刷新完整数据，15 秒心跳。 | 主机桥接、加密配对、STALE 状态、任务钩子和屏幕休眠策略。 | 当前只支持指定 Waveshare 板和 macOS；依赖本地 Codex app-server 与钩子。 |
| [mosqlee/rlcd-dashboard](https://github.com/mosqlee/rlcd-dashboard) | ESP32-S3 反射式 ST7305 400×300 屏；设备每 5 分钟 HTTP GET Mac 上 FastAPI `/api/usage`，服务端再访问 ChatGPT `wham/usage`、Claude 内部 API、智谱 API，并缓存 5 分钟。 | “主机聚合多 Provider + ESP32 拉取 JSON”结构简单，代码分成 `server/`、`firmware/`、`providers/`；适合做本项目桥接服务原型。 | ChatGPT/Claude 端点部分未公开，README 明确提醒可能变动；服务端绑定局域网地址且不能暴露公网。 |

### Token 数据边界

- [OpenAI Usage API 文档](https://developers.openai.com/api/reference/cli/resources/admin/subresources/organization/subresources/usage)列出组织级 completions、embeddings、audio、costs 等端点；[Costs API](https://developers.openai.com/api/reference/resources/admin/subresources/organization/subresources/usage/methods/costs)使用 `start_time`、`end_time`、`bucket_width` 等参数，示例需要 `OPENAI_ADMIN_KEY`。适合显示 API 项目的 token、请求数和费用，但需要组织权限。
- [OpenAI 官方 Usage/Costs 指南](https://help.openai.com/en/articles/10478918-reviewing-api-usage-and-costs)说明 Usage Dashboard 是组织级数据，单次 API 响应也可读取 token；订阅额度与 API usage 是不同概念。
- CodexMeter 与 Codex Usage Display 的实现表明：ChatGPT/Codex 订阅的 5 小时/7 天窗口需要读取本地 Codex 登录会话或 app-server，不能假设 Admin Usage API 能返回它。

## GitHub：环境、天气和实体设备

| 项目 | 硬件/软件 | 可复用点 |
|---|---|---|
| [RomaricKc1/weatherSTA](https://github.com/RomaricKc1/weatherSTA) | ESP32 + BME280（温度/湿度/气压）+ SCD40（CO₂）+ LCD；Arduino/FreeRTOS；Wi‑FiManager 配网；NTP；OpenWeather 当前天气/预报；支持离线时钟、PIR 背光、InfluxDB、3D 打印外壳。 | 与目标功能最接近的完整组合；I²C 传感器共线，天气和室内数据分屏，具备睡眠/背光策略。 |
| [moths/MyCoTwoSensor](https://github.com/moths/MyCoTwoSensor) | ESP32-S2 + SCD40 + 1.54 英寸 e-paper + WS2812；ESP-IDF；深度睡眠；MQTT/Home Assistant；外部天气通过 MQTT 主题注入；带 OTA、USB、主机 UI 模拟器和 3D 外壳。 | 低功耗 e-paper、MQTT 数据模型、离线缓存、主机模拟器；天气与室内传感器解耦。 |
| [RiccardoGPT/esp32_air_monitor](https://github.com/RiccardoGPT/esp32_air_monitor) | ESP32-DevKitC + 3.7 英寸 240×416 e-paper + SCD40 + PMS7003；约 €62（README 的示例价格）；传感器持续运行，屏幕每 10 分钟刷新；Fusion 360/STL 外壳。 | 真实 BOM、接线、SCD40 校准和 e-paper 刷新经验；可作为后续增加 PM2.5 的扩展参考。 |
| [DitroniX/AQIX-Air-Quality-Monitor-IoT-Weather-Station](https://github.com/DitroniX/AQIX-Air-Quality-Monitor-IoT-Weather-Station) | ESP32-C6 + SCD40/SCD41 + BME280 的空气质量/天气站方案。 | 关注 ESP32-C6 的新无线能力和 SCD41 选型；项目仍在开发，适合作为后续观察对象。 |

## B 站案例（用于形态和功能参考）

B 站项目通常只展示视频或摘要，硬件细节和源码可用性需回到作者仓库验证。

- [ESP32 气象站！全开源了！](https://www.bilibili.com/video/BV1Ugi7e2Ep4/)：摘要称可显示时钟、温湿度、天气预报、甲醛和 CO₂，并提供[立创开源平台工程](https://oshwhub.com/xiaohanxdzdy/a-kind-of-temperature-and-humidity-based-on-esp32)。可借鉴多页面 UI 和传感器布局。
- [立创·实战派 ESP32-C3](https://www.bilibili.com/video/BV1Jm411r7zz/)：课程含 Wi‑Fi、NTP、获取天气和桌面天气助手章节，并链接[开源硬件资料](https://oshwhub.com/li-chuang-kai-fa-ban/xd-esp32c3-aiot-v1_3_2)。适合入门验证屏幕、网络和天气流程。
- [ESP8266 天气小工具 V2.0](https://www.bilibili.com/read/cv12942869)：ESP8266 + 2.8 英寸 TFT + OpenWeather，显示时间、当前天气和 7 天预报，并有 3D 打印外壳步骤。适合参考外壳和配网体验，但文章不是本项目的源码基线。
- [IOT 天气时钟（ESP32-C3 + 1.8 TFT）](https://www.bilibili.com/video/BV1Wz4y1p7Gm/)：展示 ESP32-C3 小屏天气时钟和 MQTT 温湿度上传思路，可参考 MQTT/轮播页面设计。

## 官方器件与 API 资料

- [Espressif ESP32-S3 数据手册](https://documentation.espressif.com/esp32_s3_datasheet_en.pdf)：2.4 GHz 802.11b/g/n Wi‑Fi、Bluetooth LE 5、双核 LX7（最高 240 MHz）、512 KB SRAM；可满足彩屏、传感器和网络并行任务。
- [Sensirion SCD4x 数据手册](https://sensirion.com/media/documents/E0F04247/631EF271/CD_DS_SCD40_SCD41_Datasheet_D1.pdf)：SCD40 在 400–2000 ppm 的 CO₂ 典型精度为 ±(50 ppm + 5% 读数)，响应时间约 60 s；温度典型精度 ±0.8 °C（15–35 °C），湿度典型精度 ±6 %RH（15–35 °C、20–65 %RH）。SCD40 周期测量典型 15 mA，低功耗周期测量约 3.2 mA；SCD41 可扩展到 5000 ppm，并支持更低功耗单次测量。
- [Bosch BME280 官方页面](https://www.bosch-sensortec.com/en/products/environmental-sensors/humidity-sensors-bme280)：BME280 提供温度、湿度、气压，支持 I²C/SPI；典型湿度精度 ±3 %RH，适合在需要气压/露点而又不想让 SCD40 独担温湿度时使用。
- [Open-Meteo API 文档](https://open-meteo.com/en/docs)：`/v1/forecast` 按经纬度返回当前和逐小时天气，支持天气代码、温度、湿度、降水、风速等；免费非商业 API，原型阶段无需在设备内保存 API key。
- [OpenWeather Current Weather API](https://openweathermap.org/api/current)：按纬度/经度和 API key 获取当前天气，支持 JSON/XML/HTML 与 `lang=zh_cn`；适合需要成熟商业服务或更丰富预报的版本。

## 方案比较

| 方案 | Token 来源 | 设备联网 | 优点 | 风险 |
|---|---|---|---|---|
| A. 主机桥接（推荐） | Windows/macOS 上的 Codex app-server、本地缓存或官方 Admin Usage API | ESP32 访问局域网服务；可选 BLE | 凭据不进设备；可同时支持订阅额度和 API token；设备固件简单 | 需要常开电脑；订阅端点可能变化；要做认证和缓存 |
| B. ESP32 直连官方 API | OpenAI Admin Usage/Costs API | ESP32 HTTPS 直连公网 | 无需主机，拓扑简单 | Admin key 放在设备上风险高；只能覆盖组织 API usage，不代表 ChatGPT/Codex 订阅额度；TLS、时钟和限流处理更复杂 |
| C. 纯环境终端 | 不显示 Token，或只显示人工输入的测试 JSON | 设备本地传感器 + 天气 API | 最快验证屏幕、SCD40、天气和外壳 | 无法验证最终 Token 数据链路 |

## 建议的实施路线

### 阶段 0：先冻结数据语义和 JSON

定义统一快照，例如：

```json
{
  "ts": "2026-11-08T12:00:00Z",
  "token": {
    "source": "codex_subscription",
    "window": "5h",
    "used_percent": 37,
    "remaining_percent": 63,
    "reset_at": "2026-11-08T15:00:00Z",
    "state": "live"
  },
  "indoor": {"co2_ppm": 720, "temperature_c": 24.6, "humidity_rh": 48},
  "weather": {"temperature_c": 18.2, "weather_code": 3, "wind_speed_ms": 2.4},
  "device": {"wifi_rssi": -55, "firmware": "0.1.0"}
}
```

`source`、`window`、`state` 必须显示或可追溯，避免把“API token 数量”和“订阅剩余额度”混成一个百分比。

### 阶段 1：桌面原型（建议起点）

- ESP32-S3 开发板（4 MB Flash 以上）
- 2.0–2.8 英寸 ST7789 SPI 彩屏（先用现成模块）
- SCD40 模块（I²C，必要时加独立 BME280）
- USB-C 5 V 供电、一个旋钮或两个按键
- Open-Meteo 天气请求；设备端先显示固定测试 Token JSON，再接主机桥接

目标是两周内验证：屏幕布局、I²C/SPI 引脚、刷新周期、SCD40 温漂、Wi‑Fi 断线缓存和外壳体积。

### 阶段 2：主机桥接服务

在 `software/` 建立本地服务：

1. 从 Codex app-server 或官方 Usage API 获取数据；
2. 统一成上面的快照格式并写入本地缓存；
3. 用局域网 HTTP(S) 或 BLE 发送给设备；
4. 使用一次性配对密钥/HMAC，默认只监听局域网；
5. 设备只保存最近快照，不保存 OAuth、Cookie、Admin key。

### 阶段 3：定制 PCB 与外壳

数据链路稳定后再画 `hardware/` 原理图和 PCB：ESP32-S3 模组、SCD40、屏幕 FPC/排针、USB-C、ESD/电源、按键/编码器、蜂鸣器和可选光照传感器。外壳预留 SCD40 通风孔，让传感器远离屏幕背光和 ESP32 稳压器的热源；参考 `weatherSTA`、`MyCoTwoSensor` 和 `esp32_air_monitor` 的 STL/结构做迭代。

## 主要风险与对策

- **Token 数据不稳定**：先把 API Usage 和 Codex 订阅分为两个 provider；未公开端点只放在主机服务，设备显示 `STALE/CACHED` 状态。
- **凭据泄露**：不在固件、Git、二维码或设备 NVS 保存 Admin key/OAuth；主机服务只提供最小化快照。
- **SCD40 温湿度偏差**：传感器需通风和热隔离，按数据手册设置温度 offset；首次使用等待 ASC 或在已知约 420 ppm 的新鲜空气中做强制校准。
- **显示刷新/功耗**：彩屏适合常亮但功耗高；e-paper 刷新慢且会闪烁，适合 5–10 分钟环境数据；Token 页面可按需刷新。
- **天气服务依赖**：保留上次天气并显示时间戳；Open-Meteo 原型与 OpenWeather 生产配置通过同一 `weather` 接口抽象。
- **局域网安全**：桥接服务不暴露公网；设备与主机之间至少使用随机配对密钥/HMAC，并限制可访问 IP。

## 调研后推荐的默认决策

采用 **ESP32-S3 + 2.4 英寸左右彩色 SPI 屏 + SCD40 + 主机桥接服务 + Open-Meteo** 作为 v0.1。先复用 `tokenjar` 的屏幕/旋钮交互、`CodexMeter` 的主机缓存和安全边界、`weatherSTA` 的 SCD40/天气组合；等数据语义和 UI 稳定后再决定是否换 e-paper、增加 BME280/PM2.5、绘制定制 PCB。
