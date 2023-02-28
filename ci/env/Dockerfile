# Where CI builds, checks and tests my_sokoban: Debian 13 pinned by digest. Its gcc adds no
# options of its own (no _FORTIFY_SOURCE, no stack protector, unlike Ubuntu's), so the
# functions the check records are those the project's Makefile produces. See ci/docker.sh.
FROM debian:trixie@sha256:3cda3ca472ce45507a5109c6a3907093e24d9ae67d55954c9a07a45665dafba2

COPY --from=ghcr.io/astral-sh/uv:0.12.17@sha256:10787c682e4184e4f290de1171fd4703dc63de99221f10fe1c99002ce7fa9acc /uv /uvx /usr/local/bin/

RUN apt-get update -qq \
    && apt-get install -y -qq --no-install-recommends \
        gcc libc6-dev make binutils libncurses-dev libcriterion-dev \
        valgrind python3 ca-certificates \
    && rm -rf /var/lib/apt/lists/*

ENV LC_ALL=C.UTF-8 UV_PYTHON=/usr/bin/python3 UV_PYTHON_DOWNLOADS=never UV_LINK_MODE=copy
