#define _WIN32_WINNT 0x0601
#define ASIO_STANDALONE
#define CROW_MAIN
#define CROW_ENABLE_SSL // 1. CRITICAL: Enables SSL/WSS support

#include <asio.hpp>
#include <asio/ip/tcp.hpp>

// --- BRIDGE FOR NEW ASIO VERSION ---
namespace asio {
    using io_service = io_context;
    namespace ip {
        class address_bridge : public address {
        public:
            static address from_string(const std::string& s) { return make_address(s); }
        };
    }
}
inline void post(asio::io_context* io, std::function<void()> handler) { asio::post(*io, handler); }
// -----------------------------------

#include "crow_all.h"
#include <set>
#include <mutex>
#include <fstream>
#include <sstream>

std::set<crow::websocket::connection*> users;
std::mutex mtx;

int main() {
    crow::SimpleApp app;

    // ... Keep your exact CROW_ROUTE(app, "/") and websocket routes here ...

    // 2. CRITICAL: Configure SSL Certificates so GitHub Pages can connect
    app.bindaddr("0.0.0.0")
       .port(35256)
       .ssl_file("server.crt", "server.key") // Provide your certificate files here
       .run();
}
