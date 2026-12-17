#include "sis/database.hpp"

#include <cstdlib>

namespace sis {

namespace {

std::string envOr(const char* name, const std::string& fallback) {
    const char* value = std::getenv(name);
    return (value != nullptr && *value != '\0') ? value : fallback;
}

}  // namespace

std::string connectionStringFromEnv() {
    return "host=" + envOr("DB_HOST", "localhost") +
           " port=" + envOr("DB_PORT", "5432") +
           " dbname=" + envOr("DB_NAME", "sis") +
           " user=" + envOr("DB_USER", "sis") +
           " password=" + envOr("DB_PASSWORD", "") +
           " connect_timeout=5";
}

}  // namespace sis
