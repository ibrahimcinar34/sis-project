#include <gtest/gtest.h>

#include "sis/cli.hpp"

using sis::UsageError;

TEST(ParseArgs, ParsesAddCommand) {
    const auto cmd = sis::parseArgs({"add", "--id", "1001", "--name", "Ali", "--surname",
                                     "Yilmaz", "--dept", "CSE", "--email", "ali@school.edu"});
    EXPECT_EQ(cmd.name, "add");
    EXPECT_EQ(cmd.get("id"), "1001");
    EXPECT_EQ(cmd.get("email"), "ali@school.edu");
}

TEST(ParseArgs, SupportsEqualsSyntax) {
    const auto cmd = sis::parseArgs({"update", "--id=1001", "--email=new@school.edu"});
    EXPECT_EQ(cmd.get("id"), "1001");
    EXPECT_EQ(cmd.get("email"), "new@school.edu");
}

TEST(ParseArgs, RejectsUnknownCommandAndOption) {
    EXPECT_THROW(sis::parseArgs({}), UsageError);
    EXPECT_THROW(sis::parseArgs({"remove", "--id", "1"}), UsageError);
    EXPECT_THROW(sis::parseArgs({"delete", "--id", "1", "--force", "yes"}), UsageError);
}

TEST(ParseArgs, RejectsMissingRequiredOption) {
    EXPECT_THROW(sis::parseArgs({"add", "--id", "1", "--name", "Ali"}), UsageError);
    EXPECT_THROW(sis::parseArgs({"delete"}), UsageError);
}

TEST(ParseArgs, RejectsMissingValueAndDuplicates) {
    EXPECT_THROW(sis::parseArgs({"get", "--id"}), UsageError);
    EXPECT_THROW(sis::parseArgs({"get", "--id", "1", "--id", "2"}), UsageError);
    EXPECT_THROW(sis::parseArgs({"get", "1001"}), UsageError);
}

TEST(ParseArgs, UpdateNeedsAtLeastOneField) {
    EXPECT_THROW(sis::parseArgs({"update", "--id", "1001"}), UsageError);
    EXPECT_NO_THROW(sis::parseArgs({"update", "--id", "1001", "--dept", "EEE"}));
}
