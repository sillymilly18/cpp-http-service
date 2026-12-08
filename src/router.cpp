#include "task_service/router.hpp"
#include <boost/json.hpp>
#include <charconv>
#include <string_view>
namespace task_service {
namespace {
Response reply(const Request& req, http::status status, std::string body) {
    Response res{status, req.version()};
    res.set(http::field::server, "cpp-http-service/1.0");
    res.set(http::field::content_type, "application/json; charset=utf-8");
    res.keep_alive(req.keep_alive());
    res.body() = std::move(body);
    res.prepare_payload();
    return res;
}
Response err(const Request& req, http::status status, const std::string& message) {
    return reply(req,status,"{\"error\":"+json_escape(message)+"}");
}
std::optional<boost::json::object> parse_body(const std::string& body) {
    boost::system::error_code ec;
    auto parsed=boost::json::parse(body,ec);
    if(ec||!parsed.is_object()) return std::nullopt;
    return parsed.as_object();
}
bool valid_title(const std::string& title) {
    return !title.empty() && title.size() <= 200 && title.find_first_not_of(" \t\r\n") != std::string::npos;
}
std::optional<std::int64_t> id_from(const std::string& path) {
    if(path.rfind("/tasks/",0) != 0) return std::nullopt;
    std::string s=path.substr(7);
    if(s.empty()) return std::nullopt;
    std::int64_t id=0;
    auto [p,e] = std::from_chars(s.data(),s.data()+s.size(),id);
    if(e != std::errc{} || p != s.data()+s.size() || id <= 0) return std::nullopt;
    return id;
}
std::optional<std::string> title_field(const boost::json::object& object) {
    auto value=object.if_contains("title");
    if(!value||!value->is_string())return std::nullopt;
    const auto& s=value->as_string();
    return std::string(s.data(),s.size());
}
}
Response route(const Request& req, IRepository& db) {
    try {
        std::string path(req.target());
        if(path == "/health" && req.method() == http::verb::get)
            return reply(req,http::status::ok,"{\"status\":\"ok\"}");
        if(path == "/tasks") {
            if(req.method() == http::verb::get) return reply(req,http::status::ok,tasks_json(db.list()));
            if(req.method() == http::verb::post) {
                auto json=parse_body(req.body());
                if(!json) return err(req,http::status::bad_request,"expected a JSON object");
                auto title=title_field(*json);
                if(!title||!valid_title(*title)) return err(req,http::status::bad_request,"title must be a nonblank string of at most 200 bytes");
                return reply(req,http::status::created,task_json(db.create(*title)));
            }
            return err(req,http::status::method_not_allowed,"method not allowed");
        }
        if(auto id = id_from(path)) {
            if(req.method() == http::verb::get) {
                auto value=db.get(*id);
                return value ? reply(req,http::status::ok,task_json(*value)) : err(req,http::status::not_found,"task not found");
            }
            if(req.method() == http::verb::patch) {
                auto json=parse_body(req.body());
                if(!json) return err(req,http::status::bad_request,"expected a JSON object");
                TaskUpdate patch;
                if(json->contains("title")) {
                    auto title=title_field(*json);
                    if(!title||!valid_title(*title)) return err(req,http::status::bad_request,"invalid title");
                    patch.title=*title;
                }
                if(const auto* done=json->if_contains("done")) {
                    if(!done->is_bool()) return err(req,http::status::bad_request,"done must be a boolean");
                    patch.done=done->as_bool();
                }
                if(!patch.title && !patch.done) return err(req,http::status::bad_request,"no fields to update");
                auto value=db.update(*id,patch);
                return value ? reply(req,http::status::ok,task_json(*value)) : err(req,http::status::not_found,"task not found");
            }
            if(req.method() == http::verb::delete_) {
                return db.remove(*id) ? reply(req,http::status::ok,"{\"deleted\":true}") : err(req,http::status::not_found,"task not found");
            }
            return err(req,http::status::method_not_allowed,"method not allowed");
        }
        return err(req,http::status::not_found,"route not found");
    } catch(const std::exception&) {
        return err(req,http::status::internal_server_error,"internal server error");
    }
}
}
