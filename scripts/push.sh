#!/usr/bin/env bash
# Pushes the application image to Docker Hub with a version tag and "latest".
#
#   ./scripts/push.sh v1.0
#
# Login: run "docker login" once, or set DOCKERHUB_USERNAME + DOCKERHUB_TOKEN.
# If docker buildx is available, the image is built for amd64 AND arm64,
# so it runs on Intel/AMD Linux machines and on Apple Silicon.

set -euo pipefail
# shellcheck source=scripts/lib.sh
source "$(dirname "$0")/lib.sh"

trap 'warn "push.sh failed on line $LINENO"' ERR

VERSION="${1:-}"
[[ -n "$VERSION" ]] || die "Usage: push.sh <version>   (example: push.sh v1.0)"
[[ "$VERSION" =~ ^v[0-9]+\.[0-9]+(\.[0-9]+)?$ ]] || die "Version must look like v1.0 or v1.0.1"

require_docker
load_env
cd "$PROJECT_ROOT"

if [[ -n "${DOCKERHUB_TOKEN:-}" ]]; then
    : "${DOCKERHUB_USERNAME:?DOCKERHUB_USERNAME must be set together with DOCKERHUB_TOKEN}"
    echo "$DOCKERHUB_TOKEN" | docker login -u "$DOCKERHUB_USERNAME" --password-stdin >/dev/null
    ok "logged in to Docker Hub as $DOCKERHUB_USERNAME"
fi

if docker buildx version >/dev/null 2>&1; then
    log "building and pushing multi-arch image (linux/amd64, linux/arm64)"
    docker buildx build \
        --platform linux/amd64,linux/arm64 \
        -t "${APP_IMAGE}:${VERSION}" \
        -t "${APP_IMAGE}:latest" \
        --push .
else
    warn "docker buildx not found: pushing for this machine's architecture only"
    docker build -t "${APP_IMAGE}:${VERSION}" -t "${APP_IMAGE}:latest" .
    docker push "${APP_IMAGE}:${VERSION}"
    docker push "${APP_IMAGE}:latest"
fi

ok "Pushed ${APP_IMAGE}:${VERSION} and ${APP_IMAGE}:latest"
echo "https://hub.docker.com/r/${APP_IMAGE}"
