# Live Demo Script (~7 minutes)

## Before the presentation

- [ ] `docker pull postgres:latest` and `./scripts/start.sh` once at home (images cached, no internet needed)
- [ ] `./scripts/reset.sh -y` so the demo starts from a clean state
- [ ] Terminal font large, dark theme, window split: terminal left, browser right
- [ ] Browser tabs: GitHub repo (Actions tab), Docker Hub page, Projects board
- [ ] Backup: screen recording of this demo in `docs/presentation/`

## Steps

| # | Command | What to say |
|---|---|---|
| 1 | `./scripts/start.sh` | Network and volumes are created, PostgreSQL starts, the script waits with `pg_isready`, the image is built, the app container starts. |
| 2 | `./scripts/start.sh` | Second run: everything says "already exists". This is idempotency — the script checks before creating. |
| 3 | `./scripts/status.sh` | Two containers on one bridge network, two named volumes, database is ready. |
| 4 | `./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu` | **Create**. Runs inside a transaction, committed. |
| 5 | `./sis add --id 1002 --name Ayse --surname Demir --dept EEE --email ayse@school.edu` | |
| 6 | `./sis list` | **Read**. |
| 7 | `./sis add --id 1003 --name Can --surname Ak --dept CSE --email wrong` | Validation: clear message, exit code 2, nothing written. |
| 8 | `./sis add --id 1001 --name Veli --surname Kara --dept CSE --email veli@school.edu` | Duplicate ID: PostgreSQL unique error turned into a readable message. |
| 9 | `./sis update --id 1001 --email ali.yilmaz@school.edu` | **Update**: only the given field changes (COALESCE). |
| 10 | `./sis delete --id 1002` then `./sis list` | **Delete**. |
| 11 | `cat samples/students_bad.csv` then `./sis import samples/students_bad.csv` | Line 4 is invalid → **rollback**. |
| 12 | `./sis list` | Lines 2 and 3 were inserted inside the transaction but are NOT here: rollback removed them. |
| 13 | `./sis import samples/students.csv` → `./sis list` | Valid file → commit, 3 students added. |
| 14 | `./scripts/stop.sh` → `./scripts/start.sh` → `./sis list` | Containers and network are gone and recreated, but the data is still there: **named volume**. |
| 15 | `./scripts/test.sh` | 16 unit + 9 integration tests, separate `sis_test` database. |
| 16 | `./sis logs` | Logging of operations and errors. |
| 17 | `./scripts/reset.sh` → `./scripts/status.sh` | Volumes removed → data gone. Difference between stop and reset. |
| 18 | Browser: Actions tab, Docker Hub page | Green CI, public multi-arch image. |

## If something goes wrong

| Problem | What to do |
|---|---|
| Docker daemon not running | `colima start` (Mac) — say what you are doing |
| Build is slow / no internet | `./scripts/start.sh --pull` is not possible offline either → images were cached at home; if still stuck, play the recording |
| A port/name conflict | `./scripts/reset.sh -y` then `./scripts/start.sh` |
| Anything else | Show `./scripts/status.sh` and `docker logs sis-postgres`, explain what you see — debugging calmly also counts |
