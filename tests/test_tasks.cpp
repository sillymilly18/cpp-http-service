#include "task_service/router.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>
using namespace task_service;
Request request(http::verb method,const std::string& target,const std::string& body="") {
    Request r{method,target,11};r.set(http::field::host,"localhost");r.body()=body;r.prepare_payload();return r;
}
int main() {
    MemoryRepository repo;
    assert(route(request(http::verb::get,"/tasks"),repo).body()=="[]");
    assert(route(request(http::verb::post,"/tasks","{"),repo).result()==http::status::bad_request);
    assert(route(request(http::verb::post,"/tasks","{\"title\":\"\"}"),repo).result()==http::status::bad_request);
    assert(route(request(http::verb::post,"/tasks","{\"title\":12}"),repo).result()==http::status::bad_request);
    auto created=route(request(http::verb::post,"/tasks","{\"title\":\"Test task\"}"),repo);
    assert(created.result()==http::status::created && created.body().find("Test task")!=std::string::npos);
    assert(repo.list().size()==1);
    auto update=route(request(http::verb::patch,"/tasks/1","{\"done\":true}"),repo);
    assert(update.result()==http::status::ok && update.body().find("true")!=std::string::npos);
    assert(route(request(http::verb::patch,"/tasks/1","{\"done\":\"true\"}"),repo).result()==http::status::bad_request);
    auto retitle=route(request(http::verb::patch,"/tasks/1","{\"title\":\"New title\"}"),repo);
    assert(retitle.body().find("New title") != std::string::npos);
    assert(repo.get(1)->done);
    assert(route(request(http::verb::get,"/tasks/999"),repo).result()==http::status::not_found);
    assert(route(request(http::verb::delete_,"/tasks/1"),repo).result()==http::status::ok);
    assert(route(request(http::verb::delete_,"/tasks/1"),repo).result()==http::status::not_found);
    assert(json_escape("a\"\\\n\x01")=="\"a\\\"\\\\\\n\\u0001\"");
    std::cout << "Task API tests passed\n";
}
