# Token 桥接与 Token 页面验证（T9）

- 日期：2026-11-26
- 主机桥接：`software/bridge`（Node.js，端口 8787）
- 设备端：Token 单独页，默认显示

## 已验证

桥接快照（Codex 本地来源 + DeepSeek 未配置）：

```json
{"schema":1,"providers":[
  {"id":"codex","state":"cached","plan":"plus",
   "windows":[
     {"key":"primary","label":"5小时","used_percent":7,"remaining_percent":93,"resets_at":1794375742},
     {"key":"secondary","label":"7天","used_percent":60,"remaining_percent":40,"resets_at":1794364936}
   ],
   "usage":{"total_tokens":2319128},"models":["gpt-6.1-terra","gpt-6.1-sol"]},
  {"id":"deepseek","state":"unconfigured"}
]}
```

设备启动日志：

```text
wifi: connected, ip=10.18.125.30 rssi=-34
ntp: 2026-11-26 14:27:18
token: 2 providers, 807 bytes
_Update_Fast : 5164998
```

桥接日志：

```text
GET /api/snapshot 200 (codex:cached,deepseek:unconfigured)
```

用户目视确认：Token 页排版清晰，5 小时 93%、7 天 40%、进度条、重置时间、缓存标签均正常。

## DeepSeek 余额

配置 `config/local/deepseek-key` 后，快照状态变为 `live`，`GET /user/balance` 返回 CNY 余额并通过设备端显示。用户目视确认金额和排版正常。余额数值不写入文档。

## 最终页面（DeepSeek-only）

按用户要求，桥接默认只启用 `deepseek`，设备端改为单卡片：

- 居中大号余额、CNY、充值余额、赠送余额
- 右上角 `实时` 标签
- 底部接口地址和更新时间

验证日志：

```text
[bridge] providers: deepseek
GET /api/snapshot 200 (deepseek:live)
device: token: 1 providers, 259 bytes
_Update_Fast : 5166000
```

用户目视确认页面正常。

## 说明

- Codex 数据来自 `~/.codex/sessions` 中 2026-11-11 的最后一次 `token_count`，因此状态为 `cached`。
- 本机当前无法访问 `chatgpt.com`（代理未运行），实时额度适配器暂不可用。
- DeepSeek key 尚未配置；配置后 `state` 应为 `live` 并显示余额。
- 中转站 `totokens.cc` 不是 new-api/one-api，`/v1/dashboard/billing/*` 返回 404，暂无标准用量接口。
