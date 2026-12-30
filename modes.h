#pragma once

// Unicode INI written by the offline generator. Absence means a v1 WebView2 app.
enum class Frame { System, Hidden, Custom };
struct Settings {
    bool browser = false;
    Frame frame = Frame::System;
    int height = 36;
    COLORREF fill = RGB(243,246,250);
    WCHAR caption[162] = {};
};
static Settings options;

static void readOptions() {
    WCHAR config[MAX_PATH], mode[24], color[12];
    PathCombineW(config, folder, L"App\\window.ini");
    GetPrivateProfileStringW(L"window", L"engine", L"webview2", mode, 24, config);
    options.browser = !lstrcmpiW(mode, L"browser");
    if (options.browser) return;
    GetPrivateProfileStringW(L"window", L"frame", L"system", mode, 24, config);
    if (!lstrcmpiW(mode, L"hidden")) options.frame = Frame::Hidden;
    if (lstrcmpiW(mode, L"custom")) return;
    options.frame = Frame::Custom;
    int height = GetPrivateProfileIntW(L"window", L"height", 36, config);
    if (height >= 24 && height <= 72) options.height = height;
    GetPrivateProfileStringW(L"window", L"caption", L"", options.caption, 162, config);
    GetPrivateProfileStringW(L"window", L"color", L"F3F6FA", color, 12, config);
    WCHAR* end;
    unsigned long c = wcstoul(color, &end, 16);
    if (end-color == 6 && !*end) options.fill = RGB(c>>16, (c>>8)&255, c&255);
}

static int openBrowser() {
    // Use the default handler for this protocol. Pass only a validated URL, never a shell command.
    WCHAR exe[1024] = {};
    DWORD capacity = ARRAYSIZE(exe);
    PCWSTR protocol = !StrCmpNIW(address, L"https:", 6) ? L"https" : L"http";
    if (SUCCEEDED(AssocQueryStringW(ASSOCF_IS_PROTOCOL, ASSOCSTR_EXECUTABLE, protocol,
            L"open", exe, &capacity)) && !PathIsRelativeW(exe) && !PathIsUNCW(exe)) {
        PCWSTR binary = PathFindFileNameW(exe);
        if (!lstrcmpiW(binary, L"msedge.exe") || !lstrcmpiW(binary, L"chrome.exe") ||
            !lstrcmpiW(binary, L"brave.exe") || !lstrcmpiW(binary, L"vivaldi.exe")) {
            WCHAR command[9300];
            STARTUPINFOW startup = {};
            startup.cb = sizeof(startup);
            PROCESS_INFORMATION process = {};
            if (SUCCEEDED(StringCchPrintfW(command, ARRAYSIZE(command), L"\"%ls\" \"--app=%ls\"", exe, address))
                && CreateProcessW(exe, command, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
                CloseHandle(process.hThread);
                CloseHandle(process.hProcess);
                return 0;
            }
        }
    }
    if ((INT_PTR)ShellExecuteW(nullptr, L"open", address, nullptr, nullptr, SW_SHOWNORMAL) > 32) return 0;
    MessageBoxW(nullptr, L"未能打开网站，请检查 Windows 默认浏览器设置。", title, MB_ICONERROR);
    return 1;
}
