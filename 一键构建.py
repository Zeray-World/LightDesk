# -*- coding: utf-8 -*-
"""
LightDesk 一键构建（纯 Python 实现，不依赖 Git Bash / curl / unzip）
推荐用法（Windows）：
    py -3.12 一键构建.py
Linux 下同样可用：
    python3 一键构建.py
首次运行会自动安装 ziglang==0.13.0 与 pefile 到 build/tools，并下载校验 WebView2 SDK。
"""
import glob
import hashlib
import os
import shutil
import subprocess
import sys
import urllib.request
import zipfile
from pathlib import Path

SDK_URL = "https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.3537.50/microsoft.web.webview2.1.0.3537.50.nupkg"
SDK_SHA256 = "5ea526bbd728adda0da4d31219267e96460494a427e4894c4e09d9f320f4b9aa"


def run(cmd, cwd, env=None, desc=""):
    print(f"\n>>> {desc or cmd[0]}", flush=True)
    r = subprocess.run([str(x) for x in cmd], cwd=str(cwd), env=env)
    if r.returncode != 0:
        raise RuntimeError(f"{desc or cmd[0]} 失败（退出码 {r.returncode}）")


def find_rc_exe():
    roots = []
    for key in ("ProgramFiles(x86)", "ProgramFiles"):
        v = os.environ.get(key)
        if v:
            p = Path(v) / "Windows Kits" / "10" / "bin"
            if p.is_dir():
                roots.append(p)
    candidates = []
    for base in roots:
        for rc in base.glob("*/x64/rc.exe"):
            candidates.append(rc)
    def ver_key(p):
        try:
            return tuple(int(x) for x in p.parent.parent.name.split("."))
        except ValueError:
            return (0,)
    candidates.sort(key=ver_key)
    return candidates[-1] if candidates else None


def main():
    root = Path(__file__).resolve().parent
    os.chdir(root)
    build = root / "build"
    tools = build / "tools"
    build.mkdir(exist_ok=True)
    pyexe = sys.executable
    print(f"项目目录：{root}\nPython：{pyexe} ({sys.version.split()[0]})", flush=True)

    env = dict(os.environ)
    old_pp = env.get("PYTHONPATH", "")
    env["PYTHONPATH"] = str(tools) + (os.pathsep + old_pp if old_pp else "")
    env["ZIG_LOCAL_CACHE_DIR"] = str((build / "cache").resolve())
    env["ZIG_GLOBAL_CACHE_DIR"] = str((build / "zigcache").resolve())

    zig_name = "zig.exe" if os.name == "nt" else "zig"
    zig = tools / "ziglang" / zig_name
    if not zig.is_file() or not (tools / "pefile.py").is_file():
        run([pyexe, "-m", "pip", "install", "--disable-pip-version-check",
             "--target", str(tools), "ziglang==0.13.0", "pefile==2024.8.26"], root, env, "安装 ziglang 0.13.0 与 pefile")
    else:
        print("zig 与 pefile 已就绪，跳过安装。", flush=True)

    sdk_dir = build / "sdk"
    if not (sdk_dir / "build" / "native" / "x64" / "WebView2Loader.dll").is_file():
        sdk_zip = build / "sdk.zip"
        print("下载 WebView2 SDK 1.0.3537.50 ...", flush=True)
        req = urllib.request.Request(SDK_URL, headers={"User-Agent": "LightDesk-Build"})
        with urllib.request.urlopen(req, timeout=120) as resp, open(sdk_zip, "wb") as f:
            shutil.copyfileobj(resp, f)
        digest = hashlib.sha256(sdk_zip.read_bytes()).hexdigest()
        if digest != SDK_SHA256:
            sdk_zip.unlink(missing_ok=True)
            raise RuntimeError(f"SDK SHA256 校验失败：{digest}")
        print("SDK SHA256 校验通过，解压中...", flush=True)
        sdk_dir.mkdir(exist_ok=True)
        with zipfile.ZipFile(sdk_zip) as z:
            z.extractall(sdk_dir)
    else:
        print("WebView2 SDK 已就绪，跳过下载。", flush=True)

    run([pyexe, "makeicon.py"], root, env, "生成图标")

    rc_exe = find_rc_exe()
    if rc_exe:
        run([rc_exe, "/nologo", "/fo", str(build / "app.res"), "app.rc"], root, env, "使用 Windows SDK rc.exe 编译资源")
    else:
        run([str(zig), "rc", "/fo", "build/app.res", "app.rc"], root, env, "使用 zig rc 编译资源")

    # #include_next 避免 Windows 下 EventToken.h 因大小写不敏感自包含
    (build / "EventToken.h").write_text("#include_next <eventtoken.h>\n", encoding="ascii")

    run([
        str(zig), "cc", "-target", "x86_64-windows-gnu",
        "-U_WIN32_WINNT", "-D_WIN32_WINNT=0x0A00", "-DNTDDI_VERSION=0x0A000006",
        "-Os", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics", "-municode",
        "-Wl,--subsystem,windows", "-s", "-Ibuild",
        "-isystem", "build/sdk/build/native/include",
        "window.cpp", "build/app.res",
        "-luser32", "-lgdi32", "-lole32", "-lshell32", "-lshlwapi", "-lwinhttp", "-luuid",
        "-o", "build/LightDesk.exe",
    ], root, env, "交叉编译 LightDesk.exe")

    run([pyexe, "pack.py"], root, env, "打包 HTML / TXT / 源码 ZIP")
    html = build / "LightDesk.html"
    if not html.is_file() or html.read_bytes() != (build / "LightDesk.txt").read_bytes():
        raise RuntimeError("打包产物校验失败")
    print(f"\n构建成功！直接双击或用 Chrome/Edge 打开：\n  {html}", flush=True)


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"\n[构建失败] {exc}", file=sys.stderr, flush=True)
        sys.exit(1)
