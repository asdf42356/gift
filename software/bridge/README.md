# Token 主机桥接

本机运行的局域网服务。设备只通过 HTTP 读取一份无密钥快照，不接触 Codex 的 OAuth、Cookie 或 API key。

## 启动

```bash
cd software/bridge
node src/server.mjs
```

默认监听 `0.0.0.0:8787`。首次启动会生成：

- `config/local/bridge-token`：设备鉴权用的随机 token
- 设备请求需要带 `Authorization: Bearer <token>` 或 `X-Bridge-Token: <token>`

## 接口

- `GET /api/health`：健康检查
- `GET /api/snapshot`：统一快照
- `GET /api/snapshot?refresh=1`：跳过 60 秒缓存

## 数据源

默认只启用 DeepSeek。Codex 适配器保留，但需要在 `config/local/bridge.json` 中显式加入 `codex_local`。

### DeepSeek（默认，在线）

把 API key 写入 `config/local/deepseek-key`（单行），桥接会请求：

```text
GET https://api.deepseek.com/user/balance
```

返回余额信息。未配置 key 时状态为 `unconfigured`。

### Codex（可选，离线）

读取 `~/.codex/sessions/**/*.jsonl` 中最近一次 `token_count` 事件，提取：

- `rate_limits.primary`：5 小时窗口（`used_percent`、`window_minutes`、`resets_at`）
- `rate_limits.secondary`：7 天窗口
- `plan_type`、`credits`
- `info.total_token_usage`：本次会话输入/输出/缓存 token

不联网、不读取 `auth.json`。数据时间戳超过 30 分钟会标记为 `cached`。

启用方式：

```json
{ "providers": ["deepseek", "codex_local"] }
```

### 中转站

`totokens.cc` 不是 new-api/one-api，未提供标准账单接口。当前没有适配器；等拿到该站的面板/API 文档后再加。

## 配置

可选 `config/local/bridge.json`：

```json
{
  "port": 8787,
  "bind": "0.0.0.0",
  "providers": ["codex_local", "deepseek"],
  "codexHome": "C:/Users/your-name/.codex",
  "cacheMs": 60000
}
```

启动参数：

- `--mock`：使用模拟数据，便于调试屏幕
- `--port=9000`：覆盖端口

## 安全边界

- 只监听局域网，不要做端口转发或暴露到公网。
- token 保存在 `config/local/`，已被 `.gitignore` 忽略。
- 桥接不读取、不返回 Codex 的 OAuth/Cookie/API key。
- DeepSeek key 只在主机内存中使用，不写入快照。

## Windows 防火墙

首次启动 Node 监听端口时 Windows 可能弹窗，需要允许“专用网络”访问，否则 ESP32 连不上。
