#!/usr/bin/env bash
# Shows the state of containers, network, volumes and the database.

set -euo pipefail
# shellcheck source=scripts/lib.sh
source "$(dirname "$0")/lib.sh"

trap 'warn "status.sh failed on line $LINENO"' ERR

require_docker
load_env

echo "== Containers =="
docker ps -a \
    --filter "name=^${DB_CONTAINER}$" --filter "name=^${APP_CONTAINER}$" \
    --format 'table {{.Names}}\t{{.Image}}\t{{.Status}}'

echo
echo "== Network =="
if network_exists "$NETWORK_NAME"; then
    docker network inspect -f '{{.Name}} (driver: {{.Driver}}) members: {{range .Containers}}{{.Name}} {{end}}' \
        "$NETWORK_NAME"
else
    echo "$NETWORK_NAME: not created"
fi

echo
echo "== Volumes =="
for volume in "$DB_VOLUME" "$LOG_VOLUME"; do
    if volume_exists "$volume"; then
        echo "$volume: exists"
    else
        echo "$volume: not created"
    fi
done

echo
echo "== Database =="
if container_running "$DB_CONTAINER" &&
   docker exec "$DB_CONTAINER" pg_isready -q -U "$POSTGRES_USER" -d "$POSTGRES_DB"; then
    count="$(docker exec "$DB_CONTAINER" psql -U "$POSTGRES_USER" -d "$POSTGRES_DB" -tAc \
        "SELECT count(*) FROM students" 2>/dev/null || echo "table not created yet")"
    echo "PostgreSQL: ready, students: ${count}"
else
    echo "PostgreSQL: not running"
fi

echo
echo "== Application image =="
docker image ls "$APP_IMAGE" --format 'table {{.Repository}}:{{.Tag}}\t{{.Size}}\t{{.CreatedSince}}'
