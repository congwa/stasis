#!/usr/bin/env python3
"""检查构建好的 Stasis.app 里由系统显示的文字，每种语言都要有。由 ctest 运行。

用法：bundle.py <Stasis.app>
"""

import json
import plistlib
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# 系统问用户能不能使用麦克风时显示的文字，在 translations/ 和 Info.plist 里的键。
TEXT_KEY = "recording.microphone.purpose"
INFO_KEY = "NSMicrophoneUsageDescription"


def main():
    contents = Path(sys.argv[1]) / "Contents"
    info = plistlib.loads((contents / "Info.plist").read_bytes())
    texts = {path.stem: json.loads(path.read_text()).get(TEXT_KEY) for path in ROOT.glob("translations/*.json")}
    # 没有用户的语言时，系统用 CFBundleDevelopmentRegion 的，没有翻译时用 Info.plist 里的。
    expected = {
        "CFBundleDevelopmentRegion": "en",
        "CFBundleLocalizations": sorted(texts),
        INFO_KEY: texts["en"],
    }
    actual = {key: info.get(key) for key in expected}
    actual["CFBundleLocalizations"] = sorted(actual["CFBundleLocalizations"] or [])
    for language, text in texts.items():
        file = contents / f"Resources/{language}.lproj/InfoPlist.strings"
        expected[f"{language} 的麦克风说明"] = text
        actual[f"{language} 的麦克风说明"] = (
            json.loads(subprocess.check_output(["plutil", "-convert", "json", "-o", "-", file]))[INFO_KEY]
            if file.exists()
            else None
        )
    errors = [
        f"{contents.parent.name}: {name}应该是 {value}，实际是 {actual[name]}，检查 CMakeLists.txt"
        for name, value in expected.items()
        if actual[name] != value
    ]
    print("\n".join(errors) or "没有发现问题")
    return bool(errors)


if __name__ == "__main__":
    sys.exit(main())
