# 串口冒烟测试（T3）

- 日期：2026-11-26
- 目标板：ESP32-S3 SuperMini（QFN56 rev v0.2，4 MB Flash + 2 MB PSRAM）
- 串口：COM36，板载原生 USB-Serial/JTAG，115200 8N1
- 固件：`firmware/src/main.cpp`

## 结果

通过。启动日志与心跳如下：

```text
ESP-ROM:esp32s3-20210327
rst:0x15 (USB_UART_CHIP_RESET),boot:0x28 (SPI_FAST_FLASH_BOOT)
...
=== Gift Token Terminal bring-up ===
chip        : ESP32-S3 rev 2, 2 core(s)
cpu         : 240 MHz
flash       : 4 MB
psram       : 2 MB
free heap   : 347832 bytes
mac         : 28:37:2F:8D:CF:34
heartbeat started
[heartbeat] uptime=1s heap=347832
[heartbeat] uptime=2s heap=347832
...
```

## 过程中修正的问题

1. 板级默认按 8 MB Flash 生成镜像头，实际芯片 4 MB，启动时报
   `Detected size(4096k) smaller than the size in the binary image header(8192k)`。
   修正：`board_upload.flash_size = 4MB`、`board_upload.maximum_size = 4194304`、
   `board_build.partitions = default.csv`。
2. PSRAM 显示 0 MB。Arduino Core 3.x 在 `ESP32_ARDUINO_LIB_BUILDER` 下，
   未定义 `BOARD_HAS_PSRAM` 时会主动清除 `CONFIG_SPIRAM`。
   修正：`build_flags` 增加 `-DBOARD_HAS_PSRAM`。
3. 用户名含中文导致工具链找不到链接脚本。修正：用 `C:\pio` 目录联接指向
   `C:\Users\沉沦\.platformio`，构建时设置 `PLATFORMIO_CORE_DIR=C:/pio`。
