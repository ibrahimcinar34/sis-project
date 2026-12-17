#include "sis/validator.hpp"

#include <cctype>
#include <regex>

namespace sis {

std::string trim(const std::string& text) {
    const char* spaces = " \t\r\n";
    const auto first = text.find_first_not_of(spaces);
    if (first == std::string::npos) {
        return "";
    }
    const auto last = text.find_last_not_of(spaces);
    return text.substr(first, last - first + 1);
}

int parseId(const std::string& text) {
    const std::string value = trim(text);
    if (value.empty()) {
        throw ValidationError("Student ID is required.");
    }
    if (value.size() > 9) {
        throw ValidationError("Student ID is too long (max 9 digits).");
    }
    for (char c : value) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            throw ValidationError("Student ID must be a positive number, got '" + value + "'.");
        }
    }
    const int id = std::stoi(value);
    if (id <= 0) {
        throw ValidationError("Student ID must be greater than 0.");
    }
    return id;
}

void validateName(const std::string& value, const std::string& field) {
    if (value.size() < 2 || value.size() > 50) {
        throw ValidationError(field + " must be between 2 and 50 characters.");
    }
    for (char c : value) {
        const auto byte = static_cast<unsigned char>(c);
        // Bytes >= 128 are part of UTF-8 letters like 'ç' or 'ş'.
        const bool ok = std::isalpha(byte) || byte >= 128 || c == ' ' || c == '-' || c == '\'';
        if (!ok) {
            throw ValidationError(field + " can only contain letters, spaces, '-' and '''.");
        }
    }
}

void validateDepartment(const std::string& value) {
    if (value.size() < 2 || value.size() > 10) {
        throw ValidationError("Department must be 2-10 uppercase letters (e.g. CSE).");
    }
    for (char c : value) {
        if (c < 'A' || c > 'Z') {
            throw ValidationError("Department must be 2-10 uppercase letters (e.g. CSE).");
        }
    }
}

void validateEmail(const std::string& value) {
    static const std::regex pattern(R"(^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}$)");
    if (value.size() > 100 || !std::regex_match(value, pattern)) {
        throw ValidationError("Email address '" + value + "' is not valid.");
    }
}

void validateStudent(const Student& student) {
    if (student.id <= 0) {
        throw ValidationError("Student ID must be greater than 0.");
    }
    validateName(student.name, "Name");
    validateName(student.surname, "Surname");
    validateDepartment(student.department);
    validateEmail(student.email);
}

}  // namespace sis
