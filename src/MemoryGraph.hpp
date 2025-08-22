#pragma once

#include <windows.h>
#include <gdiplus.h>

#include <deque>
#include <mutex>

class MemoryGraph
{
public:
    MemoryGraph();

    bool
    Create(HWND parent, int controlId, int x, int y, int width, int height, HINSTANCE hInstance);

    HWND
    GetHwnd() const;

    // Push new sample: ratio in [0..1], absolute used and total bytes; keeps last 60 ratios.
    void
    AddSample(double ratio, unsigned long long usedBytes, unsigned long long totalBytes);

    // Repaint
    void
    Invalidate() const;

private:
    static LRESULT CALLBACK
    WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    static ATOM
    RegisterClassOnce(HINSTANCE hInstance);

    void
    OnPaint(HWND hwnd);

    HWND               m_hwnd;
    int                m_controlId;
    std::deque<double> m_samples;
    std::mutex         m_mutex;
    unsigned long long m_lastUsedBytes;
    unsigned long long m_lastTotalBytes;
};