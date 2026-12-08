#include "task_service/tasks.hpp"
#include <algorithm>
#include <cstdio>
#include <sstream>
namespace task_service {
std::vector<Task> MemoryRepository::list() {
    std::lock_guard lock(mutex_);
    std::vector<Task> result;
    for (const auto& [id, task] : data_) { (void)id; result.push_back(task); }
    std::sort(result.begin(), result.end(), [](const Task& a, const Task& b){ return a.id < b.id; });
    return result;
}
std::optional<Task> MemoryRepository::get(std::int64_t id) {
    std::lock_guard lock(mutex_);
    if (auto it = data_.find(id); it != data_.end()) return it->second;
    return std::nullopt;
}
Task MemoryRepository::create(const std::string& title) {
    std::lock_guard lock(mutex_);
    Task task{next_++, title, false}; data_.emplace(task.id, task); return task;
}
std::optional<Task> MemoryRepository::update(std::int64_t id, const TaskUpdate& patch) {
    std::lock_guard lock(mutex_);
    auto it = data_.find(id); if (it == data_.end()) return std::nullopt;
    if (patch.title) it->second.title = *patch.title;
    if (patch.done) it->second.done = *patch.done;
    return it->second;
}
bool MemoryRepository::remove(std::int64_t id) { std::lock_guard lock(mutex_); return data_.erase(id) != 0; }
std::string json_escape(const std::string& s) {
    std::string out = "\""; out.reserve(s.size() + 8);
    constexpr char hexdigits[] = "0123456789abcdef";
    for (unsigned char c : s) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) { out += "\\u00"; out += hexdigits[c >> 4]; out += hexdigits[c & 15]; }
            else out += static_cast<char>(c);
        }
    }
    return out + '"';
}
std::string task_json(const Task& t) { return "{\"id\":" + std::to_string(t.id) + ",\"title\":" + json_escape(t.title) + ",\"done\":" + (t.done ? "true" : "false") + "}"; }
std::string tasks_json(const std::vector<Task>& tasks) {
    std::string out = "[";
    for (const Task& task : tasks) { if (out.size() > 1) out += ","; out += task_json(task); }
    return out + "]";
}
}
