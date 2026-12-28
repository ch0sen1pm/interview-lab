#include <httplib.h>

#include <cstdio>

int main() {
    httplib::Server server;

    server.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("ok", "text/plain");
    });

    std::printf("interview_http listening on http://127.0.0.1:8080\n");
    server.listen("127.0.0.1", 8080);

    return 0;
}