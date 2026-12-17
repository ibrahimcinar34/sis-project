#!/usr/bin/env bash
# Stops and removes the containers and the network.
# Volumes are KEPT, so the data is still there after ./scripts/start.sh.

set -euo pipefail
# shellcheck source=scripts/lib.sh
source "$(dirname "$0")/lib.sh"

trap 'warn "stop.sh failed on line $LINENO"' ERR

require_docker
load_env

remove_container "$APP_CONTAINER"
remove_container "$DB_CONTAINER"

if network_exists "$NETWORK_NAME"; then
    docker network rm "$NETWORK_NAME" >/dev/null
    ok "network $NETWORK_NAME removed"
else
    log "network $NETWORK_NAME does not exist, skipping"
fi

ok "Stopped. Data is kept in volume $DB_VOLUME (use ./scripts/reset.sh to delete it)."
