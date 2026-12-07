import fs from "node:fs";

const ENDPOINT = "https://api.deepseek.com/user/balance";
const TIMEOUT_MS = 10_000;

function readKey(keyFile) {
  if (process.env.DEEPSEEK_API_KEY) return process.env.DEEPSEEK_API_KEY.trim();
  try {
    return fs.readFileSync(keyFile, "utf8").trim();
  } catch {
    return "";
  }
}

export async function fetchDeepSeek({ keyFile }) {
  const key = readKey(keyFile);
  if (!key) {
    return {
      id: "deepseek",
      label: "DeepSeek",
      state: "unconfigured",
      captured_at: null,
      error: "未配置 config/local/deepseek-key",
    };
  }

  const controller = new AbortController();
  const timer = setTimeout(() => controller.abort(), TIMEOUT_MS);
  try {
    const response = await fetch(ENDPOINT, {
      headers: {
        Authorization: `Bearer ${key}`,
        Accept: "application/json",
      },
      signal: controller.signal,
    });
    if (!response.ok) {
      return {
        id: "deepseek",
        label: "DeepSeek",
        state: "error",
        captured_at: new Date().toISOString(),
        error: `HTTP ${response.status}`,
      };
    }

    const data = await response.json();
    const info = Array.isArray(data.balance_infos) ? data.balance_infos[0] : null;
    return {
      id: "deepseek",
      label: "DeepSeek",
      state: "live",
      captured_at: new Date().toISOString(),
      available: Boolean(data.is_available),
      balance: info
        ? {
            currency: info.currency ?? null,
            total: info.total_balance ?? null,
            granted: info.granted_balance ?? null,
            topped_up: info.topped_up_balance ?? null,
          }
        : null,
    };
  } catch (error) {
    return {
      id: "deepseek",
      label: "DeepSeek",
      state: "error",
      captured_at: new Date().toISOString(),
      error: error.name === "AbortError" ? "请求超时" : String(error.message || error),
    };
  } finally {
    clearTimeout(timer);
  }
}
