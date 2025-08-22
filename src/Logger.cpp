#include "Logger.hpp"

Logger::Logger()
    : m_debugEnabled(false)
{
}

Logger&
Logger::Instance()
{
    static Logger instance;
    return instance;
}

void
Logger::Initialize(const std::filesystem::path& logPath)
{
    std::lock_guard guard(m_mutex);

    m_path = logPath;
    if (m_file.is_open())
    {
        m_file.flush();
        m_file.close();
    }

    m_file.open(m_path, std::ios::out | std::ios::app);
    if (m_file.is_open())
    {
        m_file.imbue(std::locale(""));
        m_file << L"================= Application started =================\n";
        m_file.flush();
    }
}

void
Logger::EnableDebug(bool enabled)
{
    std::lock_guard guard(m_mutex);
    m_debugEnabled = enabled;
}

void
Logger::WriteLineLocked(const wchar_t* level, const std::wstring& message)
{
    if (!m_file.is_open())
        return;

    const auto        now = std::chrono::system_clock::now();
    const std::time_t t   = std::chrono::system_clock::to_time_t(now);
    std::tm           tmbuf{};

    localtime_s(&tmbuf, &t);

    m_file << L'[' << std::put_time(&tmbuf, L"%Y-%m-%d %H:%M:%S") << L"] " << level << L": " << message << L'\n';
    m_file.flush();
}

void
Logger::Info(const std::wstring& message)
{
    std::lock_guard guard(m_mutex);
    WriteLineLocked(L"INFO", message);
}

void
Logger::Warn(const std::wstring& message)
{
    std::lock_guard guard(m_mutex);
    WriteLineLocked(L"WARN", message);
}

void
Logger::Error(const std::wstring& message)
{
    std::lock_guard guard(m_mutex);
    WriteLineLocked(L"ERROR", message);
}

void
Logger::Debug(const std::wstring& message)
{
    std::lock_guard guard(m_mutex);

    if (m_debugEnabled)
        WriteLineLocked(L"DEBUG", message);
}