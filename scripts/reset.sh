#!/usr/bin/env bash
# Removes EVERYTHING: containers, network AND volumes (all student data).
#
#   ./scripts/reset.sh        asks for confirmation
#   ./scripts/reset.sh -y     no question (for scripts / CI)

set -euo pipefail
# shellcheck source=scripts/lib.sh
source "$(dirname "$0")/lib.sh"

trap 'warn "reset.sh failed on line $LINENO"' ERR

require_docker
load_env

if [[ "${1:-}" != "-y" && -t 0 ]]; then
    read -r -p "This deletes all student data in volume $DB_VOLUME. Continue? [y/N] " answer
    [[ "$answer" =~ ^[Yy]$ ]] || { log "Cancelled."; exit 0; }
fi

"$(dirname "$0")/stop.sh"

for volume in "$DB_VOLUME" "$LOG_VOLUME"; do
    if volume_exists "$volume"; then
        docker volume rm "$volume" >/dev/null
        ok "volume $volume removed"
    else
        log "volume $volume does not exist, skipping"
    fi
done

ok "Reset complete. Run ./scripts/start.sh for a fresh system."
