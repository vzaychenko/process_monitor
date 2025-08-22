#include "AppWindow.hpp"

#include <gdiplus.h>

#include <filesystem>

#include "Logger.hpp"
#include "ErrorUtil.hpp"
#include "Resource.h"

AppWindow::AppWindow()
    : m_hInstance(nullptr)
    , m_hwnd(nullptr)
    , m_hwndList(nullptr)
    , m_hwndBtnKill(nullptr)
    , m_pendingMemorySample(0.0)
{
}

AppWindow::~AppWindow()
{
    // Ensure threads are stopped
    StopThreads();
}

HWND
AppWindow::GetHwnd() const
{
    return m_hwnd;
}

bool
AppWindow::Create(HINSTANCE hInstance, int nCmdShow)
{
    m_hInstance = hInstance;

    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icc.dwICC  = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    const wchar_t* className = L"ProcessMonitorMainWindowClass";

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(WNDCLASSEXW);
    wc.style         = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc   = &AppWindow::WndProc;
    wc.cbClsExtra    = 0;
    wc.cbWndExtra    = sizeof(LONG_PTR);
    wc.hInstance     = m_hInstance;
    wc.hIcon         = LoadIconW(m_hInstance, reinterpret_cast<LPCWSTR>(IDI_MAIN_ICON));
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszMenuName  = nullptr;
    wc.lpszClassName = className;
    wc.hIconSm       = nullptr;

    if (RegisterClassExW(&wc) == 0)
    {
        Logger::Instance().Error(L"RegisterClassExW failed: " + ErrorUtil::GetLastErrorStringEnglish());
        return false;
    }

    wchar_t title[128];
    LoadStringW(m_hInstance, IDS_APP_TITLE, title, 128);

    m_hwnd = CreateWindowExW(
        WS_EX_OVERLAPPEDWINDOW,
        className,
        title,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1100,
        700,
        nullptr,
        nullptr,
        m_hInstance,
        this);

    if (m_hwnd == nullptr)
    {
        Logger::Instance().Error(L"CreateWindowExW failed: " + ErrorUtil::GetLastErrorStringEnglish());
        return false;
    }

    ShowWindow(m_hwnd, nCmdShow);
    UpdateWindow(m_hwnd);

    return true;
}

LRESULT CALLBACK
AppWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_NCCREATE)
    {
        CREATESTRUCTW* cs   = reinterpret_cast<CREATESTRUCTW*>(lParam);
        AppWindow*     self = static_cast<AppWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    if (AppWindow* self = reinterpret_cast<AppWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA)); self != nullptr)
    {
        self->m_hwnd = hwnd;
        return self->HandleMessage(msg, wParam, lParam);
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT
AppWindow::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            if (!OnCreate())
                return -1;

            return 0;
        }

        case WM_SIZE:
        {
            OnSize(LOWORD(lParam), HIWORD(lParam));
            return 0;
        }

        case WM_COMMAND:
        {
            OnCommand(LOWORD(wParam));
            return 0;
        }

        case WM_CONTEXTMENU:
        {
            OnContextMenu(reinterpret_cast<HWND>(wParam), LOWORD(lParam), HIWORD(lParam));
            return 0;
        }

        case WM_APP_UPDATE_PROCESS:
        {
            OnUpdateProcess();
            return 0;
        }

        case WM_APP_UPDATE_MEMORY:
        {
            OnUpdateMemory();
            return 0;
        }

        case WM_DESTROY:
        {
            OnDestroy();
            PostQuitMessage(0);

            return 0;
        }

        case WM_NOTIFY:
            return OnNotify(reinterpret_cast<LPNMHDR>(lParam));

        default:
            return DefWindowProcW(m_hwnd, msg, wParam, lParam);
    }
}

