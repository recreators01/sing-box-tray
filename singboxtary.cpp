#define WINVER 0x0605 //为了使用dpi感知
// 右键菜单 ID
#define ID_TRAY_REBOOT  2001
#define ID_TRAY_EXIT    2002
#include <windows.h>
#include <wininet.h>
#include "resources.h"

NOTIFYICONDATA nid = {0}; // 描述托盘图标的结构体

bool is_proxy = true; //是否代理


PROCESS_INFORMATION g_pi = { 0 }; //子进程信息

UINT WM_TASKBARCREATED = RegisterWindowMessage("TaskbarCreated"); //注册获取消息 ID ,任务栏创建

void StartSingBox() {

    STARTUPINFOA si = {0};  //新进程的主窗口特性
    si.cb = sizeof(si);

    CreateProcess(
        NULL,           
        (LPSTR)"sing-box run",       
        NULL,
        NULL,
        FALSE,
        CREATE_NO_WINDOW, //不要为新进程启动一个窗口
        NULL,
        NULL,
        &si,
        &g_pi
    );
}


void StopSingBox() {
    TerminateProcess(g_pi.hProcess, 0);

    // 关闭句柄并清理状态
    CloseHandle(g_pi.hProcess);
    CloseHandle(g_pi.hThread);
    g_pi.hProcess = NULL;
    g_pi.hThread = NULL;
}

void SetSystemProxy() {
    HKEY hKey;
    //打开注册表
    if (RegOpenKeyEx(HKEY_CURRENT_USER,
        "Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings",
        0, KEY_SET_VALUE, &hKey) != ERROR_SUCCESS)
        return;

    DWORD val = is_proxy ? 1 : 0;
    //设置注册表
    RegSetValueEx(hKey, "ProxyEnable", 0, REG_DWORD, (BYTE*)&val, sizeof(val));
    //关闭注册表
    RegCloseKey(hKey);

    // 刷新系统代理设置
    InternetSetOption(NULL, INTERNET_OPTION_SETTINGS_CHANGED, NULL, 0);
    InternetSetOption(NULL, INTERNET_OPTION_REFRESH, NULL, 0);

}


LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_USER + 1: // 托盘消息
            switch (lParam) {
                case WM_LBUTTONUP: // 左键点击
                    is_proxy = !is_proxy;
                    SetSystemProxy();
                    nid.hIcon = is_proxy ? LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_START))
                                         : LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_STOP));
                    Shell_NotifyIcon(NIM_MODIFY, &nid);
                    break;
                case WM_RBUTTONUP: // 右键点击
                {
                    POINT pt;
                    GetCursorPos(&pt);      // 获取鼠标位置
                    // 弹出菜单
    			    HMENU hMenu = CreatePopupMenu();
                    AppendMenu(hMenu, MF_STRING, ID_TRAY_REBOOT, "Reboot");
                    AppendMenu(hMenu, MF_STRING, ID_TRAY_EXIT, "Exit");
                    // 设置前台窗口，否则菜单可能显示在后台
                    SetForegroundWindow(hwnd);
                    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
                    DestroyMenu(hMenu);
                    
                    break;
                }
            }
            break;
        case WM_COMMAND: // 菜单命令
            switch (LOWORD(wParam)) {
                case ID_TRAY_REBOOT:
                
                    StopSingBox();
                    StartSingBox();
                    
                    break;
                case ID_TRAY_EXIT:
                    PostMessage(hwnd, WM_CLOSE, 0, 0); // 退出程序
                    break;
            }
            break;
        case WM_DESTROY:
            is_proxy = false;
            SetSystemProxy();
        	 StopSingBox();
            Shell_NotifyIcon(NIM_DELETE, &nid); // 删除托盘
            PostQuitMessage(0);
            break;
        default:
            // 判断是否是 Explorer 重启消息
            if (msg == WM_TASKBARCREATED) {
                Shell_NotifyIcon(NIM_ADD, &nid);
            }        
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}




int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
    //hdpi
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    // 创建一个隐形窗口类
    const char CLASS_NAME[] = "HiddenWindowClass";

    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc; // 窗口过程
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;

    RegisterClass(&wc);

    // 创建一个不可见窗口
    HWND hwnd = CreateWindowEx(
        0,                              // 扩展样式
        CLASS_NAME,                     // 窗口类名
        "Hidden Window",                // 窗口名
        0,                              // 窗口样式（0表示不可见）
        0, 0, 0, 0,                     // 窗口大小（0x0）
        nullptr, nullptr, hInstance, nullptr);

    if (!hwnd) {
        return 0;
    }

    StartSingBox();   
    SetSystemProxy(); 
    
    //添加托盘
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = hwnd;                  // 消息接收窗口
    nid.uID = 1;                       // 图标 ID
    nid.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE; // 显示图标、提示文本、消息回调
    nid.uCallbackMessage = WM_USER + 1; // 托盘点击消息
    nid.hIcon = LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_START)); // 启动图标
    strcpy_s(nid.szTip, "sing-box-tray");       // 鼠标悬浮提示
    Shell_NotifyIcon(NIM_ADD, &nid); // 添加托盘图标



    // 消息循环
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
