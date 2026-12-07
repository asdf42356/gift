# ADR-003：天气界面与数据源

- 状态：已验证
- 日期：2026-11-26
- 依据：[ADR-002 显示驱动](ADR-002-epaper-driver.md)、[lmarzen/esp32-weather-epd](https://github.com/lmarzen/esp32-weather-epd)、[G6EJD/ESP32-e-Paper-Weather-Display](https://github.com/G6EJD/ESP32-e-Paper-Weather-Display)

## 背景

需要在 400×300 黑白红三色电子纸上显示中文天气界面，设备开机后自动联网定位并获取当地天气，不依赖电脑主机。

## 决策

### 数据源

- 定位：`http://ip-api.com/json/?lang=zh-CN` 为主，返回中文城市名和经纬度；失败时回退到 `https://ipwho.is/`（英文城市名）；两者都失败时使用 `config.h` 中的柳州兜底坐标。
- 天气：Open-Meteo `/v1/forecast`，取 `current` 的温度、体感、湿度、天气代码、风速、降水，`daily` 取今日最高/最低温。无需 API key。
- 时间：NTP，`ntp.aliyun.com` / `ntp.tencent.com` / `pool.ntp.org`，时区固定 UTC+8。

### 刷新策略

- 每 10 分钟请求一次天气。
- 三色屏只做整页刷新（约 5.16 秒，刷新过程会多次翻转，属于面板特性）。
- 数据未变化时跳过重绘；最长 60 分钟强制重绘一次以更新时间戳。
- 请求失败时保留上一次数据，状态标记为 `缓存`；首次失败显示错误页，60 秒后重试。

### 界面

- 中文界面。文字使用 U8g2 的 `wqy12` / `wqy16` GB2312 字体，大号温度使用 `fub42` 数字字体。
- 布局参考 lmarzen 的骨架：顶栏城市与日期、左侧大字温度与天气描述、右侧天气图标与今日高低温、中部三列指标、底部更新时间和状态标签。
- 红色用于太阳图标、雷暴闪电和 `实时` 状态标签。

### 工程配置

- `ARDUINO_LOOP_STACK_SIZE=16384`：默认 8 KB 栈在 HTTPS 握手时会卡死，必须加大。
- 分区表改为 `huge_app.csv`（约 3 MB 应用区），因为 WiFi + TLS + 中文字库后固件约 1.56 MB，超过默认 1.25 MB。
- Wi-Fi 凭据放在 `firmware/include/secrets.h`，已被 `.gitignore` 忽略；模板为 `secrets.example.h`。

## 2026-12-07 改版（仪表盘布局）

- 布局重做：顶部城市/日期（状态标签已移除）；主视觉为 48px 天气图标 + fub42 大温度 + 描述 + 体感/高低温；右侧日出日落弧线（含当日太阳位置红点、夜间月亮、缓存时显示“缓存”）+ 湿度/风/降水/空气 AQI 四项指标；中部 3 日预报（明日/后天/周X，32px 图标 + 高低温 + 降水概率）；底部 12 小时气温曲线（fub11 数值标注 + 白底衬垫）与红色降水概率柱；底栏更新时间、室内温湿度（AHT10）和紫外线/气压。
- 数据源扩展：`current` 增加 `is_day`、`wind_direction_10m`、`wind_gusts_10m`、`pressure_msl`；`hourly` 用 `forecast_hours=12`；`daily` 取 4 天含 `sunrise/sunset/uv_index_max/precipitation_probability_max`；另请求 `air-quality-api.open-meteo.com` 的 `us_aqi`，失败不影响主数据。
- 渲染层抽为 `weather_view.h/.cpp`（不依赖 Arduino）：`WeatherCanvas` 抽象 + `WeatherView` POD，固件（GxEPD2 + U8g2_for_Adafruit_GFX）和 PC 预览器共用同一份布局代码。
- PC 预览器在 `scripts/weather-preview/`：`preview.py` 编译 U8g2 源码 + 同一份布局，输出 400×300 PNG（1x/3x），内置晴天/雨夜/雪天/极端值场景。
- 图标使用 U8g2 `open_iconic_weather` 字体（6x 主图标、4x 预报图标、2x 夜间月亮）；雪为自绘六臂雪花，雷暴为云 + 红色闪电（含冰雹圆点）。
- 已知坑：U8g2_for_Adafruit_GFX 的 `setFont()` 每次会重置为不透明模式（`is_transparent=0`），必须在其后调用 `setFontMode(1)`，否则白字会在红底上画出白色方块。

## 后果

- 仅支持 2.4 GHz Wi-Fi。
- 整页刷新的闪烁无法消除，只能通过降低频率和跳过未变化数据减少次数。
- 中文字库占用约 600 KB Flash；固件约 1.81 MB。2026-12-07 起分区表改为 OTA 双槽位（见 [ADR-005](ADR-005-aht10-ota.md)），单槽 1.92 MB，余量约 140 KB。
- `http://ip-api.com` 是明文 HTTP；天气数据本身不敏感，但后续接入 Token 时必须改用 HTTPS 或主机桥接。
- 手机热点下 IP 定位不可靠（运营商出口 IP 常在外地），已改为 `config.h` 手动坐标。
