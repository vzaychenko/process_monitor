#pragma once

#include <windows.h>

#include <string>

namespace ErrorUtil
{

// Always returns the error text in English (US) for given error code.
std::wstring
GetLastErrorStringEnglish(DWORD errorCode = GetLastError());

}  // namespace ErrorUtil