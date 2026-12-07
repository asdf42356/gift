# ADR-004：Token 主机桥接与多来源适配

- 状态：Codex 本地来源与 DeepSeek 余额已验证
- 日期：2026-11-26
- 依据：[桌面 Token + 环境信息显示器调研](../../research/desktop-token-monitor-research.md)、[codex-meter](https://github.com/waveshareteam/codex-meter)、本机 Codex 0.167.0 协议 schema

## 背景

Token 用量没有统一的行业协议，不同供应商的统计方式不同。设备端不能保存 OAuth、Cookie 或 API key，因此采用「主机桥接 + 无密钥快照」的结构。

## 各来源协议差异

| 来源 | 可用接口 | 能拿到什么 | 限制 |
| --- | --- | --- | --- |
| Codex / ChatGPT 订阅 | 本地 `codex app-server` 的 `account/rateLimits/read` | 5 小时 / 7 天窗口的已用比例、重置时间、套餐 | 需要访问 `chatgpt.com`；离线时不可用 |
| Codex 本地会话 | `~/.codex/sessions/**/*.jsonl` 的 `token_count` 事件 | 最后一次缓存的 5h/7d 额度、会话 token 数、模型 | 数据可能过期，需要标记 `cached` |
| DeepSeek | `GET https://api.deepseek.com/user/balance` | 账户余额（CNY/USD） | 没有公开的按 token 用量接口 |
| OpenAI API | Admin Usage / Costs API | 组织级 token、请求数和费用 | 需要组织 Admin key，与订阅额度不是同一指标 |
| Anthropic Claude | Admin API 用量/费用；订阅额度依赖本地登录态或内部接口 | 组织级用量或订阅窗口 | 没有统一的公开订阅额度接口 |
| Gemini | Google Cloud 账单/配额或 AI Studio 用量 | 费用或配额 | 没有简单的单 key 剩余额度接口 |
| 第三方中转 | 取决于面板软件（new-api/one-api/自研） | 余额、请求数或 token | 各家不同；`totokens.cc` 不是标准面板，未提供账单接口 |

结论：必须按来源写适配器，桥接层输出统一快照，设备端只认快照格式。

## 决策

### 结构

```text
Codex 本地会话 / DeepSeek / 其他适配器
        ↓
software/bridge（Node.js，监听局域网 8787）
  ├─ 统一 JSON 快照
  ├─ Bearer token 鉴权
  ├─ 60 秒缓存
  └─ 不读取、不转发任何 OAuth/Cookie/API key
        ↓ HTTP
ESP32-S3 设备端 Token 页面
```

### 统一快照

```json
{
  "schema": 1,
  "server_time": "2026-11-26T06:19:06.953Z",
  "providers": [
    {
      "id": "codex",
      "label": "Codex",
      "state": "cached",
      "captured_at": "2026-11-11T01:00:46.988Z",
      "plan": "plus",
      "windows": [
        {"key": "primary", "label": "5小时", "minutes": 300,
         "used_percent": 7, "remaining_percent": 93, "resets_at": 1794375742},
        {"key": "secondary", "label": "7天", "minutes": 10080,
         "used_percent": 60, "remaining_percent": 40, "resets_at": 1794364936}
      ],
      "usage": {"input_tokens": 2308540, "output_tokens": 10588, "total_tokens": 2319128},
      "models": ["gpt-6.1-terra", "gpt-6.1-sol"],
      "credits": {"has_credits": false, "unlimited": false, "balance": "0"}
    },
    {
      "id": "deepseek",
      "label": "DeepSeek",
      "state": "live",
      "balance": {"currency": "CNY", "total": "48.50", "granted": "0.00", "topped_up": "48.50"}
    }
  ]
}
```

`state` 取值：`live`、`cached`、`unconfigured`、`error`、`unavailable`。

### 安全

- 桥接只监听局域网，不做公网端口转发。
- 设备端使用 64 字符随机 token，放在 `firmware/include/secrets.h`；桥接 token 在 `config/local/bridge-token`。
- 设备端不保存 Codex OAuth/Cookie，也不保存 DeepSeek key；DeepSeek key 只在主机内存中使用。
- 快照不包含邮箱、账号 ID、OAuth token、Cookie 或 API key。

### 设备端

- v0.1 设备端只展示 DeepSeek 余额；Codex 适配器保留在桥接中，但默认不启用。
- Token 作为单独页面，默认显示；EC11 旋转在 DeepSeek 页和天气页之间切换，按压手动刷新。
- 每 5 分钟拉取一次；数据未变化时跳过重绘。
- 桥接不可达时显示「离线」，未配置 key 时显示「未配置」。

## 后果

- 主机必须开机并在同一局域网。
- Codex 本地数据依赖最后一次会话；长期不用 Codex 时会显示过期数据，必须标记 `cached`。
- 中转站没有标准用量接口，若需要统计其用量，只能按该面板的私有 API 单独写适配器，或让请求经过自建代理计数。
- Gemini/Claude 等来源需要各自的后台 API 或本地登录态，不能共用一个接口。

## 后续

1. DeepSeek key 配置后验证余额页面。
2. 网络恢复后启用 `codex app-server` 实时额度适配器。
3. 接入 EC11 实现天气页/Token 页切换。
4. 若中转站提供面板文档，再增加对应适配器。
