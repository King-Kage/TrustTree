#define _WIN32_WINNT 0x0A00
#include "httplib.h"
#include <algorithm>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <random>
#include <sstream>
#include <unordered_map>
#include "server.h"
#include "service.h"
#include "ExpenseStack.h"
#include "permissions.h"
#include "parsing.h"
#include "textManip.h"

// ---------- who is logged in right now ----------
struct Session {
    Person* who = nullptr;       // points at the person inside your hash table
    ExpenseStack undo;           // THIS user's own undo stack
};

static std::unordered_map<std::string, Session> sessions;   // token -> Session (a hash table)
static std::mutex dataLock;                                  // one lock for all shared data

// ---------- DEV Treasury (Whole Savings, Active In-Use, Zakat & Monthly Income) ----------
struct Treasury {
    bool configured = false;
    std::string mode = "split";          // "split" or "whole"
    long long wholeSavings = 0;          // total savings entered by DEV
    long long activeInUse = 0;           // cash kept ready for daily/monthly use
    long long zakatObliged = 0;          // savings subject to 2.5% annual Zakat
    long long nonZakatReserve = 0;       // reserved / NOT Zakat-obliged
    long long monthlyIncome = 0;         // recurring monthly inflow
};

static Treasury vaultTreasury;

static long long parseMoneyLL(const std::string& raw, long long fallback = 0) {
    std::string s = trim(raw);
    if (s.empty()) return fallback;
    try {
        long long v = std::stoll(s);
        return v < 0 ? 0 : v;
    } catch (...) {
        return fallback;
    }
}

static bool isCurrentMonth(const std::string& dmy) {
    int d = 0, m = 0, y = 0;
    if (std::sscanf(dmy.c_str(), "%d/%d/%d", &d, &m, &y) != 3) return false;
    std::time_t t = std::time(nullptr);
    std::tm lt{};
    localtime_s(&lt, &t);
    return (m == lt.tm_mon + 1) && (y == lt.tm_year + 1900);
}

// ---------- CSV Save-on-Change (Persistence!) ----------
// Keeps data/expenses.csv and data/users.csv in the EXACT format loader.cpp expects.
static std::string csvSafe(std::string s) {
    for (char& c : s) if (c == ',' || c == '\n' || c == '\r') c = ' ';
    return s;
}

static void saveExpensesCsv(const ExpenseArray& expenses) {
    std::ofstream out("data/expenses.csv", std::ios::trunc);
    if (!out.is_open()) return;
    out << "id,date,category,description,amount,owner\n";
    for (int i = 0; i < expenses.count(); i++) {
        const Expense& e = expenses.getExpense(i);
        out << e.id << ","
            << e.date.GetDate() << ","
            << csvSafe(e.category) << ","
            << csvSafe(e.description) << ","
            << e.amount << ","
            << csvSafe(e.owner) << "\n";
    }
}

static void saveUsersCsv(const PeopleTable& people) {
    std::ofstream out("data/users.csv", std::ios::trunc);
    if (!out.is_open()) return;
    out << "username,password,role,appointedBy\n";
    people.forEach([&](const Person& p) {
        out << csvSafe(p.username) << ","
            << csvSafe(p.password) << ","
            << roleName(p.role) << ","
            << csvSafe(p.appointedBy) << "\n";
    });
}

static void saveTreasuryCsv() {
    std::ofstream out("data/treasury.csv", std::ios::trunc);
    if (!out.is_open()) return;
    out << "configured,mode,wholeSavings,activeInUse,zakatObliged,nonZakatReserve,monthlyIncome\n";
    out << (vaultTreasury.configured ? 1 : 0) << ","
        << csvSafe(vaultTreasury.mode) << ","
        << vaultTreasury.wholeSavings << ","
        << vaultTreasury.activeInUse << ","
        << vaultTreasury.zakatObliged << ","
        << vaultTreasury.nonZakatReserve << ","
        << vaultTreasury.monthlyIncome << "\n";
}

static void loadTreasuryCsv() {
    std::ifstream in("data/treasury.csv");
    if (!in.is_open()) return;
    std::string header, line;
    std::getline(in, header);
    if (!std::getline(in, line) || line.empty()) return;
    std::stringstream ss(line);
    std::string f[7];
    for (int i = 0; i < 7; i++) std::getline(ss, f[i], ',');
    vaultTreasury.configured = (trim(f[0]) == "1");
    vaultTreasury.mode = trim(f[1]).empty() ? "split" : trim(f[1]);
    vaultTreasury.wholeSavings = parseMoneyLL(f[2], 0);
    vaultTreasury.activeInUse = parseMoneyLL(f[3], 0);
    vaultTreasury.zakatObliged = parseMoneyLL(f[4], 0);
    vaultTreasury.nonZakatReserve = parseMoneyLL(f[5], 0);
    vaultTreasury.monthlyIncome = parseMoneyLL(f[6], 0);
}

