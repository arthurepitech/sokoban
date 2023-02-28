#!/bin/sh
# Runs a shell command in the CI image (ci/env/Dockerfile): Debian 13 pinned by digest, with
# gcc, ncurses, Criterion, valgrind and uv. The repository is mounted at /work and the
# command runs as the calling user, so that what it writes stays the user's.
#
# Valgrind refuses Docker's default limit of open files (over a billion): the container gets
# a usual one. uv keeps its environment in build/, apart from one made outside the container.
#
# Usage: ci/docker.sh COMMAND
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
docker build -q -t my-sokoban-ci "$root/ci/env" > /dev/null
base=$(sed -n 's/^FROM \(debian[^ ]*\).*/\1/p' "$root/ci/env/Dockerfile")
commit=${GITHUB_SHA:-$(git -C "$root" rev-parse HEAD 2> /dev/null || echo unknown)}
exec docker run --rm --user "$(id -u):$(id -g)" --ulimit nofile=65536:65536 \
    -e HOME=/tmp -e CI="${CI:-}" \
    -e UV_CACHE_DIR=/work/build/uv-cache -e UV_PROJECT_ENVIRONMENT=/work/build/venv \
    -e GITHUB_SHA="$commit" -e CHECK_IMAGE="$base" -v "$root:/work" -w /work \
    my-sokoban-ci sh -c "$1"
