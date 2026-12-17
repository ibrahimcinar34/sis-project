#include "sis/logger.hpp"

#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace sis::logger {

namespace {

std::ofstream logFile;

std::string now() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
    gmtime_r(&t, &tm);  // containers usually have no time zone data, so use UTC
    std::ostringstream out;
    out << std::put_time(&tm, "%Y-%m-%d %H:%M:%S UTC");
    return out.str();
}

void write(const std::string& level, const std::string& message) {
    if (logFile.is_open()) {
        logFile << now() << " [" << level << "] " << message << std::endl;
    }
}

}  // namespace

void init(const std::string& path) {
    logFile.open(path, std::ios::app);
}

void info(const std::string& message) { write("INFO", message); }

void error(const std::string& message) { write("ERROR", message); }

}  // namespace sis::logger
