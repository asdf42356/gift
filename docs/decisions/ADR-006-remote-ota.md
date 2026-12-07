# ADR-006：远程 OTA 自动更新（GitHub manifest 方案）

- 状态：已验证
- 日期：2026-12-07
- 依据：[ADR-005 AHT10 与 OTA](ADR-005-aht10-ota.md)。设备可能不在电脑所在局域网，ArduinoOTA（局域网推流）覆盖不到，需要一个"设备自己检查更新"的通道。

## 背景

- 约束：设备只连 Wi-Fi（可能不在电脑同一网络），固件约 1.8MB，希望零服务器费用，国内网络可达。
- 决策：设备定时拉取 GitHub 仓库里的 `manifest.json`（版本号 + 下载地址 + size + md5），发现新版本就下载写入备用槽位并重启。发布 = 提交 bin 和 manifest 到仓库，无任何服务器。

## 决策

### 数据流

- `firmware/releases/manifest.json`：`{version, url, urlAlt, size, md5}`。
- 主源 `raw.githubusercontent.com/asdf42356/gift/main/...`（缓存约 5 分钟，国内时通时不通）；
  备源 `cdn.jsdelivr.net/gh/asdf42356/gift@main/...`（国内可达性好，缓存最长 12 小时）。
- 固件下载地址也带双源：raw 的 `firmware.bin?v=<N>` + jsDelivr 的**版本化文件名** `firmware-v<N>.bin`（jsDelivr 按路径缓存，固定文件名会拉到旧包，md5 校验失败，所以必须版本化）。

### 设备端（`firmware/src/ota_update.cpp`）

- 触发：开机 15 秒后首次检查（先渲染页面再检查），之后每 24 小时；失败 1 小时后重试。配置在 `config.h`（`OTA_MANIFEST_URL` / `OTA_MANIFEST_URL_FALLBACK`，留空禁用）。
- 检查：两个源依次尝试 → 版本号整数比较（`FW_VERSION_NUM`）→ 有更新则屏幕显示"固件更新中，请勿断电"→ 下载（1KB 流式写入 `Update`）→ `setMD5` 校验 → 重启。下载失败自动切备用地址。
- 失败安全性：写入/校验失败时保留现固件、恢复显示、1 小时后重试；不会变砖。
- 启动串口打印 `fw: v<N>`，便于确认设备实际版本。

### 发版流程（`scripts/release.py`）

```
python scripts/release.py --bump   # 版本+1 → 编译 → 复制 bin（含版本化副本）→ 生成 manifest
git add firmware/releases && git commit && git push
```

- 仓库地址写死在脚本顶部 `GITHUB_REPO = "asdf42356/gift"`。
- 推送走本机代理（仓库级 `git config http.proxy http://127.0.0.1:7897`）。
- 版本号由脚本直接改写 `config.h` 的 `FW_VERSION_NUM`，保证固件与 manifest 一致。

## 验证（2026-12-07 实测）

1. v2（带检查功能的版本）经 ArduinoOTA 推入设备 → 开机 15 秒后自动拉到 v3 manifest → 下载写入 → 重启运行 v3。
2. v4 发布后经 ArduinoOTA 推入 → 串口确认 `fw: v4`、`up to date (local 4, remote 4)`。
3. raw 不可达（第二次检查 `manifest fetch failed`）促成了双源设计；备源逻辑随 v4 上线。

## 后果

- 零费用；公开仓库的源码与固件公开（私有仓库需要 token，设备端内嵌令牌有泄漏风险，放弃）。
- 若 raw 与 jsDelivr 同时不可达，设备保持旧版本（无副作用，下次再试）。
- manifest 走 jsDelivr 时最多延迟 12 小时生效；raw 优先缓解。
- 固件镜像未签名，HTTPS 也未校验证书（与天气接口一致）；商业化前需要签名 + 证书固定。
- 应用槽位 1.92MB 上限不变（见 ADR-005）。
