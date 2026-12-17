// Integration tests: they talk to a real PostgreSQL database.
// They empty the students table, so they only run on a database whose
// name ends with "_test" (for example sis_test).

#include <gtest/gtest.h>

#include <cstdlib>
#include <memory>
#include <sstream>

#include "sis/database.hpp"
#include "sis/student_repository.hpp"
#include "sis/validator.hpp"

namespace {

bool isTestDatabase() {
    const char* name = std::getenv("DB_NAME");
    const std::string db = name != nullptr ? name : "";
    return db.size() > 5 && db.substr(db.size() - 5) == "_test";
}

class RepositoryTest : public ::testing::Test {
protected:
    void SetUp() override {
        ASSERT_TRUE(isTestDatabase()) << "Refusing to run: DB_NAME must end with _test";
        connection = std::make_unique<pqxx::connection>(sis::connectionStringFromEnv());
        repo = std::make_unique<sis::StudentRepository>(*connection);
        repo->createSchema();

        pqxx::work tx(*connection);
        tx.exec("TRUNCATE students");
        tx.commit();
    }

    std::unique_ptr<pqxx::connection> connection;
    std::unique_ptr<sis::StudentRepository> repo;
};

const sis::Student ali{1001, "Ali", "Yilmaz", "CSE", "ali@school.edu"};
const sis::Student ayse{1002, "Ayse", "Demir", "EEE", "ayse@school.edu"};

}  // namespace

TEST_F(RepositoryTest, AddAndFindStudent) {
    repo->add(ali);
    const auto found = repo->findById(1001);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->name, "Ali");
    EXPECT_EQ(found->email, "ali@school.edu");
}

TEST_F(RepositoryTest, ListReturnsStudentsOrderedById) {
    repo->add(ayse);
    repo->add(ali);
    const auto all = repo->list();
    ASSERT_EQ(all.size(), 2u);
    EXPECT_EQ(all[0].id, 1001);
    EXPECT_EQ(all[1].id, 1002);
}

TEST_F(RepositoryTest, DuplicateIdIsRejected) {
    repo->add(ali);
    sis::Student copy = ali;
    copy.email = "other@school.edu";
    EXPECT_THROW(repo->add(copy), sis::DuplicateError);
}

TEST_F(RepositoryTest, DuplicateEmailIsRejected) {
    repo->add(ali);
    sis::Student other = ayse;
    other.email = ali.email;
    EXPECT_THROW(repo->add(other), sis::DuplicateError);
}

TEST_F(RepositoryTest, UpdateChangesOnlyGivenFields) {
    repo->add(ali);
    sis::StudentUpdate changes;
    changes.id = 1001;
    changes.email = "ali.yilmaz@school.edu";
    repo->update(changes);

    const auto found = repo->findById(1001);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->email, "ali.yilmaz@school.edu");
    EXPECT_EQ(found->name, "Ali");  // unchanged
}

TEST_F(RepositoryTest, UpdateAndDeleteMissingStudentThrowNotFound) {
    sis::StudentUpdate changes;
    changes.id = 9999;
    changes.name = "Nobody";
    EXPECT_THROW(repo->update(changes), sis::NotFoundError);
    EXPECT_THROW(repo->remove(9999), sis::NotFoundError);
}

TEST_F(RepositoryTest, DeleteRemovesStudent) {
    repo->add(ali);
    repo->remove(1001);
    EXPECT_FALSE(repo->findById(1001).has_value());
}

TEST_F(RepositoryTest, ImportSavesAllValidLines) {
    std::istringstream csv(
        "id,name,surname,dept,email\n"
        "2001,Mehmet,Kaya,CSE,mehmet@school.edu\n"
        "2002,Zeynep,Ak,EEE,zeynep@school.edu\n");
    EXPECT_EQ(repo->importCsv(csv), 2);
    EXPECT_EQ(repo->list().size(), 2u);
}

TEST_F(RepositoryTest, ImportRollsBackWhenOneLineIsInvalid) {
    std::istringstream csv(
        "2001,Mehmet,Kaya,CSE,mehmet@school.edu\n"
        "2002,Zeynep,Ak,EEE,not-an-email\n");
    EXPECT_THROW(repo->importCsv(csv), sis::ValidationError);
    // The first line was inserted inside the transaction, but rollback removed it.
    EXPECT_TRUE(repo->list().empty());
}
