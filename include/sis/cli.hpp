#pragma once

#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace sis {

// Thrown when the command line itself is wrong (unknown command, missing option, ...).
class UsageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Result of parsing: "add --id 1 --name Ali" -> name="add", options={id:1, name:Ali}
struct Command {
    std::string name;
    std::map<std::string, std::string> options;

    bool has(const std::string& key) const { return options.count(key) > 0; }
    const std::string& get(const std::string& key) const { return options.at(key); }
};

// Parses and checks the arguments (without the program name).
Command parseArgs(const std::vector<std::string>& args);

std::string usageText();

}  // namespace sis
