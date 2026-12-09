#define _WIN32_WINNT 0x0A00          // must be BEFORE httplib.h
#include "httplib.h"
#include <iostream>
#include <mutex>
#include <random>
#include <unordered_map> 
#include "server.h"
#include "service.h"
#include "ExpenseStack.h"

// ---------- who is logged in right now ----------
struct Session {
    Person* who = nullptr;       // points at the person inside your hash table
    ExpenseStack undo;           // THIS user's own undo stack
};

static std::unordered_map<std::string, Session> sessions;   // token -> Session (a hash table)
static std::mutex dataLock;                                  // one lock for all shared data

// ---------- helpers ----------
static std::string makeToken() {
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    const char* hex = "0123456789abcdef";
    std::string t;
    for (int i = 0; i < 32; i++) t += hex[gen() % 16];
    return t;
}

static std::string jsonEscape(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if ((unsigned char)c < 32) out += ' ';
        else out += c;
    }
    return out;
}

static void sendError(httplib::Response& res, int status, const std::string& message) {
    res.status = status;
    res.set_content("{\"ok\":false,\"error\":\"" + jsonEscape(message) + "\"}", "application/json");
}

// Call ONLY while holding dataLock. Returns nullptr if the token is missing or unknown.
static Session* findSession(const httplib::Request& req) {
    std::string token = req.get_header_value("X-Token");
    auto it = sessions.find(token);
    if (it == sessions.end()) return nullptr;
    return &it->second;
}

// ---------- the server ----------
void runServer(PeopleTable& people, ExpenseArray& expenses) {
    httplib::Server server;

    // POST /api/login   (username, password)  ->  token
    server.Post("/api/login", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        std::string username = req.get_param_value("username");
        std::string password = req.get_param_value("password");

        Person* who = authenticate(people, username, password);
        if (who == nullptr) { sendError(res, 401, "Invalid username or password"); return; }

        std::string token = makeToken();
        sessions[token].who = who;

        res.set_content("{\"ok\":true,\"token\":\"" + token + "\",\"username\":\"" + jsonEscape(who->username)
            + "\",\"role\":\"" + roleName(who->role) + "\"}", "application/json");
        });

    // POST /api/logout
    server.Post("/api/logout", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        sessions.erase(req.get_header_value("X-Token"));     // also destroys that user's undo stack
        res.set_content("{\"ok\":true}", "application/json");
        });

    // GET /api/me   -> who am I?
    server.Get("/api/me", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }
        res.set_content("{\"ok\":true,\"username\":\"" + jsonEscape(s->who->username)
            + "\",\"role\":\"" + roleName(s->who->role) + "\"}", "application/json");
        });

    // serve the web page files from the "www" folder
    if (!server.set_mount_point("/", "./www")) std::cout << "WARNING: could not find the www folder\n";

    std::cout << "TrustTree server running at http://localhost:8080\n";
    server.listen("0.0.0.0", 8080);
}