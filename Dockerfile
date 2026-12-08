FROM debian:trixie AS build
RUN apt-get update && apt-get install -y --no-install-recommends g++ cmake ninja-build libboost-dev libgtest-dev libpq-dev ca-certificates && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY . .
RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j 2 && ctest --test-dir build --output-on-failure
FROM debian:trixie-slim
RUN apt-get update && apt-get install -y --no-install-recommends libpq5 ca-certificates && rm -rf /var/lib/apt/lists/* && useradd --system --uid 10001 app
COPY --from=build /app/build/task_server /usr/local/bin/task_server
USER app
EXPOSE 8080
CMD ["task_server"]