LRESULT
AppWindow::OnNotify(LPNMHDR hdr)
{
    if (hdr == nullptr)
        return 0;

    if (hdr->hwndFrom == m_hwndList && hdr->code == LVN_GETDISPINFOW)
    {
        const NMLVDISPINFOW* di  = reinterpret_cast<NMLVDISPINFOW*>(hdr);
        const int            i   = di->item.iItem;
        const int            sub = di->item.iSubItem;

        if ((di->item.mask & LVIF_TEXT) != 0)
        {
            if (i >= 0 && i < static_cast<int>(m_currentData.size()))
            {
                std::wstring text;
                const auto& [Pid, Name, Path, WorkingSetBytes, ThreadCount, StartTime] =
                    m_currentData[static_cast<size_t>(i)];

                switch (sub)
                {
                    case COL_PID:
                    {
                        text = std::to_wstring(Pid);
                        break;
                    }

                    case COL_NAME:
                        text = Name;
                        break;

                    case COL_PATH:
                        text = Path;
                        break;

                    case COL_MEMORY:
                        text = FormatBytesMB(WorkingSetBytes);
                        break;

                    case COL_THREADS:
                    {
                        text = std::to_wstring(ThreadCount);
                        break;
                    }

                    case COL_STARTTIME:
                        text = StartTime;
                        break;

                    default:
                        text.clear();
                        break;
                }

                if (di->item.pszText != nullptr && di->item.cchTextMax > 0)
                {
                    wcsncpy_s(di->item.pszText, static_cast<size_t>(di->item.cchTextMax), text.c_str(), _TRUNCATE);
                }
            }
            else
            {
                if (di->item.pszText != nullptr && di->item.cchTextMax > 0)
                {
                    di->item.pszText[0] = L'\0';
                }
            }
        }

        return 0;
    }

    return 0;
}

bool
AppWindow::OnCreate()
{
    // Logger init
    wchar_t     modulePath[MAX_PATH];
    const DWORD n = GetModuleFileNameW(nullptr, modulePath, MAX_PATH);

    const std::filesystem::path exePath =
        (n > 0) ? std::filesystem::path(modulePath) : std::filesystem::current_path() / L"ProcessMonitor.exe";

    const std::filesystem::path logPath = exePath.parent_path() / L"process-monitor.log";

    Logger::Instance().Initialize(logPath);
    Logger::Instance().EnableDebug(true);
    Logger::Instance().Info(L"Main window created.");

    CreateChildControls(m_hwnd);
    StartThreads();

    return true;
}

void
AppWindow::OnSize(int width, int height)
{
    constexpr int buttonHeight = 32;
    constexpr int buttonWidth  = 140;
    constexpr int margin       = 8;
    constexpr int graphHeight  = 140;

    if (m_hwndBtnKill != nullptr)
    {
        SetWindowPos(m_hwndBtnKill, nullptr, margin, margin, buttonWidth, buttonHeight, SWP_NOZORDER);
    }

    constexpr int listTop    = margin + buttonHeight + margin;
    int           listHeight = height - listTop - graphHeight - margin * 2;
    if (listHeight < 100)
        listHeight = 100;

    if (m_hwndList != nullptr)
    {
        SetWindowPos(m_hwndList, nullptr, margin, listTop, width - margin * 2, listHeight, SWP_NOZORDER);
    }

    if (m_graph.GetHwnd() != nullptr)
    {
        SetWindowPos(
            m_graph.GetHwnd(),
            nullptr,
            margin,
            listTop + listHeight + margin,
            width - margin * 2,
            graphHeight,
            SWP_NOZORDER);
    }
}

void
AppWindow::OnDestroy()
{
    Logger::Instance().Info(L"Main window is being destroyed.");
    StopThreads();
}

void
AppWindow::OnContextMenu(HWND hwndFrom, int x, int y)
{
    if (m_hwndList == nullptr)
        return;

    // Show context menu only for the list view
    if (hwndFrom != m_hwndList)
    {
        // If right-click on empty area, still show
        const POINT pt{x, y};
        if (HWND hit = ChildWindowFromPoint(m_hwnd, pt); hit != m_hwndList)
        {
            return;
        }
    }

    const HMENU hMenu = LoadMenuW(m_hInstance, MAKEINTRESOURCEW(IDR_CONTEXTMENU));
    if (hMenu == nullptr)
    {
        Logger::Instance().Error(L"LoadMenuW failed: " + ErrorUtil::GetLastErrorStringEnglish());
        return;
    }

    const HMENU hPopup = GetSubMenu(hMenu, 0);
    if (hPopup == nullptr)
    {
        DestroyMenu(hMenu);
        return;
    }

    SetForegroundWindow(m_hwnd);
    TrackPopupMenu(hPopup, TPM_RIGHTBUTTON, x, y, 0, m_hwnd, nullptr);
    DestroyMenu(hMenu);
}

