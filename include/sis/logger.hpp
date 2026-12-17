#pragma once

#include <string>

namespace sis::logger {

// Opens the log file (append mode). If it cannot be opened, logging is skipped
// and the application keeps working.
void init(const std::string& path);

void info(const std::string& message);
void error(const std::string& message);

}  // namespace sis::logger
