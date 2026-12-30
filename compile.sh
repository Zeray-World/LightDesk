#!/bin/sh
set -eu
export ZIG_LOCAL_CACHE_DIR="$PWD/build/cache"
export ZIG_GLOBAL_CACHE_DIR="$PWD/build/zigcache"
PYTHON="${PYTHON:-python3}"
zig=build/tools/ziglang/zig

# Windows Git Bash/MSYS 下禁用路径参数转换，并使用官方 Windows SDK rc.exe
# （zig 0.13 自带的 resinator 在 Windows 宿主会段错误崩溃）；Linux 保持原有 zig rc 逻辑。
rc=
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*)
    export MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1
    rc=$(PYTHONPATH= "$PYTHON" -c '
import os, glob
roots = [os.path.join(os.environ.get(k, ""), "Windows Kits", "10", "bin") for k in ("ProgramFiles(x86)", "ProgramFiles")]
found = [p for r in roots if r and os.path.isdir(r) for p in glob.glob(os.path.join(r, "*", "x64", "rc.exe"))]
found.sort(key=lambda s: [int(x) if x.isdigit() else 0 for x in os.path.basename(os.path.dirname(os.path.dirname(s))).split(".")])
print(found[-1] if found else "")
')
    ;;
esac

"$PYTHON" makeicon.py
if [ -n "$rc" ]; then
  res_abs=$(PYTHONPATH= "$PYTHON" -c "import os; print(os.path.abspath('build/app.res'))")
  "$rc" /nologo /fo "$res_abs" app.rc
else
  "$zig" rc /fo build/app.res app.rc
fi
# #include_next 跳过 build/ 目录自身，避免 Windows 大小写不敏感导致 <eventtoken.h> 自包含死循环；Linux 下同样引入系统头
echo '#include_next <eventtoken.h>' >build/EventToken.h
"$zig" cc -target x86_64-windows-gnu -U_WIN32_WINNT -D_WIN32_WINNT=0x0A00 -DNTDDI_VERSION=0x0A000006 -Os -fno-exceptions -fno-rtti -fno-threadsafe-statics -municode -Wl,--subsystem,windows -s -Ibuild -isystem build/sdk/build/native/include window.cpp build/app.res -luser32 -lgdi32 -lole32 -lshell32 -lshlwapi -lwinhttp -luuid -o build/LightDesk.exe
PYTHONPATH=build/tools "$PYTHON" pack.py
