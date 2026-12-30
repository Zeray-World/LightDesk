#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
static int smaller(int a, int b) { return a < b ? a : b; }
#include <winhttp.h>
#include <shlwapi.h>
#include <strsafe.h>
#include <WebView2.h>

// The STA and these handler objects live for the entire single-window process.
static HWND window;
static ICoreWebView2Controller* controller;
static ICoreWebView2* view;
static WCHAR title[MAX_PATH], address[8193], folder[MAX_PATH];

#include "modes.h"

template<class T, const IID* id> struct Handler : T {
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (!IsEqualIID(iid, IID_IUnknown) && !IsEqualIID(iid, *id)) return E_NOINTERFACE;
        *out = static_cast<T*>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
};

#include "frame.h"

static bool location(PCWSTR url, bool display) {
    URL_COMPONENTS parts = {};
    parts.dwStructSize = sizeof(parts);
    parts.dwHostNameLength = parts.dwUserNameLength = parts.dwPasswordLength = (DWORD)-1;
    if (!url || !WinHttpCrackUrl(url, 0, 0, &parts) || !parts.dwHostNameLength ||
        parts.dwHostNameLength > 255 || parts.dwUserNameLength || parts.dwPasswordLength ||
        (parts.nScheme != INTERNET_SCHEME_HTTPS && parts.nScheme != INTERNET_SCHEME_HTTP)) return false;
    if (display) {
        WCHAR bar[640], host[256];
        StringCchCopyNW(host, 256, parts.lpszHostName, parts.dwHostNameLength);
        StringCchPrintfW(bar, 640, L"%ls   —   %ls%ls", options.caption[0] ? options.caption : title,
            parts.nScheme == INTERNET_SCHEME_HTTP ? L"http://" : L"", host);
        SetWindowTextW(window, bar);
        if (options.frame != Frame::System) redrawBar(window);
    }
    return true;
}

static void resize() {
    RECT area;
    if (!controller || !window || !GetClientRect(window, &area) || IsIconic(window)) return;
    if (options.frame == Frame::Custom) {
        int edge = IsZoomed(window) ? 0 : scale(window,4);
        InflateRect(&area,-edge,-edge);
        if (barHeight(window)) area.top = barHeight(window);
        redrawBar(window);
    } else if (options.frame == Frame::Hidden) {
        // Seamless mode fills the full width and bottom (and full height when collapsed),
        // leaving no visible window-background border around the page.
        if (barHeight(window)) area.top = barHeight(window);
        redrawBar(window);
    }
    controller->put_Bounds(area);
}

static HRESULT problem(HRESULT code) {
    if (!window) return S_OK;
    WCHAR message[480];
    StringCchPrintfW(message, 480,
        L"无法启动网页窗口（0x%08lX）。\n\n请完整解压到可写的本地文件夹，确认已安装 Microsoft Edge WebView2 运行时。\n\n要打开微软官方下载页吗？", (DWORD)code);
    if (MessageBoxW(window, message, title, MB_YESNO | MB_ICONERROR) == IDYES)
        ShellExecuteW(nullptr, L"open", L"https://developer.microsoft.com/microsoft-edge/webview2/", nullptr, nullptr, SW_SHOWNORMAL);
    if (window) PostMessageW(window, WM_CLOSE, 0, 0);
    return S_OK;
}

struct Source : Handler<ICoreWebView2SourceChangedEventHandler, &IID_ICoreWebView2SourceChangedEventHandler> {
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender, ICoreWebView2SourceChangedEventArgs*) override {
        PWSTR url = nullptr;
        if (window && SUCCEEDED(sender->get_Source(&url))) {
            if (!location(url, true)) SetWindowTextW(window, title);
            CoTaskMemFree(url);
        }
        return S_OK;
    }
};
struct Navigation : Handler<ICoreWebView2NavigationStartingEventHandler, &IID_ICoreWebView2NavigationStartingEventHandler> {
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs* args) override {
        PWSTR url = nullptr;
        if (FAILED(args->get_Uri(&url)) || !location(url, false)) args->put_Cancel(TRUE);
        CoTaskMemFree(url);
        return S_OK;
    }
};
struct Ready : Handler<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, &IID_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler> {
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT hr, ICoreWebView2Controller* result) override {
        if (!window) return S_OK;
        if (FAILED(hr) || !result) return problem(hr);
        controller = result;
        controller->AddRef();
        hr = controller->get_CoreWebView2(&view);
        if (FAILED(hr) || !view) return problem(hr);
        static Source source;
        static Navigation navigation;
        EventRegistrationToken token = {};
        if (FAILED(hr = view->add_NavigationStarting(&navigation, &token)) ||
            FAILED(hr = view->add_SourceChanged(&source, &token))) return problem(hr);
        static KeyHandler keyHandler;
        if (options.frame == Frame::Hidden &&
            FAILED(hr = controller->add_AcceleratorKeyPressed(&keyHandler, &token))) return problem(hr);
        resize();
        controller->put_IsVisible(!IsIconic(window));
        if (FAILED(hr = view->Navigate(address))) return problem(hr);
        if (GetForegroundWindow() == window)
            controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        return S_OK;
    }
};
struct Environment : Handler<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, &IID_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler> {
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT hr, ICoreWebView2Environment* env) override {
        if (!window) return S_OK;
        if (FAILED(hr) || !env) return problem(hr);
        static Ready ready;
        hr = env->CreateCoreWebView2Controller(window, &ready);
        return FAILED(hr) ? problem(hr) : S_OK;
    }
};

