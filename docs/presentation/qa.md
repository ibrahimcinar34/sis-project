# Expected Questions and Answers

## Docker, network, volume

**1. How does the app container find the database?**
Both containers are on the user-defined bridge network `sis-net`. Docker runs an embedded
DNS server for user-defined networks, so the name `sis-postgres` resolves to the database
container's IP. The app gets `DB_HOST=sis-postgres` as an environment variable.

**2. Why not the default `bridge` network?**
The default bridge has no DNS by container name (only the legacy `--link`). A user-defined
network gives name resolution and isolates our containers from other containers.

**3. Is the database port open to the host?**
No. There is no `-p 5432:5432`. Only containers on `sis-net` can reach it. That is safer.

**4. Where is the data stored? What happens on `stop.sh`?**
In the named volume `sis-pgdata`, managed by Docker (`/var/lib/docker/volumes/...`).
`stop.sh` removes containers and the network but not volumes, so the data stays.
`reset.sh` also removes the volumes.

**5. Why mount on `/var/lib/postgresql` and not `/var/lib/postgresql/data`?**
From version 18 on (`postgres:latest` is now 19), the image stores data in
`/var/lib/postgresql/<major>/docker` and declares `/var/lib/postgresql` as the volume.
Mounting the old path would leave the real data in an anonymous volume and it would be lost.

**6. Named volume vs bind mount?**
A bind mount maps a host folder (`-v ./data:/...`); a named volume is managed by Docker.
Named volumes do not depend on the host folder layout and have the correct permissions
for the postgres user.

**7. Why a multi-stage Dockerfile?**
The build stage needs compilers, CMake and headers (hundreds of MB). The final image
copies only the binaries and installs only the runtime library `libpqxx`. Smaller image,
less attack surface. Unit tests run during the build, so a broken build never becomes an image.

**8. Why does the app container run `sleep infinity`?**
The app is a CLI, not a server. The container stays up on the network, and `./sis` uses
`docker exec` to run one command in it. `--init` adds a tiny init process (tini) so the
container stops immediately on `docker stop`.

**9. Why run as a non-root user?**
`USER sis` in the Dockerfile. If the program had a bug that was exploited, the attacker
would not be root inside the container.

**10. Why is the image multi-arch?**
My laptop is ARM64 (Apple Silicon), most Linux PCs are AMD64. `buildx` builds both and
Docker Hub serves the right one automatically.

## Bash scripts

**11. What does idempotent mean here?**
Running `start.sh` a second time gives the same result without errors. Before creating
anything, the script checks if it exists (`docker network inspect`, `volume inspect`,
`container inspect`).

**12. What does `set -euo pipefail` do?**
`-e` stop on the first failing command, `-u` error on undefined variables,
`-o pipefail` a pipeline fails if any command in it fails (not only the last one).

**13. What does `trap` do in your scripts?**
`start.sh` has `trap on_exit EXIT`. If the script exits with an error, it removes a
half-started app container and prints a hint; the database and data are not touched.
The other scripts use `trap ... ERR` to print the failing line number.

**14. Why `pg_isready` — the container is already running?**
"Container running" means the process started, not that PostgreSQL accepts connections.
On the first start it initialises the database, which takes a few seconds. Without the
wait, the app would fail with "connection refused".

**15. How are passwords handled?**
`.env` (ignored by Git) → `load_env` exports the variables → passed to containers with `-e`.
`.env.example` documents the variables without real secrets.

**16. What does shellcheck check?**
Static analysis for shell scripts: unquoted variables, word splitting, wrong tests, etc.
It runs locally and in CI.

## C++ / database

**17. How do transactions work in your code?**
`pqxx::work tx(conn)` starts a transaction (BEGIN). `tx.commit()` commits. If the object is
destroyed without commit, or `tx.abort()` is called, it rolls back.

**18. Show a rollback.**
`import` inserts all CSV lines in one transaction. If line 4 is invalid, lines 2–3 were
already inserted inside the transaction, but `tx.abort()` rolls them back. The integration
test `ImportRollsBackWhenOneLineIsInvalid` checks exactly this.

**19. How do you prevent SQL injection?**
Parameterised queries: `tx.exec_params("... WHERE id = $1", id)`. Values are sent separately
from the SQL text, so input is never executed as SQL.

**20. How does update change only some fields?**
`COALESCE($2, name)`: unset fields are sent as NULL (`std::optional` without a value), and
COALESCE keeps the old value.

**21. How do you detect a duplicate ID or email?**
The table has `PRIMARY KEY (id)` and `UNIQUE (email)`. PostgreSQL rejects the row,
libpqxx throws `pqxx::unique_violation`, and I convert it to a readable `DuplicateError`.
The database enforces the rule, so it also holds if two users insert at the same time.

**22. Error handling strategy?**
Own exception types: `UsageError`, `ValidationError`, `NotFoundError`, `DuplicateError`.
`main` catches each type, prints a message, logs it and returns a specific exit code
(0/1/2/3). Database connection errors (`pqxx::broken_connection`) get a hint to run start.sh.

**23. Why validate in C++ when the DB has constraints?**
Better messages and earlier failure. The DB constraints are the last line of defence.

**24. Code structure?**
`cli` (argument parsing), `validator`, `student_repository` (all SQL), `database`
(connection string from env), `logger`, `main` (wiring). Everything except `main` is a
static library `sis_core`, so tests link the same code.

## Tests and CI

**25. Unit vs integration tests?**
Unit tests (validator, CLI parser, connection string) need no database. Integration tests
use a real PostgreSQL: add, list, duplicate, update, delete, import commit and rollback.

**26. Can the tests delete real data?**
No. They refuse to run unless `DB_NAME` ends with `_test`; `test.sh` creates `sis_test`.

**27. What does CI do?**
On every push/PR: shellcheck → CMake build → unit + integration tests against a PostgreSQL
service container → CLI smoke test → Docker image build. On a `v*` tag it also pushes a
multi-arch image to Docker Hub using secrets.

**28. How are Docker Hub credentials kept safe in CI?**
An access token (not the password) stored as GitHub repository secrets
`DOCKERHUB_USERNAME` / `DOCKERHUB_TOKEN`. They are masked in logs.

## Process

**29. Branch strategy?**
`main` = released versions, `develop` = integration, `feature/*` = one branch per issue.
PRs go into `develop`; the release PR goes `develop` → `main` and is tagged `v1.0`.
Direct pushes to `main`/`develop` are blocked by branch protection.

**30. What would you improve next?**
Search/filter in `list`, pagination, a connection retry with back-off, schema migrations
(versioned SQL files), and a health check on the app container.
