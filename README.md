# TaskFlow API — C++20 HTTP service

[![CI](https://github.com/sillymilly18/cpp-http-service/actions/workflows/ci.yml/badge.svg)](https://github.com/sillymilly18/cpp-http-service/actions/workflows/ci.yml)

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white) ![Boost.Beast](https://img.shields.io/badge/Boost-Beast-24346F) ![PostgreSQL](https://img.shields.io/badge/PostgreSQL-17-336791?logo=postgresql) [![CI](https://github.com/sillymilly18/cpp-http-service/actions/workflows/ci.yml/badge.svg)](https://github.com/sillymilly18/cpp-http-service/actions/workflows/ci.yml)

**A small, complete HTTP backend in modern C++.** Focus: request lifecycle, concurrency, error handling, relational persistence and testability. Not a production-ready public-facing service.

## At a glance

| Capability   | Implementation                                                                              |
| ------------ | ------------------------------------------------------------------------------------------- |
| HTTP server  | Boost.Beast + Boost.JSON, HTTP/1.1, keep-alive, 15-second I/O timeouts                      |
| Concurrency  | Boost.Asio fixed worker thread pool (configurable `WORKERS`)                                |
| API          | JSON CRUD for tasks, health endpoint, typed status codes                                    |
| Storage      | PostgreSQL via `libpq`, parameterized SQL                                                   |
| Architecture | `IRepository` interface, memory test implementation, PostgreSQL implementation, HTTP router |
| Build        | CMake, GCC/Clang, C++20                                                                     |
| Tests        | CTest + optional GoogleTest unit tests for route and repository behavior                    |
| Deployment   | Multi-stage Docker image, Docker Compose, GitHub Actions                                    |

## Architecture

```mermaid
flowchart LR
    A[HTTP client] --> B[Boost.Beast TCP session]
    B --> C[Asio worker pool]
    C --> D[HTTP router]
    D --> E[IRepository]
    E --> F[PostgreSQL repository]
    E --> G[In-memory repository for tests]
    F --> H[(PostgreSQL)]
```

The PostgreSQL repository creates a database connection per operation rather than sharing a single unsafe connection across workers. For a real production load, a connection pool should replace that simpler design.

## Quick start: Docker Compose

```bash
docker compose up --build
# api: http://localhost:8080
```

The container starts only after PostgreSQL passes its readiness probe. The application creates the `tasks` table on startup. The database uses a named volume.

```bash
curl http://localhost:8080/health
# {"status":"ok"}

curl -i -X POST http://localhost:8080/tasks \
  -H 'Content-Type: application/json' \
  -d '{"title":"Prepare for C++ internship"}'
# HTTP/1.1 201 Created
# {"id":1,"title":"Prepare for C++ internship","done":false}

curl http://localhost:8080/tasks
curl -X PATCH http://localhost:8080/tasks/1 \
  -H 'Content-Type: application/json' -d '{"done":true}'
curl -X DELETE http://localhost:8080/tasks/1
```

### API reference

| Method | Route         | Request body                                      | Response               |
| ------ | ------------- | ------------------------------------------------- | ---------------------- |
| GET    | `/health`     | —                                                 | `200` health JSON      |
| GET    | `/tasks`      | —                                                 | `200` task array       |
| POST   | `/tasks`      | `{ "title": "..." }`                              | `201` task             |
| GET    | `/tasks/{id}` | —                                                 | `200` task or `404`    |
| PATCH  | `/tasks/{id}` | `{ "title": "..." }`, `{ "done": true }`, or both | `200` task or `404`    |
| DELETE | `/tasks/{id}` | —                                                 | `200` deleted or `404` |

Validation rejects blank task titles and titles longer than 200 bytes. HTTP request body limit: 64 KiB. Malformed JSON and missing required fields return `400`; unknown routes return `404`.

## Native build and tests

Dependencies: C++20 compiler, CMake >= 3.20, Boost headers (Beast/Asio/JSON), PostgreSQL client development files (`libpq`), and pthreads.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
# After starting the API and PostgreSQL:
python3 scripts/smoke.py
```

If PostgreSQL is already running:

```bash
export DATABASE_URL='postgresql://tasks:local-dev-only@localhost:5432/tasks'
PORT=8080 WORKERS=4 ./build/task_server
```

Sanitizer build (Linux/Clang or GCC):

```bash
cmake -S . -B build-asan -DENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

## Verification

Local checks completed on 8 December 2026 on macOS with Docker:

| Check                                 | Observed result                                 |
| ------------------------------------- | ----------------------------------------------- |
| `GET /health`                         | HTTP 200                                        |
| Task create/read/update/delete        | HTTP 201/200 and expected data                  |
| Invalid JSON and blank title          | HTTP 400                                        |
| PostgreSQL container restart          | Previously created task retained                |
| Docker build-stage CTest              | 2/2 suites passed (`task_tests`, `gtest_suite`) |
| 50 GET requests, up to 10 concurrent  | 50 HTTP 200 responses                           |
| 50 POST requests, up to 10 concurrent | 50 HTTP 201 responses, 50 new tasks present     |

These are functional and small-scale concurrency checks, not a production load benchmark. GitHub Actions also runs CTest, an end-to-end PostgreSQL smoke test, and a concurrent request check. CI status is shown by the badge above.

## What I would improve next

- Connection pooling and graceful signal-based shutdown.
- JSON schema validation and rejecting non-JSON `Content-Type`.
- Integration tests against a temporary PostgreSQL instance and concurrent load benchmarks.
- Request IDs, structured logs, metrics and tracing.
- Optional TLS, authentication and rate limits for public exposure.

**Security note:** the Compose credentials are for local development only. Do not expose this service to the public internet as-is.

## License

MIT. See [LICENSE](LICENSE).
