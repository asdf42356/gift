import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));

// software/bridge/src -> project root
export const PROJECT_ROOT = path.resolve(here, "../../..");
export const LOCAL_CONFIG_DIR = path.join(PROJECT_ROOT, "config", "local");
