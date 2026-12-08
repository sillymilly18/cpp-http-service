#include "task_service/postgres_repository.hpp"
#include <libpq-fe.h>
#include <memory>
#include <stdexcept>
#include <utility>
namespace task_service {
namespace {
using Connection = std::unique_ptr<PGconn, decltype(&PQfinish)>;
using Result = std::unique_ptr<PGresult, decltype(&PQclear)>;
Connection connect(const std::string& connstr) {
    Connection conn(PQconnectdb(connstr.c_str()), PQfinish);
    if (!conn || PQstatus(conn.get()) != CONNECTION_OK) throw std::runtime_error("PostgreSQL connection failed: " + std::string(conn ? PQerrorMessage(conn.get()) : "allocation error"));
    return conn;
}
Result run(PGconn* conn, const char* query, const std::vector<std::string>& values = {}) {
    std::vector<const char*> args;
    for (const auto& s : values) args.push_back(s.c_str());
    Result r(PQexecParams(conn, query, static_cast<int>(args.size()), nullptr, args.data(), nullptr, nullptr, 0), PQclear);
    if (!r || (PQresultStatus(r.get()) != PGRES_TUPLES_OK && PQresultStatus(r.get()) != PGRES_COMMAND_OK))
        throw std::runtime_error("PostgreSQL query failed: " + std::string(PQerrorMessage(conn)));
    return r;
}
Task parse(PGresult* r, int index) { return {std::stoll(PQgetvalue(r,index,0)), PQgetvalue(r,index,1), std::string(PQgetvalue(r,index,2)) == "t"}; }
}
PostgresRepository::PostgresRepository(std::string connection_string) : connection_string_(std::move(connection_string)) {}
void PostgresRepository::migrate() {
    auto conn = connect(connection_string_);
    run(conn.get(), "CREATE TABLE IF NOT EXISTS tasks (id BIGSERIAL PRIMARY KEY, title TEXT NOT NULL CHECK (char_length(title) BETWEEN 1 AND 200), done BOOLEAN NOT NULL DEFAULT FALSE)");
}
std::vector<Task> PostgresRepository::list() {
    auto conn = connect(connection_string_);
    auto r = run(conn.get(), "SELECT id, title, done FROM tasks ORDER BY id");
    std::vector<Task> tasks; tasks.reserve(PQntuples(r.get()));
    for (int i=0; i<PQntuples(r.get()); ++i) tasks.push_back(parse(r.get(),i));
    return tasks;
}
std::optional<Task> PostgresRepository::get(std::int64_t id) {
    auto conn = connect(connection_string_);
    auto r = run(conn.get(), "SELECT id,title,done FROM tasks WHERE id=$1", {std::to_string(id)});
    if (PQntuples(r.get()) == 0) return std::nullopt;
    return parse(r.get(),0);
}
Task PostgresRepository::create(const std::string& title) {
    auto conn = connect(connection_string_);
    auto r = run(conn.get(), "INSERT INTO tasks(title) VALUES($1) RETURNING id,title,done", {title});
    return parse(r.get(),0);
}
std::optional<Task> PostgresRepository::update(std::int64_t id, const TaskUpdate& patch) {
    auto conn = connect(connection_string_);
    auto r = run(conn.get(), "UPDATE tasks SET title=CASE WHEN $4='1' THEN $2 ELSE title END,done=CASE WHEN $5='1' THEN $3::boolean ELSE done END WHERE id=$1 RETURNING id,title,done",
       {std::to_string(id), patch.title.value_or(""), patch.done.value_or(false) ? "true" : "false", patch.title ? "1" : "0", patch.done ? "1" : "0"});
    if (PQntuples(r.get()) == 0) return std::nullopt;
    return parse(r.get(),0);
}
bool PostgresRepository::remove(std::int64_t id) {
    auto conn = connect(connection_string_);
    auto r = run(conn.get(), "DELETE FROM tasks WHERE id=$1 RETURNING id", {std::to_string(id)});
    return PQntuples(r.get()) != 0;
}
}
