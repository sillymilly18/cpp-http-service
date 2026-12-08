#include "task_service/postgres_repository.hpp"
#include "task_service/router.hpp"
#include <boost/asio.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <cstdlib>
#include <iostream>
#include <thread>
namespace net=boost::asio;
namespace beast=boost::beast;
using tcp=net::ip::tcp;
using namespace task_service;
namespace {
void session(tcp::socket socket, IRepository& db) {
    beast::tcp_stream stream(std::move(socket));
    try {
        beast::flat_buffer buffer;
        for (int n=0;n<100;n++) {
            Request req;
            http::request_parser<http::string_body> parser;
            parser.body_limit(64*1024);
            boost::system::error_code ec;
            stream.expires_after(std::chrono::seconds(15));
            http::read(stream,buffer,parser,ec);
            if (ec == http::error::end_of_stream || ec == net::error::eof) break;
            if (ec) break;
            req=parser.release();
            auto res=route(req,db);
            const bool keep=res.keep_alive();
            stream.expires_after(std::chrono::seconds(15));
            http::write(stream,res,ec);
            if (ec || !keep) break;
        }
        boost::system::error_code ec;
        stream.socket().shutdown(tcp::socket::shutdown_both,ec);
    } catch (const std::exception& e) { std::cerr << "Session error: " << e.what() << '\n'; }
}
int env_int(const char* key,int fallback) { if(const char* v=std::getenv(key)) {try{return std::stoi(v);}catch(...) {}} return fallback; }
}
int main() {
    try {
        const char* url=std::getenv("DATABASE_URL");
        if (!url) { std::cerr << "DATABASE_URL is required\n"; return 2; }
        PostgresRepository db(url); db.migrate();
        const int port=env_int("PORT",8080);
        const int workers=std::max(2,env_int("WORKERS",4));
        net::io_context ctx(1);
        tcp::acceptor acceptor(ctx,{tcp::v4(),static_cast<unsigned short>(port)});
        net::thread_pool pool(workers);
        std::cout << "Listening on 0.0.0.0:" << port << " with " << workers << " workers\n";
        for (;;) {
            tcp::socket socket(ctx);
            acceptor.accept(socket);
            net::post(pool,[s=std::move(socket),&db]()mutable{session(std::move(s),db);});
        }
    } catch (const std::exception& e) { std::cerr << "Fatal: " << e.what() << '\n';return 1; }
}
