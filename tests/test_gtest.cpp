#include "task_service/router.hpp"
#include <gtest/gtest.h>
#include <thread>
using namespace task_service;
namespace {
Request req(http::verb method,const std::string& path,const std::string& json="") {
    Request r{method,path,11};r.body()=json;r.prepare_payload();return r;
}
}
TEST(TaskApi, FullCrudLifecycle) {
    MemoryRepository repo;
    auto create=route(req(http::verb::post,"/tasks",R"({"title":"Study C++"})"),repo);
    EXPECT_EQ(create.result(),http::status::created);
    EXPECT_EQ(repo.list().size(),1u);
    auto patch=route(req(http::verb::patch,"/tasks/1",R"({"done":true})"),repo);
    EXPECT_EQ(patch.result(),http::status::ok);
    ASSERT_TRUE(repo.get(1).has_value());
    EXPECT_TRUE(repo.get(1)->done);
    EXPECT_EQ(route(req(http::verb::delete_,"/tasks/1"),repo).result(),http::status::ok);
    EXPECT_EQ(route(req(http::verb::get,"/tasks/1"),repo).result(),http::status::not_found);
}
TEST(TaskApi, StrictValidation) {
    MemoryRepository repo;
    EXPECT_EQ(route(req(http::verb::post,"/tasks",R"({"title":12})"),repo).result(),http::status::bad_request);
    EXPECT_EQ(route(req(http::verb::post,"/tasks",R"({"title":"  "})"),repo).result(),http::status::bad_request);
    repo.create("a");
    EXPECT_EQ(route(req(http::verb::patch,"/tasks/1",R"({"done":"true"})"),repo).result(),http::status::bad_request);
}
TEST(TaskRepository, ConcurrentCreates) {
    MemoryRepository repo;
    std::vector<std::thread> writers;
    for(int i=0;i<4;i++)writers.emplace_back([&repo](){for(int j=0;j<100;j++)repo.create("task");});
    for(auto& thread:writers)thread.join();
    EXPECT_EQ(repo.list().size(),400u);
}
