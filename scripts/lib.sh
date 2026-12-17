#!/usr/bin/env bash
# Shared helpers for all scripts. It is "sourced", not executed:
#   source "$(dirname "$0")/lib.sh"

set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

log()  { printf '\033[1;34m[sis]\033[0m %s\n' "$*"; }
ok()   { printf '\033[1;32m[ ok]\033[0m %s\n' "$*"; }
warn() { printf '\033[1;33m[warn]\033[0m %s\n' "$*" >&2; }
die()  { printf '\033[1;31m[err]\033[0m %s\n' "$*" >&2; exit 1; }

# Load settings from .env (falls back to .env.example). "set -a" exports them.
load_env() {
    local env_file="${PROJECT_ROOT}/.env"
    if [[ ! -f "$env_file" ]]; then
        env_file="${PROJECT_ROOT}/.env.example"
        warn ".env not found, using .env.example (copy it: cp .env.example .env)"
    fi
    set -a
    # shellcheck source=/dev/null
    source "$env_file"
    set +a

    # Defaults, in case a variable is missing from the file.
    : "${NETWORK_NAME:=sis-net}"
    : "${DB_VOLUME:=sis-pgdata}"
    : "${LOG_VOLUME:=sis-logs}"
    : "${DB_CONTAINER:=sis-postgres}"
    : "${APP_CONTAINER:=sis-app}"
    : "${POSTGRES_IMAGE:=postgres:latest}"
    : "${APP_IMAGE:=ibrahim34fbu/sis-project-app}"
    : "${APP_TAG:=latest}"
    : "${POSTGRES_USER:=sis}"
    : "${POSTGRES_PASSWORD:=change-me}"
    : "${POSTGRES_DB:=sis}"
    : "${DB_READY_TIMEOUT:=60}"
}

require_docker() {
    command -v docker >/dev/null 2>&1 || die "docker is not installed or not in PATH."
    docker info >/dev/null 2>&1 || die "Docker daemon is not running."
}

network_exists()    { docker network inspect "$1" >/dev/null 2>&1; }
volume_exists()     { docker volume inspect "$1" >/dev/null 2>&1; }
container_exists()  { docker container inspect "$1" >/dev/null 2>&1; }
container_running() {
    [[ "$(docker container inspect -f '{{.State.Running}}' "$1" 2>/dev/null)" == "true" ]]
}

# Stops and removes a container if it exists. Safe to call many times.
remove_container() {
    if container_exists "$1"; then
        docker rm -f "$1" >/dev/null
        ok "container $1 removed"
    else
        log "container $1 does not exist, skipping"
    fi
}
