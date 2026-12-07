import crypto from "node:crypto";
import fs from "node:fs";
import path from "node:path";

import { LOCAL_CONFIG_DIR } from "./paths.mjs";

const DEFAULTS = {
  bind: "0.0.0.0",
  port: 8787,
  providers: ["deepseek"],
  codexHome: null,
  cacheMs: 60_000,
};

function readJsonIfExists(file) {
  if (!fs.existsSync(file)) return {};
  return JSON.parse(fs.readFileSync(file, "utf8"));
}

function loadOrCreateToken(tokenPath) {
  if (fs.existsSync(tokenPath)) {
    const token = fs.readFileSync(tokenPath, "utf8").trim();
    if (token) return token;
  }
  const token = crypto.randomBytes(32).toString("hex");
  fs.mkdirSync(path.dirname(tokenPath), { recursive: true });
  fs.writeFileSync(tokenPath, token + "\n", { mode: 0o600 });
  return token;
}

export function loadConfig(argv = process.argv.slice(2)) {
  const fileConfig = readJsonIfExists(path.join(LOCAL_CONFIG_DIR, "bridge.json"));
  const config = { ...DEFAULTS, ...fileConfig };

  const portArg = argv.find((arg) => arg.startsWith("--port="));
  if (portArg) config.port = Number(portArg.slice("--port=".length));
  if (argv.includes("--mock")) config.providers = ["mock"];

  const tokenPath = path.join(LOCAL_CONFIG_DIR, "bridge-token");
  config.token = loadOrCreateToken(tokenPath);
  config.tokenPath = tokenPath;
  config.deepseekKeyPath = path.join(LOCAL_CONFIG_DIR, "deepseek-key");
  return config;
}
