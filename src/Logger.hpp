#pragma once

#include <string>
#include <fstream>
#include <mutex>
#include <filesystem>

class Logger
{
public:
    Logger(const Logger&) = delete;

    Logger&
    operator=(const Logger&) = delete;

    static Logger&
    Instance();

    void
    Initialize(const std::filesystem::path& logPath);

    void
    EnableDebug(bool enabled);

    void
    Info(const std::wstring& message);

    void
    Warn(const std::wstring& message);

    void
    Error(const std::wstring& message);

    void
    Debug(const std::wstring& message);

private:
    Logger();

    void
    WriteLineLocked(const wchar_t* level, const std::wstring& message);

    std::wofstream        m_file;
    std::mutex            m_mutex;
    bool                  m_debugEnabled;
    std::filesystem::path m_path;
};