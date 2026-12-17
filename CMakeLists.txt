cmake_minimum_required(VERSION 3.16)
project(sis VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

# Everything except main.cpp goes into a library, so the tests can use it too.
add_library(sis_core STATIC
  src/cli.cpp
  src/database.cpp
  src/logger.cpp
  src/student_repository.cpp
  src/validator.cpp
)
target_include_directories(sis_core PUBLIC include)
target_link_libraries(sis_core PUBLIC PkgConfig::PQXX)
target_compile_options(sis_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(sis src/main.cpp)
target_link_libraries(sis PRIVATE sis_core)
target_compile_definitions(sis PRIVATE SIS_VERSION="${PROJECT_VERSION}")
target_compile_options(sis PRIVATE -Wall -Wextra -Wpedantic)

option(BUILD_TESTS "Build unit and integration tests" ON)
if(BUILD_TESTS)
  enable_testing()
  find_package(GTest REQUIRED)

  # Unit tests: no database needed.
  add_executable(sis_unit_tests tests/test_validator.cpp tests/test_cli.cpp)
  target_link_libraries(sis_unit_tests PRIVATE sis_core GTest::gtest_main)
  add_test(NAME unit_tests COMMAND sis_unit_tests)

  # Integration tests: need a running PostgreSQL (DB_* environment variables).
  add_executable(sis_integration_tests tests/test_repository.cpp)
  target_link_libraries(sis_integration_tests PRIVATE sis_core GTest::gtest_main)
  add_test(NAME integration_tests COMMAND sis_integration_tests)
endif()
