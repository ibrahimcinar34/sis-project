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
