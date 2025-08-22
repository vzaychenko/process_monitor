#pragma once

#include <windows.h>

#include <string>
#include <vector>

struct ProcessInfo
{
    DWORD              Pid;
    std::wstring       Name;
    std::wstring       Path;
    unsigned long long WorkingSetBytes;
    DWORD              ThreadCount;
    std::wstring       StartTime;  // formatted local time
};

std::vector<ProcessInfo>
EnumerateProcesses(unsigned long long* totalWorkingSetBytes);