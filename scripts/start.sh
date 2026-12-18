#!/usr/bin/env bash
# Starts the whole system. Running it again is safe (idempotent):
# things that already exist are reused, not created twice.
#
#   ./scripts/start.sh            build the app image locally
#   ./scripts/start.sh --pull     use the image from Docker Hub instead

set -euo pipefail
# shellcheck source=scripts/lib.sh
source "$(dirname "$0")/lib.sh"

PULL=false
if [[ "${1:-}" == "--pull" ]]; then
    PULL=true
elif [[ $# -gt 0 ]]; then
    die "Unknown argument: $1 (usage: start.sh [--pull])"
fi

# If anything fails, tell the user where and remove a half-started app container.
on_exit() {
    local status=$?
    if [[ $status -ne 0 ]]; then
        warn "start.sh failed (exit code $status). Cleaning up the app container."
        docker rm -f "${APP_CONTAINER:-sis-app}" >/dev/null 2>&1 || true
        warn "Database container and data were NOT touched. Check: ./scripts/status.sh"
    fi
}
trap on_exit EXIT

require_docker
load_env
cd "$PROJECT_ROOT"

# 1) Private bridge network
if network_exists "$NETWORK_NAME"; then
    log "network $NETWORK_NAME already exists"
else
    docker network create --driver bridge "$NETWORK_NAME" >/dev/null
    ok "network $NETWORK_NAME created"
fi

# 2) Named volumes (database data + application logs)
for volume in "$DB_VOLUME" "$LOG_VOLUME"; do
    if volume_exists "$volume"; then
        log "volume $volume already exists"
    else
        docker volume create "$volume" >/dev/null
        ok "volume $volume created"
    fi
done

# 3) PostgreSQL container
# postgres 18+ keeps its data under /var/lib/postgresql/<version>/, so the
# volume is mounted on /var/lib/postgresql (not .../data as in older guides).
if container_running "$DB_CONTAINER"; then
    log "container $DB_CONTAINER already running"
elif container_exists "$DB_CONTAINER"; then
    docker start "$DB_CONTAINER" >/dev/null
    ok "container $DB_CONTAINER started again"
else
    docker run -d \
        --name "$DB_CONTAINER" \
        --network "$NETWORK_NAME" \
        --restart unless-stopped \
        -e POSTGRES_USER="$POSTGRES_USER" \
        -e POSTGRES_PASSWORD="$POSTGRES_PASSWORD" \
        -e POSTGRES_DB="$POSTGRES_DB" \
        -v "$DB_VOLUME":/var/lib/postgresql \
        "$POSTGRES_IMAGE" >/dev/null
    ok "container $DB_CONTAINER created"
fi

# 4) Wait until PostgreSQL accepts connections
log "waiting for PostgreSQL (pg_isready, max ${DB_READY_TIMEOUT}s)..."
waited=0
until docker exec "$DB_CONTAINER" pg_isready -q -U "$POSTGRES_USER" -d "$POSTGRES_DB"; do
    if (( waited >= DB_READY_TIMEOUT )); then
        docker logs --tail 20 "$DB_CONTAINER" >&2 || true
        die "PostgreSQL was not ready after ${DB_READY_TIMEOUT}s."
    fi
    sleep 1
    waited=$((waited + 1))
done
ok "PostgreSQL is ready (${waited}s)"

# 5) Application image
IMAGE="${APP_IMAGE}:${APP_TAG}"
if [[ "$PULL" == true ]]; then
    log "pulling $IMAGE from Docker Hub"
    docker pull "$IMAGE"
else
    log "building $IMAGE (cached layers make this fast the second time)"
    # Without attestations the image ID stays the same when nothing changed,
    # so a second run does not recreate the app container (see step 6).
    BUILDX_NO_DEFAULT_ATTESTATIONS=1 docker build -t "$IMAGE" "$PROJECT_ROOT"
fi
ok "image $IMAGE ready"

# 6) Application container
# It stays running in the background; ./sis runs commands inside it.
# If the image changed since the container was created, recreate it.
image_id="$(docker image inspect -f '{{.Id}}' "$IMAGE")"
if container_running "$APP_CONTAINER" &&
   [[ "$(docker container inspect -f '{{.Image}}' "$APP_CONTAINER")" == "$image_id" ]]; then
    log "container $APP_CONTAINER already running with the latest image"
else
    if container_exists "$APP_CONTAINER"; then
        docker rm -f "$APP_CONTAINER" >/dev/null
        log "old $APP_CONTAINER container removed (image changed or stopped)"
    fi
    docker run -d \
        --name "$APP_CONTAINER" \
        --network "$NETWORK_NAME" \
        --init \
        -e DB_HOST="$DB_CONTAINER" \
        -e DB_PORT=5432 \
        -e DB_NAME="$POSTGRES_DB" \
        -e DB_USER="$POSTGRES_USER" \
        -e DB_PASSWORD="$POSTGRES_PASSWORD" \
        -v "$LOG_VOLUME":/var/log/sis \
        --entrypoint sleep \
        "$IMAGE" infinity >/dev/null
    ok "container $APP_CONTAINER started"
fi

# 7) Smoke test: the app can reach the database through the network
docker exec "$APP_CONTAINER" sis list >/dev/null
ok "application can talk to the database"

echo
ok "System is up. Try:  ./sis list   |   ./sis help   |   ./scripts/status.sh"
