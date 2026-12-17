#include "sis/cli.hpp"

#include <set>

namespace sis {

namespace {

struct CommandRule {
    std::set<std::string> required;
    std::set<std::string> optional;
};

const std::map<std::string, CommandRule>& rules() {
    static const std::map<std::string, CommandRule> table = {
        {"add", {{"id", "name", "surname", "dept", "email"}, {}}},
        {"list", {{}, {}}},
        {"get", {{"id"}, {}}},
        {"update", {{"id"}, {"name", "surname", "dept", "email"}}},
        {"delete", {{"id"}, {}}},
        {"import", {{}, {}}},
        {"help", {{}, {}}},
        {"version", {{}, {}}},
    };
    return table;
}

bool startsWith(const std::string& text, const std::string& prefix) {
    return text.rfind(prefix, 0) == 0;
}

}  // namespace

Command parseArgs(const std::vector<std::string>& args) {
    if (args.empty()) {
        throw UsageError("No command given.");
    }

    Command cmd;
    cmd.name = args[0];
    if (cmd.name == "--help" || cmd.name == "-h") {
        cmd.name = "help";
    }

    const auto rule = rules().find(cmd.name);
    if (rule == rules().end()) {
        throw UsageError("Unknown command '" + cmd.name + "'.");
    }

    for (std::size_t i = 1; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (!startsWith(arg, "--") || arg.size() == 2) {
            throw UsageError("Unexpected argument '" + arg + "'. Options look like --name value.");
        }

        std::string key = arg.substr(2);
        std::string value;
        const auto eq = key.find('=');
        if (eq != std::string::npos) {  // --name=Ali
            value = key.substr(eq + 1);
            key = key.substr(0, eq);
        } else {                         // --name Ali
            if (i + 1 >= args.size() || startsWith(args[i + 1], "--")) {
                throw UsageError("Option --" + key + " needs a value.");
            }
            value = args[++i];
        }

        const CommandRule& r = rule->second;
        if (r.required.count(key) == 0 && r.optional.count(key) == 0) {
            throw UsageError("Option --" + key + " is not valid for '" + cmd.name + "'.");
        }
        if (cmd.options.count(key) > 0) {
            throw UsageError("Option --" + key + " was given twice.");
        }
        cmd.options[key] = value;
    }

    for (const auto& key : rule->second.required) {
        if (cmd.options.count(key) == 0) {
            throw UsageError("Missing option --" + key + " for '" + cmd.name + "'.");
        }
    }

    if (cmd.name == "update" && cmd.options.size() < 2) {
        throw UsageError("Nothing to update. Give at least one of --name --surname --dept --email.");
    }
    return cmd;
}

std::string usageText() {
    return "Student Information System\n"
           "\n"
           "Usage:\n"
           "  sis add    --id ID --name NAME --surname SURNAME --dept DEPT --email EMAIL\n"
           "  sis list\n"
           "  sis get    --id ID\n"
           "  sis update --id ID [--name NAME] [--surname SURNAME] [--dept DEPT] [--email EMAIL]\n"
           "  sis delete --id ID\n"
           "  sis import            (reads CSV from standard input, all-or-nothing)\n"
           "  sis help | version\n"
           "\n"
           "Example:\n"
           "  sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu\n";
}

}  // namespace sis
