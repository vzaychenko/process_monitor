#pragma once

#include <windows.h>
#include <commctrl.h>

#include <string>
#include <vector>
#include <mutex>
#include <thread>
#include <atomic>

#include "ProcessEnumerator.hpp"
#include "MemoryGraph.hpp"

class AppWindow final
{
public:
    AppWindow();
    ~AppWindow();

    bool
    Create(HINSTANCE hInstance, int nCmdShow);

    HWND
    GetHwnd() const;

private:
    static LRESULT CALLBACK
    WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    LRESULT
    HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    bool
    OnCreate();

    void
    OnSize(int width, int height);

    void
    OnDestroy();

    void
    OnContextMenu(HWND hwndFrom, int x, int y);

    void
    OnCommand(WORD id);

    void
    OnUpdateProcess();

    void
    OnUpdateMemory();

    void
    StartThreads();

    void
    StopThreads();

    void
    CreateChildControls(HWND hwndParent);

    void
    SetupListViewColumns(HWND hwndList);

    void
    RefreshNow();  // one-shot refresh requested by user

    void
    UpdateVirtualListData(const std::vector<ProcessInfo>& data);

    LRESULT
    OnNotify(LPNMHDR hdr);

    bool
    TerminateSelectedProcess();

    bool
    GetSelectedPid(DWORD* pidOut);

    // Helpers
    static std::wstring
    FormatBytesMB(unsigned long long bytes);

    HINSTANCE                m_hInstance;
    HWND                     m_hwnd;
    HWND                     m_hwndList;
    HWND                     m_hwndBtnKill;
    MemoryGraph              m_graph;
    std::jthread             m_procThread;
    std::jthread             m_memThread;
    std::mutex               m_dataMutex;
    std::vector<ProcessInfo> m_pendingData;  // written by thread, read by UI
    std::vector<ProcessInfo> m_currentData;  // UI snapshot
    std::atomic<double>      m_pendingMemorySample;
};