#define _WIN32_WINNT 0x0601
#define ASIO_STANDALONE
#define CROW_MAIN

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
// This helper allows "io_service->post" to work on "io_context"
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

    CROW_ROUTE(app, "/")([]() {
        std::ifstream in("index.html", std::ios::in | std::ios::binary);
        if (in) {
            std::ostringstream contents;
            contents << in.rdbuf();
            return crow::response(contents.str());
        } else {
            return crow::response(404, "index.html not found");
        }
    });

    // In this version of Crow, you MUST pass &app to .websocket()
    CROW_ROUTE(app, "/chat")
    .websocket(&app) 
    .onopen([&](crow::websocket::connection& conn) {
        std::lock_guard<std::mutex> _(mtx);
        users.insert(&conn);
        conn.send_text("System: Connected to chat server.");
        
        // Load and send message history
        std::ifstream in("chat_history.txt");
        if (in.is_open()) {
            std::string line;
            while(std::getline(in, line)) {
                conn.send_text(line);
            }
        }

        // Broadcast current user count
        std::string statusMsg = "[STATUS:" + std::to_string(users.size()) + "]";
        for (auto u : users) {
            u->send_text(statusMsg);
        }
    })
    .onmessage([&](crow::websocket::connection& /*conn*/, const std::string& data, bool is_binary) {
        std::lock_guard<std::mutex> _(mtx);
        
        // Append message to history file
        std::ofstream out("chat_history.txt", std::ios::app);
        if (out.is_open()) {
            out << data << "\n";
        }

        // Broadcast to all connected users
        for (auto user : users) {
            user->send_text(data);
        }
    })
    .onclose([&](crow::websocket::connection& conn, const std::string& reason, uint16_t code) {
        std::lock_guard<std::mutex> _(mtx);
        users.erase(&conn);
        
        // Broadcast new user count
        std::string statusMsg = "[STATUS:" + std::to_string(users.size()) + "]";
        for (auto u : users) {
            u->send_text(statusMsg);
        }
    });

    app.bindaddr("0.0.0.0").port(35256).run();
}
