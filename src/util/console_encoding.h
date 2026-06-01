#pragma once

#include <string>
#include <string_view>

namespace poker {

void init_console_encoding();
void write_stdout_text(std::string_view text);

}  // namespace poker
