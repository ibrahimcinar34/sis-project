#pragma once

#include <stdexcept>
#include <string>

#include "sis/student.hpp"

namespace sis {

// Thrown when user input is not valid. The message is shown to the user.
class ValidationError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::string trim(const std::string& text);

// Converts "1001" to 1001. Throws ValidationError for "abc", "-5", "0", ...
int parseId(const std::string& text);

void validateName(const std::string& value, const std::string& field);
void validateDepartment(const std::string& value);
void validateEmail(const std::string& value);

// Checks every field of a student.
void validateStudent(const Student& student);

}  // namespace sis
