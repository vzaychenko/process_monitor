#include "MemoryGraph.hpp"

#include <algorithm>
#include <format>
#include <string>
#include <vector>

namespace
{

constexpr wchar_t MEMGRAPH_CLASS_NAME[] = L"MemoryGraphControlClass";

// Helper: adaptive size formatting (B, KB, MB, GB)
std::wstring
FormatBytesAdaptive(unsigned long long bytes)
{
    constexpr double kb = 1024.0;
    constexpr double mb = 1024.0 * 1024.0;
    constexpr double gb = 1024.0 * 1024.0 * 1024.0;

    if (bytes < static_cast<unsigned long long>(kb))
    {
        return std::format(L"{} B", bytes);
    }

    if (bytes < static_cast<unsigned long long>(mb))
    {
        double v = static_cast<double>(bytes) / kb;
        return std::format(L"{:.1f} KB", v);
    }

    if (bytes < static_cast<unsigned long long>(gb))
    {
        double v = static_cast<double>(bytes) / mb;
        return std::format(L"{:.1f} MB", v);
    }

    double v = static_cast<double>(bytes) / gb;
    return std::format(L"{:.1f} GB", v);
}

}  // namespace

MemoryGraph::MemoryGraph()
    : m_hwnd(nullptr)
    , m_controlId(0)
    , m_lastUsedBytes(0ULL)
    , m_lastTotalBytes(0ULL)
{
}

ATOM
MemoryGraph::RegisterClassOnce(HINSTANCE hInstance)
{
    static ATOM           atom;
    static std::once_flag onceFlag;

    std::call_once(
        onceFlag,
        [hInstance]()
        {
            WNDCLASSEXW wc{};
            wc.cbSize        = sizeof(WNDCLASSEXW);
            wc.style         = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
            wc.lpfnWndProc   = &MemoryGraph::WndProc;
            wc.cbClsExtra    = 0;
            wc.cbWndExtra    = sizeof(LONG_PTR);
            wc.hInstance     = hInstance;
            wc.hIcon         = nullptr;
            wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
            wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
            wc.lpszMenuName  = nullptr;
            wc.lpszClassName = MEMGRAPH_CLASS_NAME;
            wc.hIconSm       = nullptr;

            atom = RegisterClassExW(&wc);
        });

    return atom;
}

bool
MemoryGraph::Create(HWND parent, int controlId, int x, int y, int width, int height, HINSTANCE hInstance)
{
    if (RegisterClassOnce(hInstance) == 0)
    {
        return false;
    }

    m_controlId = controlId;
    m_hwnd      = CreateWindowExW(
        WS_EX_NOPARENTNOTIFY,
        MEMGRAPH_CLASS_NAME,
        L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
        x,
        y,
        width,
        height,
        parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(m_controlId)),
        hInstance,
        this);

    return m_hwnd != nullptr;
}

HWND
MemoryGraph::GetHwnd() const
{
    return m_hwnd;
}

void
MemoryGraph::AddSample(double ratio, unsigned long long usedBytes, unsigned long long totalBytes)
{
    if (ratio < 0.0)
        ratio = 0.0;

    if (ratio > 1.0)
        ratio = 1.0;

    std::lock_guard lock(m_mutex);

    m_samples.push_back(ratio);
    while (m_samples.size() > 60)
    {
        m_samples.pop_front();
    }

    m_lastUsedBytes  = usedBytes;
    m_lastTotalBytes = totalBytes;
}

void
MemoryGraph::Invalidate() const
{
    if (m_hwnd != nullptr)
        InvalidateRect(m_hwnd, nullptr, FALSE);
}

LRESULT CALLBACK
MemoryGraph::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_NCCREATE)
    {
        const CREATESTRUCTW* cs   = reinterpret_cast<CREATESTRUCTW*>(lParam);
        MemoryGraph*         self = static_cast<MemoryGraph*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    MemoryGraph* self = reinterpret_cast<MemoryGraph*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg)
    {
        case WM_ERASEBKGND:
            // Prevent background erase to reduce flickering.
            return 1;

        case WM_PAINT:
        {
            if (self != nullptr)
                self->OnPaint(hwnd);

            return 0;
        }

        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

void
MemoryGraph::OnPaint(HWND hwnd)
{
    PAINTSTRUCT ps{};
    const HDC   hdc = BeginPaint(hwnd, &ps);
    if (hdc == nullptr)
        return;

    RECT rc{};
    GetClientRect(hwnd, &rc);
    const int width  = rc.right - rc.left;
    const int height = rc.bottom - rc.top;
    if (width <= 2 || height <= 2)
    {
        EndPaint(hwnd, &ps);
        return;
    }

    // GDI+ double buffer
    Gdiplus::Graphics g(hdc);
    Gdiplus::Bitmap   buffer(width, height, &g);
    Gdiplus::Graphics gb(&buffer);

    gb.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    gb.Clear(Gdiplus::Color(255, 255, 255, 255));

    // Border
    const Gdiplus::Pen borderPen(Gdiplus::Color(255, 200, 200, 200), 1.0f);
    gb.DrawRectangle(&borderPen, 0, 0, width - 1, height - 1);

    // Copy samples and last absolute values
    std::vector<double> samples;
    unsigned long long  usedBytes;
    unsigned long long  totalBytes;
    {
        std::lock_guard lock(m_mutex);

        samples.assign(m_samples.begin(), m_samples.end());
        usedBytes  = m_lastUsedBytes;
        totalBytes = m_lastTotalBytes;
    }

    // Grid (25%, 50%, 75%)
    const Gdiplus::Pen gridPen(Gdiplus::Color(255, 230, 230, 230), 1.0f);
    for (int i = 1; i <= 3; ++i)
    {
        int y = static_cast<int>(height - 1 - (height - 2) * (i / 4.0));
        gb.DrawLine(&gridPen, 1, y, width - 2, y);
    }

    // Polyline
    if (!samples.empty())
    {
        const size_t n = samples.size();

        std::vector<Gdiplus::PointF> pts;
        pts.reserve(n);
        for (size_t i = 0; i < n; ++i)
        {
            float x = 1 + (width - 2) * i / static_cast<float>(std::max<size_t>(n - 1, 1));
            float y = static_cast<float>(height - 1 - (height - 2) * samples[i]);
            pts.emplace_back(std::move(Gdiplus::PointF(x, y)));
        }

        const Gdiplus::Pen linePen(Gdiplus::Color(255, 60, 120, 200), 2.0f);
        gb.DrawLines(&linePen, pts.data(), static_cast<INT>(pts.size()));
    }

    // Title (percentage + absolute used and total)
    const double last    = samples.empty() ? 0.0 : samples.back();
    int          percent = static_cast<int>(last * 100.0 + 0.5);

    std::wstring       usedStr  = FormatBytesAdaptive(usedBytes);
    std::wstring       totalStr = FormatBytesAdaptive(totalBytes);
    const std::wstring label =
        std::format(L"RAM usage by processes: {}% of total — Used: {} / Total: {}", percent, usedStr, totalStr);

    const Gdiplus::Font       font(L"Segoe UI", 10.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    const Gdiplus::SolidBrush brush(Gdiplus::Color(255, 32, 32, 32));

    // Slightly taller to fit longer text comfortably
    Gdiplus::RectF layout(6.0f, 6.0f, static_cast<Gdiplus::REAL>(width - 12), 24.0f);
    gb.DrawString(label.c_str(), -1, &font, layout, nullptr, &brush);

    g.DrawImage(&buffer, 0, 0);
    EndPaint(hwnd, &ps);
}