// ---------- helpers ----------
static std::string makeToken() {
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    const char* hex = "0123456789abcdef";
    std::string t;
    for (int i = 0; i < 32; i++) t += hex[gen() % 16];
    return t;
}

static std::string fmtDouble(double v, int precision = 2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << v;
    return oss.str();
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

static std::string expenseToJson(const Expense& e) {
    std::string itemsJson;
    for (size_t i = 0; i < e.items.size(); i++) {
        if (i > 0) itemsJson += ",";
        itemsJson += "{\"name\":\"" + jsonEscape(e.items[i].name) + "\",\"price\":" + std::to_string(e.items[i].price) + "}";
    }

    return "{\"id\":" + std::to_string(e.id)
        + ",\"date\":\"" + e.date.GetDate() + "\""
        + ",\"category\":\"" + jsonEscape(e.category) + "\""
        + ",\"description\":\"" + jsonEscape(e.description) + "\""
        + ",\"amount\":" + std::to_string(e.amount)
        + ",\"owner\":\"" + jsonEscape(e.owner) + "\""
        + ",\"location\":\"" + jsonEscape(e.location) + "\""
        + ",\"lat\":" + fmtDouble(e.lat, 5)
        + ",\"lng\":" + fmtDouble(e.lng, 5)
        + ",\"items\":[" + itemsJson + "]}";
}

static std::string treeNodeToJson(const Person* node) {
    if (node == nullptr) return "null";
    std::string kids;
    for (int i = 0; i < node->childCount; i++) {
        if (i > 0) kids += ",";
        kids += treeNodeToJson(node->children[i]);
    }
    return "{\"username\":\"" + jsonEscape(node->username)
        + "\",\"role\":\"" + roleName(node->role)
        + "\",\"children\":[" + kids + "]}";
}

static std::string mstToJson(const MSTResult& r, const std::vector<GraphNode>& nodes) {
    std::string edgesJson;
    for (size_t i = 0; i < r.edges.size(); i++) {
        if (i > 0) edgesJson += ",";
        const GraphEdge& e = r.edges[i];
        edgesJson += "{\"from\":\"" + jsonEscape(nodes[e.from].name)
            + "\",\"to\":\"" + jsonEscape(nodes[e.to].name)
            + "\",\"weight\":" + fmtDouble(e.weight, 1) + "}";
    }
    std::string orderJson;
    for (size_t i = 0; i < r.order.size(); i++) {
        if (i > 0) orderJson += ",";
        orderJson += "\"" + jsonEscape(r.order[i]) + "\"";
    }
    return ",\"connected\":" + std::string(r.connected ? "true" : "false")
        + ",\"totalDistance\":" + fmtDouble(r.totalDistance, 1)
        + ",\"edges\":[" + edgesJson + "]"
        + ",\"order\":[" + orderJson + "]";
}

static void sendOk(httplib::Response& res, const std::string& extra = "") {
    res.set_content("{\"ok\":true" + extra + "}", "application/json");
}

// ---------- the server ----------
void runServer(PeopleTable& people, ExpenseArray& expenses, CategoryList& categories,
    LocationGraph& graph, Person* root) {
    loadTreasuryCsv(); // restore saved Treasury/Zakat settings on startup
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
        sessions.erase(req.get_header_value("X-Token"));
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

    // GET /api/expenses : expenses this person is allowed to see
    server.Get("/api/expenses", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }

        std::string list;
        for (int i = 0; i < expenses.count(); i++) {
            const Expense& e = expenses.getExpense(i);
            if (!canAccess(*s->who, e)) continue;
            if (!list.empty()) list += ",";
            list += expenseToJson(e);
        }
        sendOk(res, ",\"expenses\":[" + list + "]");
    });

    // POST /api/expenses/add : owner, date, category, description, amount, location, items, lat, lng
    server.Post("/api/expenses/add", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }

        Expense created;
        std::string error;
        if (!addExpenseService(*s->who, expenses, people, categories, graph,
            req.get_param_value("owner"), req.get_param_value("date"),
            req.get_param_value("category"), req.get_param_value("description"),
            req.get_param_value("amount"), req.get_param_value("location"),
            req.get_param_value("items"), req.get_param_value("lat"),
            req.get_param_value("lng"), created, error)) {
            sendError(res, 400, error);
            return;
        }
        saveExpensesCsv(expenses);
        sendOk(res, ",\"expense\":" + expenseToJson(created));
    });

    // POST /api/expenses/edit
    server.Post("/api/expenses/edit", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }

        int id = 0;
        if (!parseAmount(req.get_param_value("id"), id)) { sendError(res, 400, "the id must be a whole number"); return; }

        Expense updated;
        std::string error;
        if (!editExpenseService(*s->who, expenses, categories, graph, id,
            req.get_param_value("date"), req.get_param_value("category"),
            req.get_param_value("description"), req.get_param_value("amount"),
            req.get_param_value("location"), req.get_param_value("items"),
            updated, error)) {
            sendError(res, 400, error);
            return;
        }
        saveExpensesCsv(expenses);
        sendOk(res, ",\"expense\":" + expenseToJson(updated));
    });

    // POST /api/expenses/delete : id
    server.Post("/api/expenses/delete", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }

        int id = 0;
        if (!parseAmount(req.get_param_value("id"), id)) { sendError(res, 400, "the id must be a whole number"); return; }

        std::string error;
        if (!deleteExpenseService(*s->who, expenses, s->undo, id, error)) { sendError(res, 400, error); return; }
        saveExpensesCsv(expenses);
        sendOk(res);
    });

    // POST /api/expenses/undo
    server.Post("/api/expenses/undo", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }

        Expense restored;
        std::string error;
        if (!undoService(*s->who, expenses, s->undo, restored, error)) { sendError(res, 400, error); return; }
        saveExpensesCsv(expenses);
        sendOk(res, ",\"expense\":" + expenseToJson(restored));
    });

    // GET /api/categories
    server.Get("/api/categories", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }

        std::string list;
        for (int i = 0; i < categories.count(); i++) {
            if (i > 0) list += ",";
            list += "\"" + jsonEscape(categories.at(i)) + "\"";
        }
        sendOk(res, ",\"categories\":[" + list + "]");
    });

    // POST /api/categories/add (Admin/Dev)
    server.Post("/api/categories/add", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }

        std::string error;
        if (!addCategoryService(*s->who, categories, req.get_param_value("name"), error)) {
            sendError(res, 400, error);
            return;
        }
        sendOk(res);
    });

    // POST /api/categories/rename (Admin/Dev) - fixes previously unwired button
    server.Post("/api/categories/rename", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }

        std::string error;
        if (!renameCategoryService(*s->who, categories, expenses,
            req.get_param_value("from"), req.get_param_value("to"), error)) {
            sendError(res, 400, error);
            return;
        }
        saveExpensesCsv(expenses);
        sendOk(res);
    });

    // POST /api/users/add (Admin/Dev) - fixes previously unwired button
    server.Post("/api/users/add", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }

        std::string error;
        if (!addUserService(*s->who, people,
            req.get_param_value("username"), req.get_param_value("password"), error)) {
            sendError(res, 400, error);
            return;
        }
        saveUsersCsv(people);
        sendOk(res);
    });

    // POST /api/password (logged-in user) - fixes previously unwired button
    server.Post("/api/password", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }

        std::string error;
        if (!changePasswordService(*s->who,
            req.get_param_value("old"), req.get_param_value("new"), error)) {
            sendError(res, 400, error);
            return;
        }
        saveUsersCsv(people);
        sendOk(res);
    });

    // GET /api/locations (any logged-in user: chips for picking where they spent money)
    server.Get("/api/locations", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }

        const auto& nodes = graph.getNodes();
        std::string list;
        for (size_t i = 0; i < nodes.size(); i++) {
            if (i > 0) list += ",";
            list += "\"" + jsonEscape(nodes[i].name) + "\"";
        }
        sendOk(res, ",\"locations\":[" + list + "]");
    });

    // GET /api/graph (Admin/Dev only: vertices, edges, and spend per location)
    server.Get("/api/graph", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }
        if (!isAdminOrDev(*s->who)) { sendError(res, 403, "Admin or Dev access required"); return; }

        std::unordered_map<std::string, int> spendByLoc;
        std::unordered_map<std::string, int> countByLoc;
        for (int i = 0; i < expenses.count(); i++) {
            const Expense& e = expenses.getExpense(i);
            std::string key = tolowerNtrim(e.location.empty() ? "Home" : e.location);
            spendByLoc[key] += e.amount;
            countByLoc[key]++;
        }

        const auto& nodes = graph.getNodes();
        std::string nodesJson;
        for (size_t i = 0; i < nodes.size(); i++) {
            if (i > 0) nodesJson += ",";
            std::string key = tolowerNtrim(nodes[i].name);
            nodesJson += "{\"id\":" + std::to_string(nodes[i].id)
                + ",\"name\":\"" + jsonEscape(nodes[i].name) + "\""
                + ",\"x\":" + fmtDouble(nodes[i].x, 3)
                + ",\"y\":" + fmtDouble(nodes[i].y, 3)
                + ",\"spend\":" + std::to_string(spendByLoc[key])
                + ",\"count\":" + std::to_string(countByLoc[key]) + "}";
        }

        auto edges = graph.getUniqueEdges();
        std::string edgesJson;
        for (size_t i = 0; i < edges.size(); i++) {
            if (i > 0) edgesJson += ",";
            edgesJson += "{\"from\":\"" + jsonEscape(nodes[edges[i].from].name)
                + "\",\"to\":\"" + jsonEscape(nodes[edges[i].to].name)
                + "\",\"weight\":" + fmtDouble(edges[i].weight, 1) + "}";
        }

        sendOk(res, ",\"nodes\":[" + nodesJson + "],\"edges\":[" + edgesJson + "]");
    });

    // GET /api/graph/dijkstra?from=Home&to=Mall (Admin/Dev only)
    server.Get("/api/graph/dijkstra", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }
        if (!isAdminOrDev(*s->who)) { sendError(res, 403, "Admin or Dev access required"); return; }

        std::string from = req.get_param_value("from");
        std::string to = req.get_param_value("to");
        if (from.empty()) from = "Home";

        PathResult r = graph.dijkstra(from, to);
        std::string pathJson;
        for (size_t i = 0; i < r.path.size(); i++) {
            if (i > 0) pathJson += ",";
            pathJson += "\"" + jsonEscape(r.path[i]) + "\"";
        }

        sendOk(res, ",\"found\":" + std::string(r.found ? "true" : "false")
            + ",\"totalDistance\":" + fmtDouble(r.totalDistance, 1)
            + ",\"stepsExplored\":" + std::to_string(r.stepsExplored)
            + ",\"path\":[" + pathJson + "]");
    });

    // GET /api/graph/prim?start=Home (Admin/Dev only)
    server.Get("/api/graph/prim", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }
        if (!isAdminOrDev(*s->who)) { sendError(res, 403, "Admin or Dev access required"); return; }

        std::string start = req.get_param_value("start");
        if (start.empty()) start = "Home";
        MSTResult r = graph.primMST(start);
        sendOk(res, mstToJson(r, graph.getNodes()));
    });

    // GET /api/graph/kruskal (Admin/Dev only)
    server.Get("/api/graph/kruskal", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }
        if (!isAdminOrDev(*s->who)) { sendError(res, 403, "Admin or Dev access required"); return; }

        MSTResult r = graph.kruskalMST();
        sendOk(res, mstToJson(r, graph.getNodes()));
    });

    // POST /api/graph/edge (Admin/Dev only: add or update a road/location)
    server.Post("/api/graph/edge", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }
        if (!isAdminOrDev(*s->who)) { sendError(res, 403, "Admin or Dev access required"); return; }

        double weight = 0.0;
        try {
            weight = std::stod(req.get_param_value("weight"));
        } catch (...) {
            sendError(res, 400, "distance (km) must be a valid number");
            return;
        }

        std::string error;
        if (!graph.addEdge(req.get_param_value("from"), req.get_param_value("to"), weight, error)) {
            sendError(res, 400, error);
            return;
        }
        sendOk(res);
    });

    // GET /api/treasury (DEV only: Whole Savings, Active Cash, Zakat 2.5%, Monthly Income - Month Spend)
    server.Get("/api/treasury", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }
        if (s->who->role != Role::DEV) { sendError(res, 403, "Developer access required"); return; }

        long long totalSpentAll = 0, monthSpent = 0, zakatPaid = 0;
        for (int i = 0; i < expenses.count(); i++) {
            const Expense& e = expenses.getExpense(i);
            totalSpentAll += e.amount;
            if (isCurrentMonth(e.date.GetDate())) monthSpent += e.amount;
            if (tolowerNtrim(e.category) == "zakat") zakatPaid += e.amount;
        }

        long long zakatDue = (long long)(vaultTreasury.zakatObliged * 0.025);
        long long zakatRemaining = std::max(0LL, zakatDue - zakatPaid);
        long long monthlyNet = vaultTreasury.monthlyIncome - monthSpent;
        long long liveActive = vaultTreasury.activeInUse + monthlyNet;
        long long liveWhole = vaultTreasury.wholeSavings + monthlyNet;

        sendOk(res,
            ",\"configured\":" + std::string(vaultTreasury.configured ? "true" : "false")
            + ",\"mode\":\"" + jsonEscape(vaultTreasury.mode) + "\""
            + ",\"wholeSavings\":" + std::to_string(vaultTreasury.wholeSavings)
            + ",\"activeInUse\":" + std::to_string(vaultTreasury.activeInUse)
            + ",\"zakatObliged\":" + std::to_string(vaultTreasury.zakatObliged)
            + ",\"nonZakatReserve\":" + std::to_string(vaultTreasury.nonZakatReserve)
            + ",\"monthlyIncome\":" + std::to_string(vaultTreasury.monthlyIncome)
            + ",\"totalSpentAll\":" + std::to_string(totalSpentAll)
            + ",\"monthSpent\":" + std::to_string(monthSpent)
            + ",\"monthlyNet\":" + std::to_string(monthlyNet)
            + ",\"liveActive\":" + std::to_string(liveActive)
            + ",\"liveWhole\":" + std::to_string(liveWhole)
            + ",\"zakatPaid\":" + std::to_string(zakatPaid)
            + ",\"zakatDue\":" + std::to_string(zakatDue)
            + ",\"zakatRemaining\":" + std::to_string(zakatRemaining));
    });

    // POST /api/treasury (DEV only: save first-time setup or update treasury settings)
    server.Post("/api/treasury", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }
        if (s->who->role != Role::DEV) { sendError(res, 403, "Developer access required"); return; }

        std::string mode = req.get_param_value("mode") == "whole" ? "whole" : "split";
        long long monthlyIncome = parseMoneyLL(req.get_param_value("monthlyIncome"), 0);
        long long whole = parseMoneyLL(req.get_param_value("wholeSavings"), 0);
        long long active = parseMoneyLL(req.get_param_value("activeInUse"), 0);
        long long zakat = parseMoneyLL(req.get_param_value("zakatObliged"), 0);

        if (mode == "whole") {
            bool allZakat = req.get_param_value("allZakat") == "true";
            vaultTreasury.mode = "whole";
            vaultTreasury.wholeSavings = whole;
            vaultTreasury.activeInUse = whole;
            vaultTreasury.zakatObliged = allZakat ? whole : 0;
            vaultTreasury.nonZakatReserve = allZakat ? 0 : whole;
        } else {
            // Simplified: Non-Zakat is ALWAYS auto-calculated as Whole - Zakat (no redundant box!)
            if (whole <= 0) whole = std::max(active, zakat);
            if (zakat > whole) zakat = whole;
            if (active > whole) active = whole;
            vaultTreasury.mode = "split";
            vaultTreasury.wholeSavings = whole;
            vaultTreasury.activeInUse = active;
            vaultTreasury.zakatObliged = zakat;
            vaultTreasury.nonZakatReserve = whole - zakat;
        }

        vaultTreasury.monthlyIncome = monthlyIncome;
        vaultTreasury.configured = true;
        saveTreasuryCsv();
        sendOk(res);
    });

    // GET /api/tree (Admin/Dev only: live hierarchy from tree.cpp)
    server.Get("/api/tree", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }
        if (!isAdminOrDev(*s->who)) { sendError(res, 403, "Admin or Dev access required"); return; }

        std::string usersJson;
        bool first = true;
        people.forEach([&](const Person& p) {
            if (p.role != Role::USER) return;
            if (!first) usersJson += ",";
            first = false;
            usersJson += "{\"username\":\"" + jsonEscape(p.username) + "\",\"appointedBy\":\"" + jsonEscape(p.appointedBy) + "\"}";
        });

        sendOk(res, ",\"tree\":" + treeNodeToJson(root) + ",\"users\":[" + usersJson + "]");
    });

    // serve the web page files from the "www" folder
    if (!server.set_mount_point("/", "./www")) std::cout << "WARNING: could not find the www folder\n";

    std::cout << "TrustTree server running at http://localhost:8080\n";
    std::cout << "Same Wi-Fi phones can open: http://<YOUR-PC-IPV4>:8080\n";
    server.listen("0.0.0.0", 8080);
}
