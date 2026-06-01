#include "util/console_encoding.h"

#include <iostream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace poker {
namespace {

#ifdef _WIN32
std::string utf8_to_console_cp(std::string_view utf8) {
    if (utf8.empty()) {
        return {};
    }

    const int wide_len =
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (wide_len <= 0) {
        return std::string(utf8);
    }

    std::wstring wide(static_cast<size_t>(wide_len), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), static_cast<int>(utf8.size()), wide.data(),
                        wide_len);

    const UINT console_cp = GetConsoleOutputCP();
    const int out_len = WideCharToMultiByte(console_cp, 0, wide.data(), wide_len, nullptr, 0, nullptr, nullptr);
    if (out_len <= 0) {
        return std::string(utf8);
    }

    std::string out(static_cast<size_t>(out_len), '\0');
    WideCharToMultiByte(console_cp, 0, wide.data(), wide_len, out.data(), out_len, nullptr, nullptr);
    return out;
}
#endif

}  // namespace

void init_console_encoding() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
}

void write_stdout_text(std::string_view text) {
#ifdef _WIN32
    if (GetConsoleOutputCP() == 65001) {
        std::cout << text;
        return;
    }
    std::cout << utf8_to_console_cp(text);
#else
    std::cout << text;
#endif
}

}  // namespace poker