static LRESULT CALLBACK events(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    if (options.frame != Frame::System) {
        LRESULT result=0;
        if (frameEvent(hwnd,msg,w,l,result)) return result;
    }
    switch (msg) {
    case toggleMessage:
        resetSeamlessDrag();
        reveal=!reveal;
        resize();
        InvalidateRect(hwnd,nullptr,TRUE);
        return 0;
    case startTimerMsg:
        if (dragTimerOn) { KillTimer(hwnd, dragTimerId); dragTimerOn = false; }
        startDragTimerMain();
        return 0;
    case stopTimerMsg:
        stopDragTimerMain(true);
        return 0;
    case WM_TIMER:
        if (w == dragTimerId) { dragTimerTickMain(); return 0; }
        break;
    case WM_DPICHANGED: {
        RECT* r = (RECT*)l;
        SetWindowPos(hwnd, nullptr, r->left, r->top, r->right-r->left, r->bottom-r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_SIZE:
        if (w == SIZE_MINIMIZED) resetSeamlessDrag();
        if (controller) {
            controller->put_IsVisible(w != SIZE_MINIMIZED);
            if (w != SIZE_MINIMIZED) resize();
        }
        return 0;
    case WM_MOVE:
        if (controller) controller->NotifyParentWindowPositionChanged();
        break;
    case WM_KILLFOCUS:
        if (dragActive || dragTimerOn) resetSeamlessDrag();
        break;
    case WM_SETFOCUS:
        if (controller) controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        return 0;
    case WM_DESTROY:
        uninstallFrameMouseHook();
        window = nullptr;
        if (controller) { controller->Close(); controller->Release(); controller = nullptr; }
        if (view) { view->Release(); view = nullptr; }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, w, l);
}

static bool readConfig() {
    DWORD n = GetModuleFileNameW(nullptr, folder, MAX_PATH);
    if (!n || n >= MAX_PATH-40) return false;
    StringCchCopyW(title, MAX_PATH, PathFindFileNameW(folder));
    PathRemoveExtensionW(title);
    PathRemoveFileSpecW(folder);
    WCHAR path[MAX_PATH];
    PathCombineW(path, folder, L"App\\site.txt");
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    char bytes[8195];
    DWORD count = 0;
    BOOL ok = ReadFile(f, bytes, sizeof(bytes), &count, nullptr);
    CloseHandle(f);
    if (!ok || !count || count >= sizeof(bytes)) return false;
    while (count && (bytes[count-1] == '\r' || bytes[count-1] == '\n')) --count;
    for (DWORD i=0; i<count; ++i) if ((unsigned char)bytes[i] <= 32) return false;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes, (int)count, address, 8192)) return false;
    if (wcschr(address, L'"') || wcschr(address, L'\\')) return false;
    return location(address, false);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32 | LOAD_LIBRARY_SEARCH_USER_DIRS);
    if (!readConfig()) {
        MessageBoxW(nullptr, L"请将整个 ZIP 解压到较短的本地路径，并确认 App\\site.txt 中有正确的 HTTP 或 HTTPS 地址。", L"轻窗", MB_ICONERROR);
        return 1;
    }
    readOptions();
    if (options.browser) {
        HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        int status = openBrowser();
        if (SUCCEEDED(init)) CoUninitialize();
        return status;
    }
    unsigned long long hash = 14695981039346656037ULL;
    for (PCWSTR p=folder; *p; ++p) hash = (hash ^ (unsigned)towlower(*p)) * 1099511628211ULL;
    WCHAR key[80];
    StringCchPrintfW(key, 80, L"LightDesk.Window.%016I64X", hash);
    HWND previous = FindWindowW(key, nullptr);
    if (previous) {
        if (IsIconic(previous)) ShowWindow(previous, SW_RESTORE);
        SetForegroundWindow(previous);
        return 0;
    }
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 1;
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.hInstance = instance;
    wc.lpszClassName = key;
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(101));
    wc.hIconSm = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(101), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpfnWndProc = events;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    if (!RegisterClassExW(&wc)) return 1;
    RECT work = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int dpi = GetDpiForSystem();
    int width = smaller(MulDiv(1120, dpi, 96), (work.right-work.left)*9/10);
    int height = smaller(MulDiv(760, dpi, 96), (work.bottom-work.top)*9/10);
    DWORD style = options.frame == Frame::System ? WS_OVERLAPPEDWINDOW :
        WS_POPUP | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
    window = CreateWindowExW(WS_EX_APPWINDOW, key, title, style | WS_CLIPCHILDREN,
        (work.left+work.right-width)/2, (work.top+work.bottom-height)/2, width, height, nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    if (options.frame == Frame::Hidden) installFrameMouseHook();
    location(address, true);
    ShowWindow(window, show);
    UpdateWindow(window);

    WCHAR dll[MAX_PATH], data[MAX_PATH];
    PathCombineW(dll, folder, L"App\\WebView2Loader.dll");
    PathCombineW(data, folder, L"Data");
    HMODULE module = LoadLibraryExW(dll, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32 | LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR);
    auto create = module ? reinterpret_cast<decltype(&CreateCoreWebView2EnvironmentWithOptions)>(
        GetProcAddress(module, "CreateCoreWebView2EnvironmentWithOptions")) : nullptr;
    static Environment env;
    HRESULT hr = create ? create(nullptr, data, nullptr, &env) : HRESULT_FROM_WIN32(GetLastError());
    if (FAILED(hr)) problem(hr);
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    CoUninitialize();
    return 0;
}
