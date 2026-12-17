#pragma once

#include <optional>
#include <string>

namespace sis {

// One row of the "students" table.
struct Student {
    int id = 0;
    std::string name;
    std::string surname;
    std::string department;
    std::string email;
};

// Fields for an update. Only the fields that have a value are changed.
struct StudentUpdate {
    int id = 0;
    std::optional<std::string> name;
    std::optional<std::string> surname;
    std::optional<std::string> department;
    std::optional<std::string> email;
};

}  // namespace sis
