import fs from "node:fs";
import os from "node:os";
import path from "node:path";
import readline from "node:readline";

const MAX_FILES = 500;
const LIVE_WINDOW_MS = 30 * 60 * 1000;

async function walkJsonl(dir, out = []) {
  let entries;
  try {
    entries = await fs.promises.readdir(dir, { withFileTypes: true });
  } catch {
    return out;
  }
  for (const entry of entries) {
    const full = path.join(dir, entry.name);
    if (entry.isDirectory()) {
      await walkJsonl(full, out);
    } else if (entry.isFile() && entry.name.endsWith(".jsonl")) {
      out.push(full);
    }
  }
  return out;
}

async function newestFiles(dir) {
  const files = await walkJsonl(dir);
  const stats = await Promise.all(
    files.map(async (file) => {
      try {
        const stat = await fs.promises.stat(file);
        return { file, mtimeMs: stat.mtimeMs };
      } catch {
        return null;
      }
    }),
  );
  return stats
    .filter(Boolean)
    .sort((a, b) => b.mtimeMs - a.mtimeMs)
    .slice(0, MAX_FILES)
    .map((item) => item.file);
}

async function parseSession(file) {
  const stream = fs.createReadStream(file, { encoding: "utf8" });
  const lines = readline.createInterface({ input: stream, crlfDelay: Infinity });

  let latestToken = null;
  let latestQuota = null;
  const models = new Set();

  for await (const line of lines) {
    if (!line.trim()) continue;
    let obj;
    try {
      obj = JSON.parse(line);
    } catch {
      continue;
    }
    const payload = obj?.payload;
    if (!payload || typeof payload !== "object") continue;

    if (obj.type === "turn_context" && payload.model) {
      models.add(String(payload.model));
    }

    if (payload.type === "token_count") {
      const entry = {
        timestamp: obj.timestamp ?? null,
        info: payload.info ?? null,
        rateLimits: payload.rate_limits ?? null,
      };
      if (entry.info) latestToken = entry;
      if (entry.rateLimits) latestQuota = entry;
    }
  }

  return { latestToken, latestQuota, models: [...models] };
}

function normalizeWindow(window) {
  if (!window || typeof window.used_percent !== "number") return null;
  const used = Math.min(100, Math.max(0, window.used_percent));
  return {
    minutes: window.window_minutes ?? null,
    used_percent: used,
    remaining_percent: Math.max(0, 100 - used),
    resets_at: window.resets_at ?? null,
  };
}

function buildProvider({ latestToken, latestQuota, models }) {
  const limits = latestQuota?.rateLimits ?? {};
  const windows = [];
  const primary = normalizeWindow(limits.primary);
  const secondary = normalizeWindow(limits.secondary);
  if (primary) windows.push({ key: "primary", label: "5小时", ...primary });
  if (secondary) windows.push({ key: "secondary", label: "7天", ...secondary });

  const capturedAt = latestQuota?.timestamp ?? latestToken?.timestamp ?? null;
  const capturedMs = capturedAt ? Date.parse(capturedAt) : NaN;
  const fresh = Number.isFinite(capturedMs) && Date.now() - capturedMs < LIVE_WINDOW_MS;

  return {
    id: "codex",
    label: "Codex",
    state: fresh ? "live" : "cached",
    captured_at: capturedAt,
    plan: limits.plan_type ?? null,
    windows,
    usage: latestToken?.info?.total_token_usage ?? null,
    models,
    credits: limits.credits ?? null,
  };
}

export async function fetchCodexLocal({ codexHome } = {}) {
  const home = codexHome || path.join(os.homedir(), ".codex");
  const sessionsDir = path.join(home, "sessions");
  const files = await newestFiles(sessionsDir);

  for (const file of files) {
    const parsed = await parseSession(file);
    if (parsed.latestQuota || parsed.latestToken) {
      return buildProvider(parsed);
    }
  }

  return {
    id: "codex",
    label: "Codex",
    state: "unavailable",
    captured_at: null,
    windows: [],
    usage: null,
    models: [],
    error: "没有找到 Codex 会话记录",
  };
}
