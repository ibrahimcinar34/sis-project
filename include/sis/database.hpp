#pragma once

#include <string>

namespace sis {

// Builds a libpq connection string from DB_HOST, DB_PORT, DB_NAME, DB_USER
// and DB_PASSWORD. Missing variables get a default value.
std::string connectionStringFromEnv();

}  // namespace sis
