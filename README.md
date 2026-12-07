# 桌面 Token 信息终端

这是一个实体桌面设备项目，计划显示 Token 用量、温度、湿度、天气和二氧化碳浓度等信息。

## 目录说明

| 目录 | 用途 |
| --- | --- |
| `docs/` | 项目文档；`memory/` 保存长期记忆和上下文，`requirements/` 保存需求，`decisions/` 保存设计决策 |
| `research/` | 芯片、传感器、显示屏、天气 API 等资料和数据手册 |
| `firmware/` | 设备端固件，例如 MCU、传感器读取、屏幕驱动和通信逻辑 |
| `software/` | 配套软件、服务端或桌面端程序 |
| `scripts/` | 构建、烧录、数据处理和自动化脚本 |
| `hardware/` | 硬件设计；包括原理图、PCB、封装/符号库和 Gerber 生产文件 |
| `mechanical/` | 外壳、结构设计、CAD 和 3D 打印文件 |
| `assets/` | 图标、字体、图片、UI 素材等 |
| `config/` | 配置文件；`local/` 仅保存本机配置和密钥，不提交到版本库 |
| `data/` | 传感器数据、天气数据、Token 用量样本和测试数据 |
| `tests/` | 测试方案、测试程序和测试日志 |
| `production/` | BOM、采购清单、装配说明和生产资料 |
| `releases/` | 可烧录固件、发布包和版本归档 |
| `archive/` | 已废弃或历史版本资料 |

## 文件归类原则

- 源代码放在 `firmware/` 或 `software/`，可重复执行的工具放在 `scripts/`。
- 原理图、PCB 和生产输出文件放在 `hardware/`，不要散落在项目根目录。
- API 密钥、Wi-Fi 密码等私密配置只放在 `config/local/`。
- 需要长期保留的背景信息、接口约定和关键结论写入 `docs/memory/`。
- 每次硬件或软件发布时，将可交付文件复制到 `releases/` 并记录版本号。
