#include "sis/student_repository.hpp"

#include <sstream>
#include <string>

#include "sis/validator.hpp"

namespace sis {

namespace {

// Turns a PostgreSQL unique-key error into a message the user understands.
DuplicateError duplicateError(const pqxx::unique_violation& e, const Student& s) {
    const std::string what = e.what();
    if (what.find("email") != std::string::npos) {
        return DuplicateError("Email " + s.email + " is already used by another student.");
    }
    return DuplicateError("A student with ID " + std::to_string(s.id) + " already exists.");
}

void insertStudent(pqxx::work& tx, const Student& s) {
    tx.exec_params(
        "INSERT INTO students (id, name, surname, department, email) "
        "VALUES ($1, $2, $3, $4, $5)",
        s.id, s.name, s.surname, s.department, s.email);
}

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, ',')) {
        fields.push_back(trim(field));
    }
    if (!line.empty() && line.back() == ',') {
        fields.emplace_back();
    }
    return fields;
}

}  // namespace

StudentRepository::StudentRepository(pqxx::connection& connection) : conn_(connection) {}

void StudentRepository::createSchema() {
    pqxx::work tx(conn_);
    tx.exec(
        "CREATE TABLE IF NOT EXISTS students ("
        "  id          INTEGER PRIMARY KEY CHECK (id > 0),"
        "  name        VARCHAR(50)  NOT NULL,"
        "  surname     VARCHAR(50)  NOT NULL,"
        "  department  VARCHAR(10)  NOT NULL,"
        "  email       VARCHAR(100) NOT NULL UNIQUE,"
        "  created_at  TIMESTAMPTZ  NOT NULL DEFAULT now(),"
        "  updated_at  TIMESTAMPTZ  NOT NULL DEFAULT now()"
        ")");
    tx.commit();
}

void StudentRepository::add(const Student& student) {
    validateStudent(student);
    pqxx::work tx(conn_);
    try {
        insertStudent(tx, student);
        tx.commit();
    } catch (const pqxx::unique_violation& e) {
        tx.abort();
        throw duplicateError(e, student);
    }
}

std::vector<Student> StudentRepository::list() {
    pqxx::read_transaction tx(conn_);
    const pqxx::result rows =
        tx.exec("SELECT id, name, surname, department, email FROM students ORDER BY id");

    std::vector<Student> students;
    for (const auto& row : rows) {
        students.push_back({row[0].as<int>(), row[1].as<std::string>(), row[2].as<std::string>(),
                            row[3].as<std::string>(), row[4].as<std::string>()});
    }
    return students;
}

std::optional<Student> StudentRepository::findById(int id) {
    pqxx::read_transaction tx(conn_);
    const pqxx::result rows = tx.exec_params(
        "SELECT id, name, surname, department, email FROM students WHERE id = $1", id);
    if (rows.empty()) {
        return std::nullopt;
    }
    const auto row = rows[0];
    return Student{row[0].as<int>(), row[1].as<std::string>(), row[2].as<std::string>(),
                   row[3].as<std::string>(), row[4].as<std::string>()};
}

void StudentRepository::update(const StudentUpdate& changes) {
    if (changes.name) validateName(*changes.name, "Name");
    if (changes.surname) validateName(*changes.surname, "Surname");
    if (changes.department) validateDepartment(*changes.department);
    if (changes.email) validateEmail(*changes.email);

    pqxx::work tx(conn_);
    try {
        // COALESCE keeps the old value when the parameter is NULL (not given).
        const pqxx::result r = tx.exec_params(
            "UPDATE students SET "
            "  name       = COALESCE($2, name),"
            "  surname    = COALESCE($3, surname),"
            "  department = COALESCE($4, department),"
            "  email      = COALESCE($5, email),"
            "  updated_at = now() "
            "WHERE id = $1",
            changes.id, changes.name, changes.surname, changes.department, changes.email);

        if (r.affected_rows() == 0) {
            tx.abort();
            throw NotFoundError("No student with ID " + std::to_string(changes.id) + ".");
        }
        tx.commit();
    } catch (const pqxx::unique_violation&) {
        tx.abort();
        throw DuplicateError("Email " + changes.email.value_or("") +
                             " is already used by another student.");
    }
}

void StudentRepository::remove(int id) {
    pqxx::work tx(conn_);
    const pqxx::result r = tx.exec_params("DELETE FROM students WHERE id = $1", id);
    if (r.affected_rows() == 0) {
        tx.abort();
        throw NotFoundError("No student with ID " + std::to_string(id) + ".");
    }
    tx.commit();
}

int StudentRepository::importCsv(std::istream& input) {
    pqxx::work tx(conn_);  // one transaction for the whole file
    int lineNumber = 0;
    int saved = 0;
    std::string line;

    try {
        while (std::getline(input, line)) {
            ++lineNumber;
            line = trim(line);
            if (line.empty() || line.rfind("id,", 0) == 0) {
                continue;  // skip empty lines and the header
            }

            const auto fields = splitCsvLine(line);
            if (fields.size() != 5) {
                throw ValidationError("Line " + std::to_string(lineNumber) +
                                      ": expected 5 fields (id,name,surname,dept,email).");
            }

            Student s;
            try {
                s = {parseId(fields[0]), fields[1], fields[2], fields[3], fields[4]};
                validateStudent(s);
                insertStudent(tx, s);
            } catch (const ValidationError& e) {
                throw ValidationError("Line " + std::to_string(lineNumber) + ": " + e.what());
            } catch (const pqxx::unique_violation& e) {
                throw DuplicateError("Line " + std::to_string(lineNumber) + ": " +
                                     duplicateError(e, s).what());
            }
            ++saved;
        }
        tx.commit();
    } catch (...) {
        tx.abort();  // ROLLBACK: none of the lines are saved
        throw;
    }
    return saved;
}

}  // namespace sis
