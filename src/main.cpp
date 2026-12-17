#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include <pqxx/pqxx>

#include "sis/cli.hpp"
#include "sis/database.hpp"
#include "sis/logger.hpp"
#include "sis/student_repository.hpp"
#include "sis/validator.hpp"

#ifndef SIS_VERSION
#define SIS_VERSION "dev"
#endif

namespace {

// Exit codes (also listed in MANUAL.md)
constexpr int kOk = 0;
constexpr int kError = 1;      // database / unexpected error
constexpr int kBadInput = 2;   // usage or validation error
constexpr int kNotFound = 3;   // student does not exist

// printf pads by bytes, but 'ş' or 'ç' take 2 bytes in UTF-8.
// This pads by visible characters so the columns stay aligned.
std::string pad(const std::string& text, std::size_t width) {
    std::size_t chars = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) {  // not a UTF-8 continuation byte
            ++chars;
        }
    }
    return chars >= width ? text + " " : text + std::string(width - chars + 1, ' ');
}

void printTable(const std::vector<sis::Student>& students) {
    if (students.empty()) {
        std::cout << "No students found.\n";
        return;
    }
    std::cout << pad("ID", 10) << pad("NAME", 15) << pad("SURNAME", 15) << pad("DEPT", 6)
              << "EMAIL\n";
    std::cout << pad("----------", 10) << pad("---------------", 15)
              << pad("---------------", 15) << pad("------", 6) << "-----\n";
    for (const auto& s : students) {
        std::cout << pad(std::to_string(s.id), 10) << pad(s.name, 15) << pad(s.surname, 15)
                  << pad(s.department, 6) << s.email << "\n";
    }
    std::cout << students.size() << " student(s).\n";
}

int run(const sis::Command& cmd, sis::StudentRepository& repo) {
    if (cmd.name == "add") {
        const sis::Student s{sis::parseId(cmd.get("id")), cmd.get("name"), cmd.get("surname"),
                             cmd.get("dept"), cmd.get("email")};
        repo.add(s);
        sis::logger::info("add id=" + std::to_string(s.id));
        std::cout << "Student " << s.id << " added.\n";
    } else if (cmd.name == "list") {
        printTable(repo.list());
    } else if (cmd.name == "get") {
        const int id = sis::parseId(cmd.get("id"));
        const auto student = repo.findById(id);
        if (!student) {
            throw sis::NotFoundError("No student with ID " + std::to_string(id) + ".");
        }
        printTable({*student});
    } else if (cmd.name == "update") {
        sis::StudentUpdate changes;
        changes.id = sis::parseId(cmd.get("id"));
        if (cmd.has("name")) changes.name = cmd.get("name");
        if (cmd.has("surname")) changes.surname = cmd.get("surname");
        if (cmd.has("dept")) changes.department = cmd.get("dept");
        if (cmd.has("email")) changes.email = cmd.get("email");
        repo.update(changes);
        sis::logger::info("update id=" + std::to_string(changes.id));
        std::cout << "Student " << changes.id << " updated.\n";
    } else if (cmd.name == "delete") {
        const int id = sis::parseId(cmd.get("id"));
        repo.remove(id);
        sis::logger::info("delete id=" + std::to_string(id));
        std::cout << "Student " << id << " deleted.\n";
    } else if (cmd.name == "import") {
        const int count = repo.importCsv(std::cin);
        sis::logger::info("import count=" + std::to_string(count));
        std::cout << count << " student(s) imported.\n";
    }
    return kOk;
}

int fail(int code, const std::string& prefix, const std::string& message) {
    std::cerr << prefix << message << "\n";
    sis::logger::error(message);
    return code;
}

}  // namespace

int main(int argc, char* argv[]) {
    const char* logPath = std::getenv("SIS_LOG_FILE");
    sis::logger::init(logPath != nullptr ? logPath : "/var/log/sis/sis.log");

    try {
        const sis::Command cmd = sis::parseArgs(std::vector<std::string>(argv + 1, argv + argc));
        if (cmd.name == "help") {
            std::cout << sis::usageText();
            return kOk;
        }
        if (cmd.name == "version") {
            std::cout << "sis " << SIS_VERSION << "\n";
            return kOk;
        }

        pqxx::connection connection(sis::connectionStringFromEnv());
        sis::StudentRepository repo(connection);
        repo.createSchema();
        return run(cmd, repo);

    } catch (const sis::UsageError& e) {
        const int code = fail(kBadInput, "Error: ", e.what());
        std::cerr << "Run 'sis help' to see all commands.\n";
        return code;
    } catch (const sis::ValidationError& e) {
        return fail(kBadInput, "Invalid input: ", e.what());
    } catch (const sis::NotFoundError& e) {
        return fail(kNotFound, "Not found: ", e.what());
    } catch (const sis::DuplicateError& e) {
        return fail(kBadInput, "Duplicate: ", e.what());
    } catch (const pqxx::broken_connection& e) {
        sis::logger::error(std::string("connection failed: ") + e.what());
        return fail(kError, "Error: ",
                    "cannot connect to the database. Is it running? (./scripts/start.sh)");
    } catch (const pqxx::sql_error& e) {
        return fail(kError, "Database error: ", e.what());
    } catch (const std::exception& e) {
        return fail(kError, "Unexpected error: ", e.what());
    }
}
