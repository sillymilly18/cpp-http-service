#pragma once
#include "task_service/tasks.hpp"
#include <boost/beast/http.hpp>
namespace task_service {
namespace http = boost::beast::http;
using Request = http::request<http::string_body>;
using Response = http::response<http::string_body>;
Response route(const Request& req, IRepository& db);
}
