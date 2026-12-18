# Student Information System (SIS) on Docker

[![CI](https://github.com/ibrahimcinar34/sis-project/actions/workflows/ci.yml/badge.svg)](https://github.com/ibrahimcinar34/sis-project/actions/workflows/ci.yml)

A command-line Student Information System written in **C++17**. It stores students in
**PostgreSQL** (through **libpqxx**) and runs in **two Docker containers** that are managed
with **Bash scripts** — no Docker Compose.

System Programming term project — Ibrahim Halil Cinar (00240304302).

**Docker Hub image:** https://hub.docker.com/r/ibrahim34fbu/sis-project-app
(`docker pull ibrahim34fbu/sis-project-app:v1.0`)

## Features

- Add, list, get, update and delete students (ID, name, surname, department, email)
- Every write runs in a database **transaction** (commit / rollback)
- `import` command: loads a CSV file **all-or-nothing** — one bad line rolls back the whole file
- Input validation with clear error messages and exit codes
- Operations and errors are logged to `/var/log/sis/sis.log` (kept in a named volume)
- 16 unit tests + 9 integration tests (GoogleTest), run in Docker and in GitHub Actions
- Idempotent, `shellcheck`-clean orchestration scripts

## Architecture

```
            host (your terminal)
   ./sis add ...      ./scripts/*.sh
        |                  |
        | docker exec      | docker CLI
        v                  v
+---------------------- network: sis-net (bridge) ----------------------+
|                                                                       |
|   +-------------------+     TCP 5432      +----------------------+   |
|   |  sis-app          | ----------------> |  sis-postgres        |   |
|   |  C++ CLI (sis)    |  host name =      |  postgres:latest     |   |
|   |  our Dockerfile   |  "sis-postgres"   |                      |   |
|   +-------------------+                   +----------------------+   |
|            |                                        |                 |
+------------|----------------------------------------|-----------------+
             v                                        v
     volume: sis-logs                         volume: sis-pgdata
     (/var/log/sis)                           (/var/lib/postgresql)
```

- The database port is **not published** to the host. Only containers on `sis-net` can reach it.
- Docker's built-in DNS resolves the container name `sis-postgres` inside the network.
- Data lives in the named volume `sis-pgdata`, so it survives `stop.sh` / `start.sh`.

## Quick start

```bash
cp .env.example .env          # then change POSTGRES_PASSWORD
./scripts/start.sh            # network, volumes, PostgreSQL, wait, build, run

./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis delete --id 1001

./scripts/test.sh             # unit + integration tests
./scripts/stop.sh             # containers + network removed, data kept
```

Full details: [INSTALL.md](INSTALL.md) (setup) and [MANUAL.md](MANUAL.md) (all commands).

## Scripts

| Script | What it does |
|---|---|
| `scripts/start.sh` | Creates network + volumes, starts PostgreSQL, waits with `pg_isready`, builds the image, runs the app container. Safe to run again. `--pull` uses the Docker Hub image instead of building. |
| `scripts/stop.sh` | Removes the containers and the network. **Keeps** the volumes (data). |
| `scripts/reset.sh` | Removes containers, network **and volumes** (all data). Asks first; `-y` skips the question. |
| `scripts/status.sh` | Shows containers, network members, volumes, database state and the image. |
| `scripts/push.sh v1.0` | Pushes `ibrahim34fbu/sis-project-app:v1.0` and `:latest` to Docker Hub. |
| `scripts/test.sh` | Runs all tests in Docker against a separate `sis_test` database. |
| `./sis` | Runs the C++ CLI inside the `sis-app` container. |

All scripts use `set -euo pipefail`, a `trap` for errors, and read settings from `.env`.

## Project structure

```
├── include/sis/          headers (cli, validator, logger, database, student_repository)
├── src/                  C++ sources + main.cpp
├── tests/                GoogleTest unit + integration tests
├── scripts/              start / stop / reset / status / push / test + lib.sh
├── samples/              example CSV files for "import"
├── docs/presentation/    slides, demo script, Q&A
├── .github/workflows/    ci.yml
├── CMakeLists.txt
├── Dockerfile            multi-stage build (build stage + small runtime stage)
├── .env.example
└── sis                   host wrapper for the CLI
```

## CI/CD

GitHub Actions (`.github/workflows/ci.yml`) runs on every push and pull request:

1. **shellcheck** for all scripts
2. **build + tests** — CMake build, unit and integration tests against a PostgreSQL service container, CLI smoke test
3. **docker image** — builds the image; on a version tag (`v*`) it pushes a multi-arch
   image (`linux/amd64` + `linux/arm64`) to Docker Hub

## Project management

- Branches: `main` (releases), `develop` (integration), `feature/*` (one per task)
- Every change goes through a Pull Request with a self-review checklist
- Tasks: GitHub Issues + GitHub Projects board; notes in the GitHub Wiki

## References

External libraries, images and documentation used in this project:

- libpqxx — C++ client library for PostgreSQL: https://github.com/jtv/libpqxx , https://libpqxx.readthedocs.io
- PostgreSQL official Docker image: https://hub.docker.com/_/postgres
- PostgreSQL documentation (`pg_isready`, constraints, transactions): https://www.postgresql.org/docs/current/
- GoogleTest: https://github.com/google/googletest
- Docker documentation (bridge networks, volumes, multi-stage builds): https://docs.docker.com/
- ShellCheck: https://www.shellcheck.net/
- GitHub Actions used in CI: `actions/checkout`, `docker/setup-qemu-action`, `docker/setup-buildx-action`,
  `docker/login-action`, `docker/build-push-action`
- System Programming course lab worksheets (Docker images, networking and storage)

## License

MIT — see [LICENSE](LICENSE).
