# User Manual

Start the system first: `./scripts/start.sh` (see [INSTALL.md](INSTALL.md)).
All commands below are typed on the host; `./sis` runs them inside the `sis-app` container.

## Commands

### add — create a student

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
```

All five options are required.

### list — show all students

```bash
./sis list
```

```
ID         NAME            SURNAME         DEPT   EMAIL
---------- --------------- --------------- ------ -----
1001       Ali             Yilmaz          CSE    ali@school.edu
1 student(s).
```

### get — show one student

```bash
./sis get --id 1001
```

### update — change some fields

```bash
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis update --id 1001 --dept EEE --surname Kaya
```

Only the given fields change. At least one field besides `--id` is required.

### delete — remove a student

```bash
./sis delete --id 1001
```

### import — load a CSV file (all or nothing)

```bash
./sis import samples/students.csv
```

File format (header line is optional):

```
id,name,surname,dept,email
2001,Mehmet,Kaya,CSE,mehmet.kaya@school.edu
```

The whole file is saved in **one transaction**. If any line is invalid or duplicated,
the transaction is **rolled back** and no line is saved:

```bash
./sis import samples/students_bad.csv
# Invalid input: Line 4: Email address 'not-an-email' is not valid.
./sis list        # the first two lines of that file are NOT in the list
```

### logs — last lines of the application log

```bash
./sis logs        # last 20 lines
./sis logs 50
```

### help / version

```bash
./sis help
./sis version
```

Options can also be written as `--id=1001`.

## Validation rules

| Field | Rule |
|---|---|
| id | positive whole number, max 9 digits, unique |
| name, surname | 2–50 characters: letters (Turkish letters allowed), space, `-`, `'` |
| dept | 2–10 uppercase letters, e.g. `CSE` |
| email | `user@domain.tld`, max 100 characters, unique |

## Exit codes

| Code | Meaning |
|---|---|
| 0 | success |
| 1 | database or unexpected error (e.g. database not reachable) |
| 2 | wrong usage, invalid input or duplicate ID/email |
| 3 | student not found |

Example: `./sis get --id 5 || echo "exit code: $?"`

## Logging

Each successful write (`add`, `update`, `delete`, `import`) and every error is written to
`/var/log/sis/sis.log` inside the container:

```
2026-12-16 15:42:10 UTC [INFO] add id=1001
2026-12-16 15:42:31 UTC [ERROR] Email address 'x' is not valid.
```

The log directory is the named volume `sis-logs`, so logs survive container restarts.

## Managing the system

| Command | Effect | Data |
|---|---|---|
| `./scripts/start.sh` | start everything (safe to repeat) | kept |
| `./scripts/status.sh` | show state | — |
| `./scripts/stop.sh` | remove containers + network | **kept** in `sis-pgdata` |
| `./scripts/reset.sh` | remove containers + network + volumes | **deleted** |
| `./scripts/test.sh` | run all tests (uses `sis_test` database) | real data untouched |
| `./scripts/push.sh v1.0` | publish image to Docker Hub | — |
