#include "ProcessEnumerator.hpp"

#include <psapi.h>
#include <tlhelp32.h>

#include <ranges>
#include <algorithm>
#include <sstream>

#include "Logger.hpp"
#include "ErrorUtil.hpp"

namespace
{

std::wstring
FormatTimeLocal(const FILETIME& ftCreation)
{
    FILETIME   localFileTime{};
    SYSTEMTIME stUTC{}, stLocal{};

    // Convert the UTC time to SYSTEMTIME
    if (!FileTimeToSystemTime(&ftCreation, &stUTC))
    {
        return L"";
    }

    // Attempt to convert to the local time using the timezone
    if (!SystemTimeToTzSpecificLocalTime(nullptr, &stUTC, &stLocal))
    {
        // Fallback to FileTimeToLocalFileTime if conversion fails
        if (!FileTimeToLocalFileTime(&ftCreation, &localFileTime) && FileTimeToSystemTime(&localFileTime, &stLocal))
        {
            return L"";
        }
    }

    // Use std::format for modern and safe formatting
    return std::format(
        L"{:04}-{:02}-{:02} {:02}:{:02}:{:02}",
        stLocal.wYear,
        stLocal.wMonth,
        stLocal.wDay,
        stLocal.wHour,
        stLocal.wMinute,
        stLocal.wSecond);
}

std::wstring
FormatMemoryMB(unsigned long long bytes)
{
    // Convert bytes to megabytes
    double mb = static_cast<double>(bytes) / (1024.0 * 1024.0);

    // Use std::format for better string formatting
    return std::format(L"{:.1f} MB", mb);
}

}  // namespace

std::vector<ProcessInfo>
EnumerateProcesses(unsigned long long* totalWorkingSetBytes)
{
    if (totalWorkingSetBytes != nullptr)
    {
        *totalWorkingSetBytes = 0ULL;
    }

    std::vector<ProcessInfo> result;
    HANDLE                   snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
    {
        Logger::Instance().Error(L"CreateToolhelp32Snapshot failed: " + ErrorUtil::GetLastErrorStringEnglish());
        return result;
    }

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(PROCESSENTRY32W);
    if (!Process32FirstW(snapshot, &pe))
    {
        Logger::Instance().Error(L"Process32FirstW failed: " + ErrorUtil::GetLastErrorStringEnglish());
        CloseHandle(snapshot);
        return result;
    }

    do
    {
        ProcessInfo pi{};
        pi.Pid             = pe.th32ProcessID;
        pi.Name            = std::wstring(pe.szExeFile);
        pi.ThreadCount     = pe.cntThreads;
        pi.WorkingSetBytes = 0ULL;
        pi.Path            = L"";
        pi.StartTime       = L"";

        // Try to open the process with minimal rights
        if (HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID); hProc == nullptr)
        {
            // Some system processes cannot be opened; log warning once per process id scope
            std::wstringstream ss;
            ss << L"OpenProcess failed for PID " << static_cast<unsigned long>(pe.th32ProcessID) << L": "
               << ErrorUtil::GetLastErrorStringEnglish();

            Logger::Instance().Warn(ss.str());
        }
        else
        {
            // Path
            wchar_t pathBuf[MAX_PATH];
            DWORD   size = static_cast<DWORD>(sizeof(pathBuf) / sizeof(wchar_t));
            if (QueryFullProcessImageNameW(hProc, 0, pathBuf, &size))
            {
                pi.Path.assign(pathBuf, pathBuf + size);
            }
            else
            {
                Logger::Instance().Warn(
                    L"QueryFullProcessImageNameW failed for PID " + std::to_wstring(pi.Pid) + L": " +
                    ErrorUtil::GetLastErrorStringEnglish());
            }

            // Memory (Working Set)
            PROCESS_MEMORY_COUNTERS_EX pmc{};
            if (GetProcessMemoryInfo(hProc, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc)))
            {
                pi.WorkingSetBytes = static_cast<unsigned long long>(pmc.WorkingSetSize);
            }
            else
            {
                Logger::Instance().Warn(
                    L"GetProcessMemoryInfo failed for PID " + std::to_wstring(pi.Pid) + L": " +
                    ErrorUtil::GetLastErrorStringEnglish());
            }

            // Start time
            FILETIME ftCreate{}, ftExit{}, ftKernel{}, ftUser{};
            if (GetProcessTimes(hProc, &ftCreate, &ftExit, &ftKernel, &ftUser))
            {
                pi.StartTime = FormatTimeLocal(ftCreate);
            }
            else
            {
                Logger::Instance().Warn(
                    L"GetProcessTimes failed for PID " + std::to_wstring(pi.Pid) + L": " +
                    ErrorUtil::GetLastErrorStringEnglish());
            }

            CloseHandle(hProc);
        }

        if (totalWorkingSetBytes != nullptr)
        {
            *totalWorkingSetBytes += pi.WorkingSetBytes;
        }

        result.push_back(pi);
    } while (Process32NextW(snapshot, &pe));

    CloseHandle(snapshot);

    std::ranges::sort(
        result,
        [](const ProcessInfo& a, const ProcessInfo& b)
        {
            return a.Pid < b.Pid;
        });

    return result;
}