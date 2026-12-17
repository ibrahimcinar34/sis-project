#include <gtest/gtest.h>

#include <cstdlib>

#include "sis/database.hpp"
#include "sis/validator.hpp"

using sis::ValidationError;

TEST(ParseId, AcceptsPositiveNumber) {
    EXPECT_EQ(sis::parseId("1001"), 1001);
    EXPECT_EQ(sis::parseId("  42 "), 42);
}

TEST(ParseId, RejectsInvalidValues) {
    EXPECT_THROW(sis::parseId(""), ValidationError);
    EXPECT_THROW(sis::parseId("abc"), ValidationError);
    EXPECT_THROW(sis::parseId("-5"), ValidationError);
    EXPECT_THROW(sis::parseId("0"), ValidationError);
    EXPECT_THROW(sis::parseId("12a"), ValidationError);
    EXPECT_THROW(sis::parseId("1234567890"), ValidationError);
}

TEST(ValidateName, AcceptsNormalAndTurkishNames) {
    EXPECT_NO_THROW(sis::validateName("Ali", "Name"));
    EXPECT_NO_THROW(sis::validateName("Ayşe Nur", "Name"));
    EXPECT_NO_THROW(sis::validateName("Çınar", "Surname"));
}

TEST(ValidateName, RejectsDigitsAndBadLength) {
    EXPECT_THROW(sis::validateName("Ali1", "Name"), ValidationError);
    EXPECT_THROW(sis::validateName("A", "Name"), ValidationError);
    EXPECT_THROW(sis::validateName(std::string(51, 'a'), "Name"), ValidationError);
}

TEST(ValidateDepartment, OnlyUppercaseLetters) {
    EXPECT_NO_THROW(sis::validateDepartment("CSE"));
    EXPECT_THROW(sis::validateDepartment("cse"), ValidationError);
    EXPECT_THROW(sis::validateDepartment("C"), ValidationError);
    EXPECT_THROW(sis::validateDepartment("CS3"), ValidationError);
}

TEST(ValidateEmail, AcceptsValidAddresses) {
    EXPECT_NO_THROW(sis::validateEmail("ali@school.edu"));
    EXPECT_NO_THROW(sis::validateEmail("ali.yilmaz+test@stu.school.edu.tr"));
}

TEST(ValidateEmail, RejectsInvalidAddresses) {
    EXPECT_THROW(sis::validateEmail("ali"), ValidationError);
    EXPECT_THROW(sis::validateEmail("ali@school"), ValidationError);
    EXPECT_THROW(sis::validateEmail("@school.edu"), ValidationError);
    EXPECT_THROW(sis::validateEmail("ali @school.edu"), ValidationError);
}

TEST(ValidateStudent, ChecksAllFields) {
    sis::Student ok{1001, "Ali", "Yilmaz", "CSE", "ali@school.edu"};
    EXPECT_NO_THROW(sis::validateStudent(ok));

    sis::Student badEmail = ok;
    badEmail.email = "not-an-email";
    EXPECT_THROW(sis::validateStudent(badEmail), ValidationError);
}

TEST(Trim, RemovesSpacesOnBothSides) {
    EXPECT_EQ(sis::trim("  Ali \n"), "Ali");
    EXPECT_EQ(sis::trim("   "), "");
}

TEST(ConnectionString, ReadsEnvironmentVariables) {
    setenv("DB_HOST", "sis-postgres", 1);
    setenv("DB_NAME", "school", 1);
    const std::string conn = sis::connectionStringFromEnv();
    EXPECT_NE(conn.find("host=sis-postgres"), std::string::npos);
    EXPECT_NE(conn.find("dbname=school"), std::string::npos);
    unsetenv("DB_HOST");
    unsetenv("DB_NAME");
}