void
AppWindow::OnCommand(WORD id)
{
    switch (id)
    {
        case IDC_BTN_END:
        case IDM_END_PROCESS:
        {
            if (!TerminateSelectedProcess())
            {
                wchar_t msg[128];
                LoadStringW(m_hInstance, IDS_MSG_KILL_FAIL, msg, 128);
                MessageBoxW(m_hwnd, msg, L"Process Monitor", MB_ICONERROR | MB_OK);
            }
            return;
        }

        case IDM_REFRESH_NOW:
        {
            RefreshNow();
            return;
        }

        default:
            return;
    }
}

void
AppWindow::OnUpdateProcess()
{
    std::vector<ProcessInfo> data;

    {
        std::lock_guard lock(m_dataMutex);
        data = m_pendingData;
    }

    UpdateVirtualListData(data);
}

void
AppWindow::OnUpdateMemory()
{
    // The sample is already calculated in the memory thread;
    // Here we simply ask the graph to repaint (data is stored inside the control).
    m_graph.Invalidate();
}

void
AppWindow::StartThreads()
{
    // Process update thread
    m_procThread = std::jthread(
        [this](const std::stop_token& st)
        {
            Logger::Instance().Info(L"Process thread started.");

            while (!st.stop_requested())
            {
                unsigned long long totalWS = 0ULL;

                {
                    std::vector<ProcessInfo> snapshot = EnumerateProcesses(&totalWS);
                    std::lock_guard          lock(m_dataMutex);
                    m_pendingData = std::move(snapshot);
                }

                PostMessageW(m_hwnd, WM_APP_UPDATE_PROCESS, 0, 0);
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
            Logger::Instance().Info(L"Process thread stopped.");
        });

    // Memory graph update thread
    m_memThread = std::jthread(
        [this](const std::stop_token& st)
        {
            Logger::Instance().Info(L"Memory thread started.");

            while (!st.stop_requested())
            {
                unsigned long long       workingSetTotalBytes = 0ULL;
                std::vector<ProcessInfo> snapshot             = EnumerateProcesses(&workingSetTotalBytes);

                MEMORYSTATUSEX msx{};
                msx.dwLength = sizeof(MEMORYSTATUSEX);
                double ratio = 0.0;
                if (GlobalMemoryStatusEx(&msx) && msx.ullTotalPhys > 0ULL)
                {
                    ratio = static_cast<double>(workingSetTotalBytes) / static_cast<double>(msx.ullTotalPhys);
                    if (ratio < 0.0)
                        ratio = 0.0;

                    if (ratio > 1.0)
                        ratio = 1.0;
                }
                else
                {
                    Logger::Instance().Warn(L"GlobalMemoryStatusEx failed: " + ErrorUtil::GetLastErrorStringEnglish());
                }

                m_graph.AddSample(ratio, workingSetTotalBytes, msx.ullTotalPhys);

                PostMessageW(m_hwnd, WM_APP_UPDATE_MEMORY, 0, 0);
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }

            Logger::Instance().Info(L"Memory thread stopped.");
        });
}

void
AppWindow::StopThreads()
{
    if (m_procThread.joinable())
        m_procThread.request_stop();

    if (m_memThread.joinable())
        m_memThread.request_stop();
}

void
AppWindow::CreateChildControls(HWND hwndParent)
{
    // Button
    wchar_t btnText[128];
    LoadStringW(m_hInstance, IDS_BTN_END, btnText, 128);

    m_hwndBtnKill = CreateWindowExW(
        0,
        L"BUTTON",
        btnText,
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0,
        0,
        0,
        0,
        hwndParent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BTN_END)),
        m_hInstance,
        nullptr);

    // ListView
    m_hwndList = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        WC_LISTVIEWW,
        L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS | LVS_OWNERDATA | WS_TABSTOP,
        0,
        0,
        0,
        0,
        hwndParent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_MAIN_LISTVIEW)),
        m_hInstance,
        nullptr);

    // Extended styles to reduce flicker
    ListView_SetExtendedListViewStyleEx(
        m_hwndList,
        LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES,
        LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES);

    SetupListViewColumns(m_hwndList);

    // Memory graph
    RECT rc{};
    GetClientRect(hwndParent, &rc);
    m_graph.Create(hwndParent, IDC_MEMGRAPH, 0, 0, rc.right - rc.left, 140, m_hInstance);
}

