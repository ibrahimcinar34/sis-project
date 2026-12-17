# Installation

## 1. Requirements

| Tool | Why | Check |
|---|---|---|
| Docker Engine 20+ | runs both containers | `docker info` |
| Bash 4+ | orchestration scripts | `bash --version` |
| Git | clone the repository | `git --version` |

You do **not** need a C++ compiler, CMake or libpqxx on your machine: the application is
compiled inside Docker (see the `build` stage in the `Dockerfile`).

Tested on Ubuntu 24.04 and on macOS (Apple Silicon) with Colima.

### Ubuntu

```bash
sudo apt-get update
sudo apt-get install -y docker.io git
sudo usermod -aG docker "$USER"     # log out and in again afterwards
```

### macOS

Install Docker Desktop, or Colima (`colima start`).

## 2. Get the code

```bash
git clone https://github.com/ibrahimcinar34/sis-project.git
cd sis-project
```

## 3. Configure

```bash
cp .env.example .env
```

Open `.env` and set a password:

```
POSTGRES_PASSWORD=your-own-password
```

`.env` is ignored by Git, so the password is never committed. If `.env` is missing, the
scripts fall back to `.env.example` and print a warning.

## 4. Start

```bash
./scripts/start.sh
```

What happens:

1. Network `sis-net` is created (skipped if it exists)
2. Volumes `sis-pgdata` and `sis-logs` are created (skipped if they exist)
3. Container `sis-postgres` is started from `postgres:latest`
4. The script waits until `pg_isready` reports the database is ready
5. Image `ibrahim34fbu/sis-project-app:latest` is built (unit tests run during the build)
6. Container `sis-app` is started on the same network
7. A quick `sis list` checks that the app can reach the database

The first run downloads images and compiles the program (a few minutes).
Later runs take a few seconds.

**Without building** (use the image from Docker Hub):

```bash
./scripts/start.sh --pull
```

## 5. Check

```bash
./scripts/status.sh
./sis list
./scripts/test.sh
```

## 6. Stop / clean up

```bash
./scripts/stop.sh        # keeps the data
./scripts/reset.sh       # deletes everything, including the data
```

## Building without Docker (optional, for development)

Ubuntu 24.04:

```bash
sudo apt-get install -y build-essential cmake pkg-config libpqxx-dev libgtest-dev
cmake -S . -B build
cmake --build build
./build/sis_unit_tests
```

The integration tests need a PostgreSQL database whose name ends with `_test`:

```bash
DB_HOST=localhost DB_NAME=sis_test DB_USER=sis DB_PASSWORD=... ./build/sis_integration_tests
```

## Troubleshooting

| Problem | Fix |
|---|---|
| `Docker daemon is not running` | Start Docker Desktop / `colima start` / `sudo systemctl start docker` |
| `permission denied ... docker.sock` | Add your user to the `docker` group (see above) |
| `PostgreSQL was not ready after 60s` | `docker logs sis-postgres`; raise `DB_READY_TIMEOUT` in `.env` |
| Password changed but login fails | The password is set only when the volume is first created. Run `./scripts/reset.sh` |
| `Application container is not running` | Run `./scripts/start.sh` |
