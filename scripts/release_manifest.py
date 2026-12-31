#!/usr/bin/env python3
"""用 build/ 里的安装包生成更新清单 build/latest.json，发布时和安装包一起上传，步骤见 RELEASING.md。

用法：scripts/release_manifest.py <版本号> <更新说明文件>
"""

import hashlib
import json
import sys
from pathlib import Path

BUILD = Path(__file__).resolve().parent.parent / "build"
# 平台名和 src/update/Updater.cpp 里的一样，文件名和 scripts/package.sh、scripts/package.ps1 生成的一样。
ENDINGS = {"macos": ".dmg", "windows": "-Setup.exe"}

if len(sys.argv) != 3:
    sys.exit(__doc__)
version, notes = sys.argv[1], Path(sys.argv[2]).read_text(encoding="utf-8")
packages = {}
for platform, ending in ENDINGS.items():
    package = BUILD / f"Stasis-{version}{ending}"
    if not package.exists():
        print(f"没有 {package.name}，这个系统的用户收不到更新", file=sys.stderr)
        continue
    content = package.read_bytes()
    packages[platform] = {
        "url": f"https://github.com/lainbo/stasis/releases/download/v{version}/{package.name}",
        "size": len(content),
        "sha256": hashlib.sha256(content).hexdigest(),
    }
if not packages:
    sys.exit(1)
manifest = {"version": version, "notes": notes, "packages": packages}
(BUILD / "latest.json").write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
