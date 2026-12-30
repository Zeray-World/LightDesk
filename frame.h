#pragma once
#include <windowsx.h>

// The normal frame belongs to Windows. The other two choices use a resizable
// popup with a client-area title bar. The WebView starts below that bar.
static bool reveal = false;
static int hover = -1, pressed = -1;
static constexpr UINT toggleMessage = WM_APP + 17;
static int scale(HWND hwnd, int value) {
    return MulDiv(value, GetDpiForWindow(hwnd), 96);
}
static int barHeight(HWND hwnd) {
    if (options.frame == Frame::System || (options.frame == Frame::Hidden && !reveal)) return 0;
    return scale(hwnd, options.height);
}
static int buttonAt(HWND hwnd, POINT p) {
    RECT r;
    GetClientRect(hwnd, &r);
    if (p.y < 0 || p.y >= barHeight(hwnd) || p.x < 0 || p.x >= r.right) return -1;
    int slot = (r.right - p.x - 1) / scale(hwnd, 44);
    return slot < 3 ? slot : -1;
}
static void redrawBar(HWND hwnd) {
    RECT r;
    GetClientRect(hwnd, &r);
    r.bottom = barHeight(hwnd);
    InvalidateRect(hwnd, &r, FALSE);
}
static void fill(HDC dc, RECT r, COLORREF color) {
    SetDCBrushColor(dc, color);
    FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
}
static void paintBar(HWND hwnd, HDC dc) {
    RECT r;
    GetClientRect(hwnd, &r);
    r.bottom = barHeight(hwnd);
    if (!r.bottom) return;
    COLORREF bg = options.fill;
    int luma = GetRValue(bg)*299 + GetGValue(bg)*587 + GetBValue(bg)*114;
    bool light = luma >= 150000;
    COLORREF fg = light ? RGB(24,32,47) : RGB(255,255,255);
    fill(dc, r, bg);
    int icon = scale(hwnd,16), gap = scale(hwnd,10), bw = scale(hwnd,44);
    DrawIconEx(dc, gap, (r.bottom-icon)/2, (HICON)GetClassLongPtrW(hwnd,GCLP_HICONSM),
        icon, icon, 0, nullptr, DI_NORMAL);
    WCHAR label[640];
    if (options.caption[0]) StringCchCopyW(label, 640, options.caption);
    else GetWindowTextW(hwnd, label, 640);
    HFONT font = CreateFontW(-scale(hwnd,13),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    HGDIOBJ oldFont = SelectObject(dc,font);
    SetTextColor(dc,fg);
    SetBkMode(dc,TRANSPARENT);
    RECT textRect = {gap*2+icon,0,r.right-bw*3-gap,r.bottom};
    DrawTextW(dc,label,-1,&textRect,DT_NOPREFIX|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    SelectObject(dc,oldFont);
    DeleteObject(font);
    HGDIOBJ oldPen = SelectObject(dc,GetStockObject(DC_PEN));
    HGDIOBJ oldBrush = SelectObject(dc,GetStockObject(NULL_BRUSH));
    for (int i=0;i<3;i++) {
        RECT cell = {r.right-bw*(i+1),0,r.right-bw*i,r.bottom};
        bool hot = i == hover;
        if (hot) fill(dc,cell,!i ? RGB(204,40,52) : (light ? RGB(211,220,234) : RGB(78,93,119)));
        SetDCPenColor(dc,hot && !i ? RGB(255,255,255) : fg);
        int x = cell.left + bw/2, y = r.bottom/2, d = scale(hwnd,5);
        if (!i) {
            MoveToEx(dc,x-d,y-d,nullptr); LineTo(dc,x+d+1,y+d+1);
            MoveToEx(dc,x+d,y-d,nullptr); LineTo(dc,x-d-1,y+d+1);
        } else if (i == 1) {
            int shift = IsZoomed(hwnd) ? scale(hwnd,3) : 0;
            if (shift) {
                MoveToEx(dc,x-d+shift,y-d+shift,nullptr);
                LineTo(dc,x-d+shift,y-d); LineTo(dc,x+d,y-d);
                LineTo(dc,x+d,y+d-shift); LineTo(dc,x+d-shift,y+d-shift);
            }
            Rectangle(dc,x-d,y-d+shift,x+d+1-shift,y+d+1);
        } else {
            MoveToEx(dc,x-d,y,nullptr); LineTo(dc,x+d+1,y);
        }
    }
    SelectObject(dc,oldBrush);
    SelectObject(dc,oldPen);
}

// F10 temporarily restores controls for moving and closing a seamless window.
// Post to the window queue so WebView2 can finish dispatching its synchronous event.
struct KeyHandler : Handler<ICoreWebView2AcceleratorKeyPressedEventHandler, &IID_ICoreWebView2AcceleratorKeyPressedEventHandler> {
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2Controller*, ICoreWebView2AcceleratorKeyPressedEventArgs* a) override {
        UINT key=0;
        COREWEBVIEW2_KEY_EVENT_KIND kind;
        COREWEBVIEW2_PHYSICAL_KEY_STATUS status={};
        if (options.frame == Frame::Hidden && SUCCEEDED(a->get_VirtualKey(&key)) && key==VK_F10
            && !(GetKeyState(VK_SHIFT)&0x8000) && !(GetKeyState(VK_CONTROL)&0x8000) && !(GetKeyState(VK_MENU)&0x8000)) {
            a->put_Handled(TRUE);
            if (SUCCEEDED(a->get_KeyEventKind(&kind)) &&
                (kind==COREWEBVIEW2_KEY_EVENT_KIND_KEY_DOWN || kind==COREWEBVIEW2_KEY_EVENT_KIND_SYSTEM_KEY_DOWN) &&
                SUCCEEDED(a->get_PhysicalKeyStatus(&status)) && !status.WasKeyDown)
                PostMessageW(window,toggleMessage,0,0);
        }
        return S_OK;
    }
};

static bool frameEvent(HWND hwnd, UINT msg, WPARAM w, LPARAM l, LRESULT &result) {
    switch (msg) {
    case WM_GETMINMAXINFO: {
        auto bounds = (MINMAXINFO*)l;
        bounds->ptMinTrackSize = {scale(hwnd,280),scale(hwnd,180)};
        MONITORINFO mi = {};
        mi.cbSize = sizeof(mi);
        if (GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&mi)) {
            bounds->ptMaxPosition = {mi.rcWork.left-mi.rcMonitor.left,mi.rcWork.top-mi.rcMonitor.top};
            bounds->ptMaxSize = {mi.rcWork.right-mi.rcWork.left,mi.rcWork.bottom-mi.rcWork.top};
        }
        return true;
    }
    case WM_NCCALCSIZE:
        // Leave a slim resize area in the client rect; the view occupies the rest.
        return true;
    case WM_NCHITTEST: {
        POINT p={GET_X_LPARAM(l),GET_Y_LPARAM(l)};
        ScreenToClient(hwnd,&p);
        RECT r; GetClientRect(hwnd,&r);
        const int edge=IsZoomed(hwnd)?0:scale(hwnd,4);
        bool left=p.x<edge, right=p.x>=r.right-edge, top=p.y<edge, bottom=p.y>=r.bottom-edge;
        if (top) result=left?HTTOPLEFT:right?HTTOPRIGHT:HTTOP;
        else if (bottom) result=left?HTBOTTOMLEFT:right?HTBOTTOMRIGHT:HTBOTTOM;
        else if (left || right) result=left?HTLEFT:HTRIGHT;
        else result=(p.y<barHeight(hwnd) && buttonAt(hwnd,p)<0)?HTCAPTION:HTCLIENT;
        return true;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(hwnd,&ps);
        paintBar(hwnd,dc);
        EndPaint(hwnd,&ps);
        return true;
    }
    case WM_MOUSEMOVE: {
        int b=buttonAt(hwnd,{GET_X_LPARAM(l),GET_Y_LPARAM(l)});
        if (b!=hover) {
            hover=b; redrawBar(hwnd);
            TRACKMOUSEEVENT t = {sizeof(t),TME_LEAVE,hwnd,0};
            TrackMouseEvent(&t);
        }
        return true;
    }
    case WM_MOUSELEAVE: hover=-1; redrawBar(hwnd); return true;
    case WM_LBUTTONDOWN:
        pressed=buttonAt(hwnd,{GET_X_LPARAM(l),GET_Y_LPARAM(l)});
        if (pressed>=0) SetCapture(hwnd);
        return true;
    case WM_CAPTURECHANGED: pressed=-1; return true;
    case WM_LBUTTONUP: {
        int b=buttonAt(hwnd,{GET_X_LPARAM(l),GET_Y_LPARAM(l)});
        bool fire = pressed>=0 && pressed==b;
        if (GetCapture()==hwnd) ReleaseCapture();
        if (fire) PostMessageW(hwnd, WM_SYSCOMMAND, b==0?SC_CLOSE:b==2?SC_MINIMIZE:IsZoomed(hwnd)?SC_RESTORE:SC_MAXIMIZE,0);
        return true;
    }
    case WM_NCLBUTTONDBLCLK:
        if (w==HTCAPTION) { ShowWindow(hwnd,IsZoomed(hwnd)?SW_RESTORE:SW_MAXIMIZE); return true; }
        break;
    }
    return false;
}

