# ESP32-S3 SuperMini 引脚分析（含 AHT10）

## 推荐完整分配

| 功能 | GPIO | 接口 |
| --- | ---: | --- |
| AHT10 SDA | GPIO1 | I²C 数据；需要 3.3V 上拉（模块已带上拉则不重复） |
| AHT10 SCL | GPIO2 | I²C 时钟；需要 3.3V 上拉（模块已带上拉则不重复） |
| PEC11R A | GPIO4 | GPIO；使用内部上拉 |
| PEC11R B | GPIO5 | GPIO；使用内部上拉 |
| PEC11R SW | GPIO6 | GPIO；使用内部上拉，按下为低电平 |
| 电子纸 CS1 | GPIO8 | GPIO；驱动板无上拉时约 10kΩ 上拉到 3.3V |
| 电子纸 DC | GPIO9 | GPIO；通常不需要外部上拉 |
| 电子纸 RST | GPIO10 | GPIO；驱动板无上拉时可约 10kΩ 上拉到 3.3V |
| 电子纸 SPI MOSI | GPIO11 | SPI |
| 电子纸 SPI SCK | GPIO12 | SPI |
| 电子纸 BUSY | GPIO13 | GPIO 输入 |

总计使用 11 个 GPIO，仍然有 GPIO7 等脚位可作为后续扩展。

## AHT10 连接

- AHT10 `VCC` → SuperMini `3V3`
- AHT10 `GND` → SuperMini `GND`
- AHT10 `SDA` → GPIO1
- AHT10 `SCL` → GPIO2
- AHT10 默认 I²C 地址：`0x38`

AHT10 的 I²C 地址固定为 `0x38`，当前总线上没有其他 I²C 设备，因此不会发生地址冲突。模块若自带上拉电阻，通常可以直接接入；若没有上拉，需要补充 SDA/SCL 上拉到 3.3V。

## PEC11R 旋钮连接

当前数据手册对应 `PEC11R-4xxxF-Sxxxx` 带按压型号：

- `A` → GPIO4
- `B` → GPIO5
- `C` → GND（旋转公共端）
- `1` → GPIO6
- `2` → GND（按键公共端）

旋钮本体是无源触点，不接 3.7V 或 3.3V。GPIO4、GPIO5、GPIO6 使用 ESP32 内部上拉；`A/B` 反接只会改变顺逆时针方向，`1/2` 反接不影响按键功能。

## 上拉原则

- AHT10 `SDA/SCL`：必须存在上拉到 3.3V，典型值 4.7kΩ；模块已带上拉时不重复添加。
- PEC11R `A/B/SW`：使用 ESP32 内部上拉即可，外部上拉和 10nF 滤波电容作为可选项。
- 电子纸 `CS1`：无驱动板上拉时，约 10kΩ 上拉到 3.3V，保证上电默认不选中。
- 电子纸 `RST`：无驱动板上拉时，可约 10kΩ 上拉到 3.3V。
- 电子纸 `DC`：通常不需要外部上拉。
- 电子纸 `BUSY`：先按驱动板输出定义处理；未确认是开漏输出前不要盲目加上拉。

## 注意

电子纸驱动板上的 `SDA` 是 SPI MOSI，使用 GPIO11；AHT10 的 `SDA` 是 I²C 数据线，使用 GPIO1。两者名称相同但不是同一条总线。
