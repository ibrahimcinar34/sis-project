#pragma once

#include <istream>
#include <optional>
#include <stdexcept>
#include <vector>

#include <pqxx/pqxx>

#include "sis/student.hpp"

namespace sis {

class NotFoundError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class DuplicateError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// All SQL lives in this class. Every write runs inside a transaction
// (pqxx::work): it is either committed completely or rolled back.
class StudentRepository {
public:
    explicit StudentRepository(pqxx::connection& connection);

    void createSchema();

    void add(const Student& student);
    std::vector<Student> list();
    std::optional<Student> findById(int id);
    void update(const StudentUpdate& changes);
    void remove(int id);

    // Reads "id,name,surname,dept,email" lines. If any line is wrong,
    // nothing is saved (rollback). Returns the number of saved students.
    int importCsv(std::istream& input);

private:
    pqxx::connection& conn_;
};

}  // namespace sis