// Seamless window drag/resize combining ultra-light hook notifications with UI-timer motion.
// Hook never calls SetWindowPos, SendInput, or GetAsyncKeyState(VK_LBUTTON): it only records
// coordinates, toggles a flag, and posts start/stop messages to the main window. A 16ms timer
// on the main window moves/sizes via SetWindowPos while flag is active and stops ONLY when
// the hook reports WM_LBUTTONUP (which is reliably delivered). A clean tap emits one synthetic
// hardware click from the main window message context (tagged with clickMagic to avoid reentry).
static HHOOK mouseHook = nullptr;
static bool dragActive = false;
static bool dragTimerOn = false;
static bool dragHasMoved = false;
static bool dragIsEdge = false;
static UINT dragHit = HTCAPTION;
static POINT anchorCur = {}, pendingCur = {}, liveCur = {};
static RECT anchorWin = {}, pendingWin = {};
static UINT_PTR dragTimerId = 202611;
static constexpr UINT startTimerMsg = WM_APP + 23;
static constexpr UINT stopTimerMsg = WM_APP + 24;
static constexpr ULONG_PTR clickMagic = (ULONG_PTR)0x4C444345ULL; // 'LDCE'

static void injectClickMainWindow() {
    INPUT inputs[2] = {};
    inputs[0].type = INPUT_MOUSE;
    inputs[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    inputs[0].mi.dwExtraInfo = clickMagic;
    inputs[1].type = INPUT_MOUSE;
    inputs[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    inputs[1].mi.dwExtraInfo = clickMagic;
    SendInput(2, inputs, sizeof(INPUT));
}

static bool ownWindowAt(POINT screenPt) {
    if (!window || !IsWindow(window) || !IsWindowVisible(window) || IsIconic(window)) return false;
    HWND under = WindowFromPoint(screenPt);
    return under && GetAncestor(under, GA_ROOT) == window;
}

static UINT resizeHitAt(POINT cp, int cw, int ch, HWND hwnd) {
    if (IsZoomed(hwnd)) return 0;
    const int edge = scale(hwnd, 4);
    bool left = cp.x < edge, right = cp.x >= cw - edge;
    bool top = cp.y < edge, bottom = cp.y >= ch - edge;
    if (top) return left ? HTTOPLEFT : right ? HTTOPRIGHT : HTTOP;
    if (bottom) return left ? HTBOTTOMLEFT : right ? HTBOTTOMRIGHT : HTBOTTOM;
    if (left) return HTLEFT;
    if (right) return HTRIGHT;
    return 0;
}

// Called from main window WM_TIMER (wParam == dragTimerId)
static void dragTimerTickMain() {
    if (!dragActive || !window || !IsWindow(window)) {
        if (dragTimerOn && window && IsWindow(window)) KillTimer(window, dragTimerId);
        dragTimerOn = false;
        return;
    }
    POINT cur; GetCursorPos(&cur);
    int dx = (int)cur.x - (int)anchorCur.x, dy = (int)cur.y - (int)anchorCur.y;
    if (!dragHasMoved) {
        int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        if (ax >= 5 || ay >= 5) dragHasMoved = true;
    }
    if (dragHasMoved) {
        int l = anchorWin.left, t = anchorWin.top, r = anchorWin.right, b = anchorWin.bottom;
        if (dragHit == HTCAPTION) {
            l = anchorWin.left + dx; t = anchorWin.top + dy;
            SetWindowPos(window, nullptr, l, t, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        } else {
            int minW = scale(window, 280), minH = scale(window, 180);
            if (dragHit == HTLEFT || dragHit == HTTOPLEFT || dragHit == HTBOTTOMLEFT) {
                l = anchorWin.left + dx;
                if (r - l < minW) l = r - minW;
            } else if (dragHit == HTRIGHT || dragHit == HTTOPRIGHT || dragHit == HTBOTTOMRIGHT) {
                r = anchorWin.right + dx;
                if (r - l < minW) r = l + minW;
            }
            if (dragHit == HTTOP || dragHit == HTTOPLEFT || dragHit == HTTOPRIGHT) {
                t = anchorWin.top + dy;
                if (b - t < minH) t = b - minH;
            } else if (dragHit == HTBOTTOM || dragHit == HTBOTTOMLEFT || dragHit == HTBOTTOMRIGHT) {
                b = anchorWin.bottom + dy;
                if (b - t < minH) b = t + minH;
            }
            SetWindowPos(window, nullptr, l, t, r - l, b - t, SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }
}

// Called from main window on startTimerMsg
static void startDragTimerMain() {
    if (!window || !IsWindow(window)) { dragTimerOn = false; dragActive = false; return; }
    anchorCur = pendingCur;
    anchorWin = pendingWin;
    dragHasMoved = dragIsEdge;
    if (SetTimer(window, dragTimerId, 16, nullptr)) dragTimerOn = true;
    else { dragTimerOn = false; dragActive = false; }
}

// Called from main window on stopTimerMsg or reset
static void stopDragTimerMain(bool allowClickEmit) {
    bool emit = allowClickEmit && !dragHasMoved && !dragIsEdge && !IsIconic(window);
    if (dragTimerOn && window && IsWindow(window)) KillTimer(window, dragTimerId);
    dragTimerOn = false;
    dragActive = false;
    dragHasMoved = false;
    if (emit && window && IsWindow(window)) injectClickMainWindow();
}

static void resetSeamlessDrag() {
    stopDragTimerMain(false);
}

static LRESULT CALLBACK lowMouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && window && options.frame == Frame::Hidden) {
        MSLLHOOKSTRUCT* info = reinterpret_cast<MSLLHOOKSTRUCT*>(lParam);
        if (info->dwExtraInfo == clickMagic)
            return CallNextHookEx(mouseHook, nCode, wParam, lParam);

        POINT pt = info->pt;
        if (wParam == WM_LBUTTONUP && (dragActive || dragTimerOn)) {
            dragActive = false;
            PostMessageW(window, stopTimerMsg, 0, 0);
            return 1; // swallow release so page never sees half-click; tap click emitted on main thread
        }
        if (wParam == WM_LBUTTONDOWN && (dragActive || dragTimerOn)) {
            return 1; // ignore extra presses while drag already active
        }
        if (wParam == WM_LBUTTONDOWN) {
            if (ownWindowAt(pt)) {
                RECT wr; GetWindowRect(window, &wr);
                POINT cp{pt.x - wr.left, pt.y - wr.top};
                int cw = wr.right - wr.left, ch = wr.bottom - wr.top;
                UINT rHit = resizeHitAt(cp, cw, ch, window);
                UINT useHit = 0;
                bool isEdge = false;
                if (rHit) { useHit = rHit; isEdge = true; }
                else if (!reveal) {
                    bool altDown = ((GetKeyState(VK_MENU) | GetAsyncKeyState(VK_MENU)) & 0x8000) != 0;
                    if (altDown || (cp.y >= 0 && cp.y < scale(window, 24))) useHit = HTCAPTION;
                }
                if (useHit) {
                    pendingCur = pt;
                    pendingWin = wr;
                    dragHit = useHit;
                    dragIsEdge = isEdge;
                    dragActive = true; // active immediately; timer posts start for motion loop
                    PostMessageW(window, startTimerMsg, 0, 0);
                    return 1; // swallow press: page never starts OLE drag or capture
                }
            }
        }
    }
    return CallNextHookEx(mouseHook, nCode, wParam, lParam);
}

static void installFrameMouseHook() {
    if (!mouseHook)
        mouseHook = SetWindowsHookExW(WH_MOUSE_LL, lowMouseProc, GetModuleHandleW(nullptr), 0);
}

static void uninstallFrameMouseHook() {
    stopDragTimerMain(false);
    if (mouseHook) {
        UnhookWindowsHookEx(mouseHook);
        mouseHook = nullptr;
    }
}
