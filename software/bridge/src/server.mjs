import crypto from "node:crypto";
import http from "node:http";

import { loadConfig } from "./config.mjs";
import { fetchCodexLocal } from "./providers/codex-local.mjs";
import { fetchDeepSeek } from "./providers/deepseek.mjs";
import { fetchMock } from "./providers/mock.mjs";

const config = loadConfig();
let cache = { at: 0, body: null };

function send(res, status, body) {
  const payload = JSON.stringify(body);
  res.writeHead(status, {
    "Content-Type": "application/json; charset=utf-8",
    "Cache-Control": "no-store",
    "Content-Length": Buffer.byteLength(payload),
  });
  res.end(payload);
}

function safeEqual(a, b) {
  const left = Buffer.from(String(a));
  const right = Buffer.from(String(b));
  return left.length === right.length && crypto.timingSafeEqual(left, right);
}

function isAuthorized(req) {
  const header = req.headers.authorization ?? "";
  const bearer = header.startsWith("Bearer ") ? header.slice("Bearer ".length) : "";
  const alt = req.headers["x-bridge-token"] ?? "";
  return safeEqual(bearer, config.token) || safeEqual(alt, config.token);
}

async function buildProvider(id) {
  try {
    if (id === "codex_local") {
      return await fetchCodexLocal({ codexHome: config.codexHome });
    }
    if (id === "deepseek") {
      return await fetchDeepSeek({ keyFile: config.deepseekKeyPath });
    }
    if (id === "mock") {
      return await fetchMock();
    }
    return { id, label: id, state: "error", error: "unknown provider" };
  } catch (error) {
    return { id, label: id, state: "error", error: String(error?.message || error) };
  }
}

async function buildSnapshot() {
  const providers = await Promise.all(config.providers.map(buildProvider));
  return {
    schema: 1,
    server_time: new Date().toISOString(),
    providers: providers.flat(),
  };
}

async function getSnapshot(force) {
  const now = Date.now();
  if (!force && cache.body && now - cache.at < config.cacheMs) {
    return cache.body;
  }
  const body = await buildSnapshot();
  cache = { at: now, body };
  return body;
}

const server = http.createServer(async (req, res) => {
  const url = new URL(req.url ?? "/", `http://${req.headers.host ?? "localhost"}`);

  if (!isAuthorized(req)) {
    send(res, 401, { error: "unauthorized" });
    console.log(`[bridge] ${req.method} ${url.pathname} 401`);
    return;
  }

  if (req.method === "GET" && url.pathname === "/api/health") {
    send(res, 200, { ok: true, uptime: Math.round(process.uptime()) });
    console.log(`[bridge] GET /api/health 200`);
    return;
  }

  if (req.method === "GET" && url.pathname === "/api/snapshot") {
    try {
      const body = await getSnapshot(url.searchParams.get("refresh") === "1");
      send(res, 200, body);
      const states = body.providers.map((provider) => `${provider.id}:${provider.state}`).join(",");
      console.log(`[bridge] GET /api/snapshot 200 (${states})`);
    } catch (error) {
      send(res, 500, { error: String(error?.message || error) });
      console.log(`[bridge] GET /api/snapshot 500 ${error?.message || error}`);
    }
    return;
  }

  send(res, 404, { error: "not found" });
  console.log(`[bridge] ${req.method} ${url.pathname} 404`);
});

server.listen(config.port, config.bind, () => {
  console.log(`[bridge] listening on http://${config.bind}:${config.port}`);
  console.log(`[bridge] providers: ${config.providers.join(", ")}`);
  console.log(`[bridge] token file: ${config.tokenPath} (${config.token.length} chars)`);
  console.log("[bridge] device URL: http://<this-pc-lan-ip>:port/api/snapshot");
});

for (const signal of ["SIGINT", "SIGTERM"]) {
  process.on(signal, () => {
    server.close(() => process.exit(0));
  });
}
