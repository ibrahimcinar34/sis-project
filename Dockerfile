# ---------- Stage 1: build ----------
# Has the compiler, CMake and header files. It is NOT shipped.
FROM ubuntu:24.04 AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       build-essential cmake pkg-config libpqxx-dev libgtest-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt ./
COPY include ./include
COPY src ./src
COPY tests ./tests

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build -j"$(nproc)" \
    && ./build/sis_unit_tests

# ---------- Stage 2: runtime ----------
# Only the runtime library and our binaries -> much smaller image.
FROM ubuntu:24.04

LABEL org.opencontainers.image.title="sis-project-app" \
      org.opencontainers.image.description="C++ CLI Student Information System (PostgreSQL)"

RUN apt-get update \
    && apt-get install -y --no-install-recommends libpqxx-7.8t64 \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --system --create-home sis \
    && mkdir -p /var/log/sis \
    && chown sis:sis /var/log/sis

COPY --from=build /src/build/sis /usr/local/bin/sis
COPY --from=build /src/build/sis_unit_tests /src/build/sis_integration_tests /usr/local/bin/

# Do not run as root inside the container.
USER sis

ENTRYPOINT ["sis"]
CMD ["help"]
