#!/usr/bin/env bash
# Runs unit + integration tests inside Docker, against a separate "sis_test"
# database in the running PostgreSQL container. Real data is not touched.
# Requires: ./scripts/start.sh has been run.

set -euo pipefail
# shellcheck source=scripts/lib.sh
source "$(dirname "$0")/lib.sh"

trap 'warn "test.sh failed on line $LINENO"' ERR

require_docker
load_env

container_running "$DB_CONTAINER" || die "PostgreSQL is not running. Run ./scripts/start.sh first."

TEST_DB="${POSTGRES_DB}_test"
exists="$(docker exec "$DB_CONTAINER" psql -U "$POSTGRES_USER" -d "$POSTGRES_DB" -tAc \
    "SELECT 1 FROM pg_database WHERE datname = '${TEST_DB}'")"
if [[ "$exists" != "1" ]]; then
    docker exec "$DB_CONTAINER" createdb -U "$POSTGRES_USER" "$TEST_DB"
    ok "test database $TEST_DB created"
fi

log "running unit and integration tests"
docker run --rm \
    --network "$NETWORK_NAME" \
    -e DB_HOST="$DB_CONTAINER" \
    -e DB_NAME="$TEST_DB" \
    -e DB_USER="$POSTGRES_USER" \
    -e DB_PASSWORD="$POSTGRES_PASSWORD" \
    -e SIS_LOG_FILE=/tmp/sis-test.log \
    --entrypoint sh \
    "${APP_IMAGE}:${APP_TAG}" -c "sis_unit_tests && sis_integration_tests"

ok "All tests passed."
