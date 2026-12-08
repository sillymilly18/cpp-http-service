#pragma once
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
namespace task_service {
struct Task { std::int64_t id; std::string title; bool done; };
struct TaskUpdate { std::optional<std::string> title; std::optional<bool> done; };
class IRepository {
public:
    virtual ~IRepository() = default;
    virtual std::vector<Task> list() = 0;
    virtual std::optional<Task> get(std::int64_t id) = 0;
    virtual Task create(const std::string& title) = 0;
    virtual std::optional<Task> update(std::int64_t id, const TaskUpdate& patch) = 0;
    virtual bool remove(std::int64_t id) = 0;
};
class MemoryRepository final : public IRepository {
    std::mutex mutex_;
    std::unordered_map<std::int64_t, Task> data_;
    std::int64_t next_ = 1;
public:
    std::vector<Task> list() override;
    std::optional<Task> get(std::int64_t id) override;
    Task create(const std::string& title) override;
    std::optional<Task> update(std::int64_t id, const TaskUpdate& patch) override;
    bool remove(std::int64_t id) override;
};
std::string json_escape(const std::string& s);
std::string task_json(const Task& t);
std::string tasks_json(const std::vector<Task>& t);
}
