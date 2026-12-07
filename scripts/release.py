#!/usr/bin/env python3
"""发版脚本：编译固件并生成 OTA manifest。

流程：
  1. （--bump 时）把 firmware/include/config.h 里的 FW_VERSION_NUM +1
  2. pio run 编译
  3. 把 firmware.bin 复制到 firmware/releases/firmware.bin
  4. 计算 size + md5，生成 firmware/releases/manifest.json

设备按 manifest.json 的 version 和本地 FW_VERSION_NUM 比较决定是否更新。
发布 = 跑一次本脚本，然后把改动（含 bin 和 manifest）推到 GitHub。
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware"
CONFIG = FIRMWARE / "include" / "config.h"
RELEASES = FIRMWARE / "releases"
BIN = FIRMWARE / ".pio" / "build" / "esp32s3-supermini" / "firmware.bin"

# GitHub 仓库（owner/repo）和分支；设备从 raw.githubusercontent.com 拉取。
GITHUB_REPO = "asdf42356/gift"
GITHUB_BRANCH = "main"

VERSION_PATTERN = re.compile(r"^#define FW_VERSION_NUM (\d+).*$", re.M)


def read_version() -> int:
    text = CONFIG.read_text(encoding="utf-8")
    match = VERSION_PATTERN.search(text)
    if not match:
        raise SystemExit(f"在 {CONFIG} 里找不到 FW_VERSION_NUM")
    return int(match.group(1))


def bump_version(current: int) -> int:
    new = current + 1
    text = CONFIG.read_text(encoding="utf-8")
    CONFIG.write_text(
        VERSION_PATTERN.sub(f"#define FW_VERSION_NUM {new}", text, count=1),
        encoding="utf-8",
    )
    return new


def build() -> None:
    import os

    subprocess_env = os.environ.copy()
    subprocess_env.setdefault("PLATFORMIO_CORE_DIR", "C:/pio")
    subprocess.run(
        [str(ROOT / ".venv" / "Scripts" / "pio.exe"), "run", "-d", str(FIRMWARE)],
        check=True,
        env=subprocess_env,
    )


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(65536), b""):
            digest.update(block)
    return digest.hexdigest()


def main() -> None:
    parser = argparse.ArgumentParser(description="编译固件并生成 OTA manifest")
    parser.add_argument("--bump", action="store_true", help="发新版本：版本号 +1")
    parser.add_argument("--version", type=int, help="强制指定版本号（写回 config.h）")
    args = parser.parse_args()

    version = read_version()
    if args.version is not None:
        version = args.version
        text = CONFIG.read_text(encoding="utf-8")
        CONFIG.write_text(
            VERSION_PATTERN.sub(f"#define FW_VERSION_NUM {version}", text, count=1),
            encoding="utf-8",
        )
    elif args.bump:
        version = bump_version(version)
    print(f"固件版本: {version}")

    build()

    RELEASES.mkdir(parents=True, exist_ok=True)
    target = RELEASES / "firmware.bin"
    shutil.copyfile(BIN, target)
    # 版本化副本给 jsDelivr 用：jsDelivr 对固定文件名有 12h 缓存，
    # 文件名带版本号才能保证设备拉到新包。
    versioned = RELEASES / f"firmware-v{version}.bin"
    shutil.copyfile(BIN, versioned)
    size = target.stat().st_size
    md5 = hashlib.md5(target.read_bytes()).hexdigest()

    if GITHUB_REPO:
        base_raw = (
            f"https://raw.githubusercontent.com/{GITHUB_REPO}/{GITHUB_BRANCH}"
            f"/firmware/releases"
        )
        base_jsd = (
            f"https://cdn.jsdelivr.net/gh/{GITHUB_REPO}@{GITHUB_BRANCH}"
            f"/firmware/releases"
        )
        url = f"{base_raw}/firmware.bin?v={version}"
        url_alt = f"{base_jsd}/firmware-v{version}.bin"
    else:
        url = ""
        url_alt = ""
        print("警告: scripts/release.py 里 GITHUB_REPO 未配置，manifest url 为空")

    manifest = {
        "version": version,
        "url": url,
        "urlAlt": url_alt,
        "size": size,
        "md5": md5,
    }
    manifest_path = RELEASES / "manifest.json"
    manifest_path.write_text(
        json.dumps(manifest, indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
    )

    print(f"bin:     {target} ({size} bytes)")
    print(f"manifest: {manifest_path}")
    print("发布: 提交并推送 firmware/releases/ 下的两个文件到 GitHub")


if __name__ == "__main__":
    main()
