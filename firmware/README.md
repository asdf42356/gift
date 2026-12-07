# v0.1 固件

## 环境

- PlatformIO Core 安装在项目根目录的 `.venv`（Python 3.12，不污染系统环境）。
- 目标板：ESP32-S3 SuperMini，esptool 识别为 ESP32-S3 QFN56 rev v0.2，4 MB Flash + 2 MB PSRAM。
- 串口走板载原生 USB-Serial/JTAG（当前为 COM36，重新插拔后可能变化）。
- 显示屏：4.2 英寸 400×300 黑白红三色 SSD1683，驱动类 `GxEPD2_420c_GDEY042Z98`。

## 配置 Wi-Fi 与桥接

复制 `include/secrets.example.h` 为 `include/secrets.h`，填写：

```cpp
#define WIFI_SSID "your-ssid"
#define WIFI_PASSWORD "your-password"
#define BRIDGE_URL "http://<主机局域网IP>:8787"
#define BRIDGE_TOKEN "<config/local/bridge-token 的内容>"
```

`secrets.h` 已被 `.gitignore` 忽略，不会进入版本库。ESP32-S3 只支持 2.4 GHz Wi-Fi。
凭据为空时固件进入示例数据模式，可以在不联网的情况下检查中文排版。

桥接服务启动：

```bash
cd software/bridge
node src/server.mjs
```

首次启动会生成 `config/local/bridge-token`；把该文件内容填入 `BRIDGE_TOKEN`。

## 常用命令

> 必须带 `PLATFORMIO_CORE_DIR=C:/pio`。原因是本机用户名含中文，工具链的链接器无法解析
> `C:\Users\沉沦\.platformio` 里的路径；`C:\pio` 是指向它的目录联接，用作 ASCII 别名。

```bash
# 编译
PLATFORMIO_CORE_DIR=C:/pio ./.venv/Scripts/pio.exe run -d firmware

# 烧录（端口按实际修改）
PLATFORMIO_CORE_DIR=C:/pio ./.venv/Scripts/pio.exe run -d firmware -t upload --upload-port COM36

# 串口监视
PLATFORMIO_CORE_DIR=C:/pio ./.venv/Scripts/pio.exe device monitor -d firmware --port COM36 -b 115200

# 抓取指定时长的串口日志
./.venv/Scripts/python.exe scripts/serial-capture.py COM36 -s 30 -w 10
```

## 当前程序

默认显示 **DeepSeek 余额页**，EC11 旋钮切换页面：

- 旋转：DeepSeek 页 ↔ 天气页
- 按压：手动刷新当前页
- 每 5 分钟自动刷新 DeepSeek，天气页每 10 分钟刷新
- 数据未变化时跳过重绘；最长 60 分钟强制刷新一次

启动后依次执行：

1. 初始化电子纸（约 0.1 秒）
2. 连接 Wi-Fi（2.4 GHz）
3. NTP 校时（UTC+8）
4. 请求主机桥接 `GET /api/snapshot`，带 Bearer token
5. 整页绘制 DeepSeek 页（约 5.16 秒）

Token 页内容：大号余额、CNY、充值余额、赠送余额、更新时间、右上角状态。

天气页内容：城市、温度、描述、体感、高低温、湿度/风速/降水。

桥接服务见 `../software/bridge/README.md`，数据来源和协议差异见 `../docs/decisions/ADR-004-token-bridge.md`。

## 关键编译配置

- `board_upload.flash_size = 4MB`：否则镜像头按 8 MB 生成，启动时 Flash 探测失败并反复重启。
- `-DBOARD_HAS_PSRAM`：Arduino Core 3.x 的库构建模式会清除 PSRAM 配置。
- `board_build.partitions = huge_app.csv`：WiFi + TLS + 中文字库后固件约 1.56 MB，默认 1.25 MB 应用区不够。
- `-DARDUINO_LOOP_STACK_SIZE=16384`：默认 8 KB 栈在 HTTPS 握手时会卡死。

## 文件结构

| 文件 | 作用 |
| --- | --- |
| `src/main.cpp` | 启动流程、刷新节奏、数据变化判断 |
| `src/net.cpp` | Wi-Fi、NTP、HTTP/HTTPS GET |
| `src/weather.cpp` | IP 定位、Open-Meteo 解析、中文天气描述 |
| `src/ui.cpp` | 400×300 中文天气界面、天气图标、状态标签 |
| `include/config.h` | 刷新间隔、超时、时区、兜底坐标 |
| `include/secrets.h` | Wi-Fi 凭据（不提交） |

## 刷新与闪烁

三色电子纸整页刷新会经历黑/白/红多次翻转，约 5 秒，这是面板特性，无法完全消除。
固件通过两个手段减少刷新次数：

- 10 分钟才请求一次数据
- 数据未变化时不重绘

局部刷新实测有残影且影响红色区域，未使用，详见 `../tests/logs/2026-11-26-epaper-refresh.md`。

## 下一步

- 接入 AHT10：天气页显示室内温湿度
- 网络恢复后启用 Codex app-server 实时额度
- 打板时给 EC11 增加外部上拉和滤波电容
