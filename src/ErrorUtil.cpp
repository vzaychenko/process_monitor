#include "ErrorUtil.hpp"

#include <format>
#include <memory>

std::wstring
ErrorUtil::GetLastErrorStringEnglish(DWORD errorCode)
{
    constexpr DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
    constexpr DWORD langId = MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US);

    std::unique_ptr<wchar_t[], decltype(&LocalFree)> buffer(nullptr, &LocalFree);

    const DWORD size = FormatMessageW(flags, nullptr, errorCode, langId, reinterpret_cast<LPWSTR>(&buffer), 0, nullptr);

    std::wstring result;
    if (size == 0 || buffer == nullptr)
    {
        result = L"(no message text available)";
    }
    else
    {
        result.assign(buffer.get(), buffer.get() + size);

        // Remove CR/LF characters from the end of the string
        result.erase(
            std::find_if(
                result.rbegin(),
                result.rend(),
                [](wchar_t ch)
                {
                    return ch != L'\r' && ch != L'\n';
                })
                .base(),
            result.end());
    }

    result.append(std::format(L" (code {})", errorCode));
    return result;
}