void
AppWindow::SetupListViewColumns(HWND hwndList)
{
    // Columns: PID, Name, Path, Memory, Threads, Start time
    LVCOLUMNW col{};
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

    col.pszText  = const_cast<LPWSTR>(L"PID");
    col.cx       = 80;
    col.iSubItem = COL_PID;
    ListView_InsertColumn(hwndList, COL_PID, &col);

    col.pszText  = const_cast<LPWSTR>(L"Process name");
    col.cx       = 200;
    col.iSubItem = COL_NAME;
    ListView_InsertColumn(hwndList, COL_NAME, &col);

    col.pszText  = const_cast<LPWSTR>(L"Executable path");
    col.cx       = 360;
    col.iSubItem = COL_PATH;
    ListView_InsertColumn(hwndList, COL_PATH, &col);

    col.pszText  = const_cast<LPWSTR>(L"Memory (Working Set)");
    col.cx       = 150;
    col.iSubItem = COL_MEMORY;
    ListView_InsertColumn(hwndList, COL_MEMORY, &col);

    col.pszText  = const_cast<LPWSTR>(L"Threads");
    col.cx       = 90;
    col.iSubItem = COL_THREADS;
    ListView_InsertColumn(hwndList, COL_THREADS, &col);

    col.pszText  = const_cast<LPWSTR>(L"Start time");
    col.cx       = 160;
    col.iSubItem = COL_STARTTIME;
    ListView_InsertColumn(hwndList, COL_STARTTIME, &col);
}

void
AppWindow::RefreshNow()
{
    Logger::Instance().Info(L"Manual refresh requested.");

    // Total Working Set across all processes; must be visible below.
    unsigned long long workingSetTotalBytes = 0ULL;

    // Take a fresh process snapshot and get sum of Working Set.
    {
        const std::vector<ProcessInfo> data = EnumerateProcesses(&workingSetTotalBytes);
        std::lock_guard                lock(m_dataMutex);
        m_pendingData = data;
    }

    PostMessageW(m_hwnd, WM_APP_UPDATE_PROCESS, 0, 0);

    // Also push one memory sample immediately for the graph.
    MEMORYSTATUSEX msx{};
    msx.dwLength = sizeof(MEMORYSTATUSEX);
    if (GlobalMemoryStatusEx(&msx) && msx.ullTotalPhys > 0ULL)
    {
        double ratio = static_cast<double>(workingSetTotalBytes) / static_cast<double>(msx.ullTotalPhys);
        if (ratio < 0.0)
            ratio = 0.0;

        if (ratio > 1.0)
            ratio = 1.0;

        // Pass both absolute values to the graph so it can print "Used / Total".
        m_graph.AddSample(ratio, workingSetTotalBytes, msx.ullTotalPhys);
        PostMessageW(m_hwnd, WM_APP_UPDATE_MEMORY, 0, 0);
    }
    else
    {
        Logger::Instance().Warn(
            L"GlobalMemoryStatusEx failed in RefreshNow: " + ErrorUtil::GetLastErrorStringEnglish());
    }
}

