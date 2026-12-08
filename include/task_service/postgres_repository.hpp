#pragma once
#include "task_service/tasks.hpp"
namespace task_service {
class PostgresRepository final : public IRepository {
    std::string connection_string_;
public:
    explicit PostgresRepository(std::string connection_string);
    void migrate();
    std::vector<Task> list() override;
    std::optional<Task> get(std::int64_t id) override;
    Task create(const std::string& title) override;
    std::optional<Task> update(std::int64_t id, const TaskUpdate& patch) override;
    bool remove(std::int64_t id) override;
};
}
