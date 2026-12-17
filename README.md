# Student Information System (SIS) on Docker

A command-line Student Information System written in C++. It stores students in
PostgreSQL (through libpqxx) and runs in two Docker containers that are managed
with Bash scripts (no Docker Compose).

System Programming term project — Ibrahim Halil Cinar (00240304302).

## Planned structure

- `src/`, `include/` — C++ application (CMake)
- `scripts/` — Bash orchestration: start, stop, reset, status, push
- `tests/` — unit and integration tests
- `.github/workflows/` — CI

Work is tracked with GitHub Issues and the project board. Changes go to `develop`
through pull requests; `main` only receives releases.