bool
AppWindow::TerminateSelectedProcess()
{
    DWORD pid = 0;
    if (!GetSelectedPid(&pid))
    {
        wchar_t msg[160];
        LoadStringW(m_hInstance, IDS_MSG_SELECT_FIRST, msg, 160);
        MessageBoxW(m_hwnd, msg, L"Process Monitor", MB_ICONINFORMATION | MB_OK);

        return false;
    }

    wchar_t confirm[256];
    LoadStringW(m_hInstance, IDS_MSG_CONFIRM_KILL, confirm, 256);
    if (MessageBoxW(m_hwnd, confirm, L"Process Monitor", MB_ICONWARNING | MB_OKCANCEL) != IDOK)
    {
        Logger::Instance().Info(L"Terminate canceled by user for PID " + std::to_wstring(pid));
        return true;  // not an error
    }

    Logger::Instance().Info(L"Terminate requested for PID " + std::to_wstring(pid));

    const HANDLE hProc = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
    if (hProc == nullptr)
    {
        Logger::Instance().Error(
            L"OpenProcess(PROCESS_TERMINATE) failed for PID " + std::to_wstring(pid) + L": " +
            ErrorUtil::GetLastErrorStringEnglish());

        return false;
    }

    if (BOOL ok = TerminateProcess(hProc, static_cast<UINT>(1)); !ok)
    {
        Logger::Instance().Error(
            L"TerminateProcess failed for PID " + std::to_wstring(pid) + L": " +
            ErrorUtil::GetLastErrorStringEnglish());

        CloseHandle(hProc);
        return false;
    }

    CloseHandle(hProc);

    static wchar_t        msgOk[160];
    static std::once_flag onceFlag;
    std::call_once(
        onceFlag,
        [this]()
        {
            LoadStringW(m_hInstance, IDS_MSG_KILL_OK, msgOk, 160);
        });

    MessageBoxW(m_hwnd, msgOk, L"Process Monitor", MB_OK | MB_ICONINFORMATION);
    Logger::Instance().Info(L"TerminateProcess success for PID " + std::to_wstring(pid));

    return true;
}

bool
AppWindow::GetSelectedPid(DWORD* pidOut)
{
    int sel = ListView_GetNextItem(m_hwndList, -1, LVNI_SELECTED);
    if (sel < 0)
        return false;

    if (sel >= 0 && sel < static_cast<int>(m_currentData.size()))
    {
        *pidOut = m_currentData[static_cast<size_t>(sel)].Pid;
        return true;
    }

    return false;
}

std::wstring
AppWindow::FormatBytesMB(unsigned long long bytes)
{
    const double mb = static_cast<double>(bytes) / (1024.0 * 1024.0);
    return std::format(L"{:.1f} MB", mb);
}

void
AppWindow::UpdateVirtualListData(const std::vector<ProcessInfo>& data)
{
    // Сохраняем выделение по PID (а не по индексу)
    DWORD selectedPid = 0;
    if (int selIndex = ListView_GetNextItem(m_hwndList, -1, LVNI_SELECTED);
        selIndex >= 0 && selIndex < static_cast<int>(m_currentData.size()))
    {
        selectedPid = m_currentData[static_cast<size_t>(selIndex)].Pid;
    }

    // Обновляем модель
    m_currentData = data;

    // Меняем число элементов БЕЗ инвалидации всей таблицы и БЕЗ скролла
    ListView_SetItemCountEx(
        m_hwndList,
        static_cast<int>(m_currentData.size()),
        LVSICF_NOINVALIDATEALL | LVSICF_NOSCROLL);

    // Восстанавливаем выделение по PID (не вызываем EnsureVisible — это бы проскроллило)
    if (selectedPid != 0)
    {
        int newSel = -1;
        for (size_t i = 0; i < m_currentData.size(); ++i)
        {
            if (m_currentData[i].Pid == selectedPid)
            {
                newSel = static_cast<int>(i);
                break;
            }
        }

        if (newSel >= 0)
        {
            LVITEMW it{};
            it.stateMask = LVIS_SELECTED;  // Фокус умышленно не трогаем, чтобы не провоцировать скролл
            it.state     = LVIS_SELECTED;
            ListView_SetItemState(m_hwndList, newSel, it.state, it.stateMask);
        }
    }

    // Перерисуем только видимый диапазон — быстро и без мерцания
    int top = ListView_GetTopIndex(m_hwndList);
    if (top < 0)
        top = 0;

    int per = ListView_GetCountPerPage(m_hwndList);
    if (per < 1)
        per = 1;

    int last = top + per;
    if (last > static_cast<int>(m_currentData.size()))
    {
        last = static_cast<int>(m_currentData.size());
    }

    if (last > top)
    {
        ListView_RedrawItems(m_hwndList, top, last - 1);
    }
}