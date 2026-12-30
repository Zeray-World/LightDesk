# 轻窗 LightDesk

> **输入一个网址，一键生成属于你的 Windows 桌面应用。**

![HTML](https://img.shields.io/badge/HTML-single%20file-e34f26?logo=html5&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Windows%2010%20%2F%2011%20x64-2563eb?logo=windows&logoColor=white)
![WebView2](https://img.shields.io/badge/Runtime-WebView2%20%2F%20Browser-10a37f?logo=microsoftedge&logoColor=white)
![Build](https://img.shields.io/badge/Build-Zig%20%2B%20Python-3c873a?logo=zig&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-green)

「轻窗 LightDesk」是一个**单文件、纯本机**的网址转桌面应用生成器：用新版 Edge 或 Chrome 打开 `LightDesk.html`，填上可信网站的地址、应用名称和图标，点一下就能下载一个 ZIP。完整解压后双击同名 EXE，网站就会以独立桌面窗口的形式打开。

网址、图标和生成过程全部留在本机，生成器不会访问目标网站，也不会把内容上传到任何地方。

---

## 界面截图

![首页 · 实时预览](screenshots/01-home.png)

打开即用：左侧填写网站地址、应用名称、上传图标或选择首字图标颜色；右侧选择运行方式与标题栏样式，下方实时预览桌面窗口外观。

![自定义标题栏](screenshots/02-custom.png)

支持**原生标题栏**、**颜色和标题**（背景色 + 自定义标题文字）与**自定义高度**（24–72 像素），也可以开启**无缝模式**彻底隐藏标题栏。

![上传自定义图标](screenshots/03-icon.png)

上传 PNG、JPG、WebP 或 ICO 后会自动等比缩放、居中透明补边，生成 16 / 24 / 32 / 48 / 64 / 128 六种尺寸的 EXE 图标，预览同步更新。

![使用说明](screenshots/04-guide.png)

内置使用说明弹窗：生成、解压启动、登录会话保存和运行方式选择都写在里面。

---

## 功能

- **单文件生成器**：一个 `LightDesk.html` 搞定全部流程，无需安装、无需联网、无需命令行
- **两种运行方式**
  - **WebView2**：使用系统 Microsoft Edge WebView2 运行时，独立 `Data` 目录保存登录状态与缓存，支持自定义标题栏
  - **系统浏览器**：使用 Windows 默认浏览器配置，默认浏览器为 Edge / Chrome / Brave / Vivaldi 时优先以 `--app` 独立窗口打开
- **标题栏三种玩法**
  - **原生标题栏**：保持 Windows 默认外观
  - **颜色和标题**：自定义背景色与标题文字，前景色按明暗自动切换
  - **自定义高度**：24–72 像素，默认 36 像素，可单独使用或配合颜色和标题
  - **无缝模式**：隐藏整个标题栏，网页铺满窗口；顶部 24 像素可拖动，Alt + 鼠标左键任意位置拖动，四边外侧 4 像素缩放，F10 切换按钮栏，Alt + F4 关闭
- **自定义图标**：支持 PNG、JPG、WebP、BMP、ICO（含内嵌 PNG 的 ICO 兜底解码），上传后自动生成六种尺寸的 EXE 图标；不传则使用首字图标并可选颜色
- **应用名称校验**：自动处理非法字符、Windows 保留名与长度限制，避免生成无法使用的文件
- **URL 规范化**：自动补全 `https://`，保留端口与路径，拒绝 `javascript:`、`data:`、`file:` 以及带账号密码的链接
- **源码随包携带**：点击页面顶部「下载完整源码」可离线保存当前版本的源码 ZIP，也可点「复制 HTML」把生成器复制到剪贴板
- **响应式界面**：桌面与窄屏均可用，右侧实时预览所见即所得

---

## 快速开始

### 方式一：直接使用单文件生成器

1. 下载 [LightDesk.html](https://github.com/Zeray-World/LightDesk/releases/latest/download/LightDesk.html)（或使用仓库根目录的 `LightDesk.html`）
2. 双击用**新版 Edge 或 Chrome** 打开
3. 输入可信网站的常用入口，按需填写应用名称、上传图标、选择运行方式与标题栏样式
4. 点击「生成并下载 ZIP」，把压缩包**完整解压**到可写的短路径
5. 双击解压出的同名 `.exe` 启动

> 备用用法：点击页面顶部「复制 HTML」得到完整源码，或把 `LightDesk.txt` 的内容复制进记事本，选择 UTF-8 编码并保存类型选「所有文件」，另存为 `LightDesk.html`。

### 方式二：从发布版获取

在 [Releases](https://github.com/Zeray-World/LightDesk/releases) 下载 `LightDesk.html`，同样双击用 Edge / Chrome 打开即可。

---

## 生成的桌面应用

每次生成会得到一个以应用名称命名的文件夹，结构如下：

```
我的书房/
├─ 我的书房.exe              # Windows 启动器（六种尺寸图标已写入 PE 资源）
├─ App/
│  ├─ site.txt              # 入口网址
│  ├─ window.ini            # 运行方式与窗口设置（UTF-16 带 BOM）
│  ├─ WebView2Loader.dll    # 仅 WebView2 模式
│  └─ Notices.txt           # 仅 WebView2 模式，WebView2 SDK 许可声明
└─ Data/                    # 仅 WebView2 模式，登录状态与缓存目录
```

系统浏览器模式只生成 EXE、`App/site.txt` 与 `App/window.ini` 三个文件，无需 WebView2。

> 请完整解压到可写的本地文件夹，不要直接在压缩包里双击运行。生成的应用没有代码签名，Windows 可能弹出确认提示；网站访问通常需要联网。

---

## 两种运行方式

| | WebView2 | 系统浏览器 |
|---|---|---|
| 运行环境 | 系统自带 Microsoft Edge WebView2 Runtime | Windows 默认浏览器 |
| 登录与缓存 | 独立 `Data` 目录，首次使用需重新登录 | 跟随默认浏览器个人资料 |
| 窗口外观 | 支持原生 / 自定义标题栏 / 无缝模式 | 标题栏和任务栏图标由浏览器管理 |
| 独立窗口 | 固定独立窗口 | 默认浏览器为 Edge、Chrome、Brave 或 Vivaldi 时优先 `--app` 独立窗口；其他可能以标签页打开 |
| 兼容性 | 部分网站限制内嵌式登录 | 与日常浏览器一致 |

注意事项：

- 使用过的 `Data` 目录请不要分享给他人；不同账号请解压到不同目录。
- `App/site.txt` 存储入口网址，请勿使用含登录令牌的链接。
- WebView2 运行时缺失时，启动器会弹窗提示并可打开微软官方下载页。

---

## WebView2 标题栏

保持全部选项未选中时使用 Windows 原生标题栏。自定义时按 Windows 缩放比例显示，网页预览仅展示外观，不加载网站。

- **无缝**：隐藏整个标题栏，其他两个选项互斥禁用。网页铺满整个窗口，四边没有白边。按住顶部 24 像素区域拖动即可移动窗口（原地轻点不移动则照常点击网页按钮）；按住 **Alt + 鼠标左键** 可在任意位置拖动；按住四边或四角最外侧 4 像素可缩放窗口。窗口有焦点时按 **F10** 可临时显示或收起带按钮的控制条，按 **Alt + F4** 关闭。
- **颜色和标题**：设置背景色和标题文字。文字留空则显示应用名称；前景色根据背景明暗自动切换。使用自定义文字时标题栏不会显示网址，登录前请核实目标网站。
- **自定义高度**：可单独使用，也可配合颜色和标题。默认 36 像素，可从 24 调至 72 像素。只调整高度时，标题显示应用名和域名。

---

## 图标与常见问题

**支持哪些图标格式？**

PNG、JPG、WebP、BMP 和 ICO（支持内嵌 PNG 的 ICO 兜底解码），文件不超过 8 MB，宽高不超过 8192 像素。上传后会等比缩放、透明补边，生成 16 / 24 / 32 / 48 / 64 / 128 像素六种 EXE 图标。

**图标上传失败会怎样？**

页面会报错并禁止生成，需要换一张图或点「移除」后改用默认首字图标，避免误出默认图标。

**覆盖同名旧应用后图标没变？**

多为 Windows 资源管理器图标缓存所致，可以换一个应用名称重新生成，或手动刷新图标缓存。

**为什么生成的 EXE 打开后提示缺少 WebView2？**

WebView2 模式需要系统安装 Microsoft Edge WebView2 Runtime（Win11 与新版 Win10 通常自带）。也可以重新生成并选择「系统浏览器」模式。

**网站登录状态保存在哪里？**

WebView2 模式保存在应用目录的 `Data` 文件夹；系统浏览器模式保存在实际使用的浏览器个人资料中。

**生成器会把我的网址传到哪里吗？**

不会。网址、图片处理和 ZIP 打包全部在浏览器本地完成，生成器不访问目标网站，也不上传任何数据。下载的源码 ZIP 同样不包含你填写的网址或上传的图标。

---

## 在 Windows 构建

编译出的 EXE 同样只运行在 Windows 10/11 x64 上，但源码也可以在 Windows 本机直接构建（推荐 Python 3.12）。需要安装 Python 3.12 和 Windows 10 SDK。

- **最简单（不依赖 Git Bash）**：在项目目录运行 `py -3.12 一键构建.py`。脚本用纯 Python 自动安装 Zig 工具链、下载并校验 WebView2 SDK、调用系统官方 `rc.exe` 编译资源并打包，全程不修改 `compile.sh`。
- **使用 Git Bash**：先按 Linux 小节安装好 `build/tools` 与 `build/sdk` 后，执行 `PYTHON="C:/路径/python.exe" sh compile.sh`（通过 `PYTHON` 指定 Python 解释器，默认仍为 `python3`）。`compile.sh` 已兼容 Windows：自动禁用 MSYS 对 `/fo` 参数的盘符路径转换、优先使用 Windows SDK 的 `rc.exe` 替代会在 Windows 崩溃的 `zig rc`（resinator），并用 `#include_next <eventtoken.h>` 避免 `EventToken.h` 大小写自包含。在 Linux 下仍沿用原有的 `zig rc` 构建流程。

产物为 `build/LightDesk.html` 与同内容的 `build/LightDesk.txt`。前端模板在 `template.html`，打包逻辑在 `maker.js`，Windows 宿主源码在 `window.cpp`、`frame.h` 与 `modes.h`。构建过程中将 WebView2 SDK 随附的 `LICENSE.txt` 和 `NOTICE.txt` 放入 WebView2 应用包的 `App/Notices.txt`。

注意：Zig 每次链接的 PE 头含当前编译时间戳，因此重编译后 HTML 哈希会变化；内嵌的源码 ZIP 时间戳固定，内容可复现。

---

## 在 Linux 构建

使用 Python 3、curl、unzip 和系统 Chromium。使用 Zig 随附的 MinGW 工具链交叉编译 x64 程序。

```sh
mkdir -p build
python3 -m pip install --target build/tools ziglang==0.13.0 pefile==2024.8.26
curl -fLsS https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.3537.50/microsoft.web.webview2.1.0.3537.50.nupkg -o build/sdk.zip
echo '5ea526bbd728adda0da4d31219267e96460494a427e4894c4e09d9f320f4b9aa  build/sdk.zip' | sha256sum -c -
unzip -qo build/sdk.zip -d build/sdk
sh compile.sh
```

---

## 项目结构

```
LightDesk.html      单文件生成器（可直接用 Edge / Chrome 打开）
template.html       前端页面模板与样式
maker.js            网址校验、图标处理、ZIP 打包与 EXE 图标注入
window.cpp          Windows 启动器宿主（WebView2 / 系统浏览器分流）
frame.h            自定义标题栏绘制、拖动与缩放
modes.h             读取 window.ini、打开默认浏览器
app.rc              资源脚本
app.manifest        应用清单（DPI 感知、权限）
makeicon.py         生成内置默认图标占位
pack.py             把启动器、图标、脚本打包进最终 HTML
compile.sh          Linux / Git Bash 构建脚本
一键构建.py          Windows 纯 Python 一键构建脚本
test.py             基于 Playwright 的自动化测试
screenshots/        README 界面截图
```

### 测试

安装 Python Playwright 后运行 `PYTHONPATH=build/tools python3 test.py`。测试用无网络连接的 Chromium，通过 Playwright 拦截请求并传入本机 HTML，检查剪贴板副本、错误处理、下载、解压、两种模式的 ZIP 内容、预览高度、互斥逻辑、Windows PE 文件和透明图标。Windows 真机还需核对窗口显示、重复启动、网站登录及会话保留、任务栏固定。

---

## 说明

- 本项目仅供个人学习与日常使用；生成的目标网站由你自行选择，请遵守对应网站的服务条款。
- 生成的应用没有代码签名，系统安全提示属于正常现象。
- 本项目为第三方工具，与 Microsoft、Google 及任何被生成应用的目标网站无关；相关名称归其所有者。
- 仓库里没有任何账号、令牌或密钥信息。

## 许可

本项目以 [MIT License](LICENSE) 开源。

生成的 WebView2 模式应用包含 Microsoft WebView2 SDK 的 `WebView2Loader.dll`，其许可声明随应用放在 `App/Notices.txt` 中。

如果这个小工具帮到了你，欢迎点个 Star ⭐ 支持一下～
