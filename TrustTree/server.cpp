#define _WIN32_WINNT 0x0A00
#include "httplib.h"
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")
#include <algorithm>
#include <cstdlib>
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

// Forward declarations (defined below with the JSON helpers)
static std::string fmtDouble(double v, int precision = 2);
static std::string jsonEscape(const std::string& s);

// ---------- CSV Save-on-Change (Persistence!) ----------
// Keeps data/expenses.csv and data/users.csv in the EXACT format loader.cpp expects.
static std::string csvSafe(std::string s) {
    for (char& c : s) if (c == ',' || c == '\n' || c == '\r') c = ' ';
    return s;
}

static std::string serializeItems(const std::vector<ExpenseItem>& items) {
    std::string out;
    for (size_t i = 0; i < items.size(); i++) {
        if (i > 0) out += "|";
        std::string nm = items[i].name;
        for (char& c : nm) if (c == '|' || c == ':' || c == '\t' || c == '\n' || c == '\r') c = ' ';
        out += nm + ":" + std::to_string(items[i].price);
    }
    return out;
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

    // Companion file keeps location, GPS coordinates, and Mall Trip items list intact across restarts!
    std::ofstream ext("data/expense_extras.tsv", std::ios::trunc);
    if (!ext.is_open()) return;
    for (int i = 0; i < expenses.count(); i++) {
        const Expense& e = expenses.getExpense(i);
        ext << e.id << "\t"
            << csvSafe(e.location) << "\t"
            << fmtDouble(e.lat, 5) << "\t"
            << fmtDouble(e.lng, 5) << "\t"
            << serializeItems(e.items) << "\n";
    }
}

static void loadExpenseExtras(ExpenseArray& expenses, LocationGraph& graph) {
    std::ifstream in("data/expense_extras.tsv");
    if (!in.is_open()) return;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string f[5];
        for (int i = 0; i < 5; i++) std::getline(ss, f[i], '\t');
        int id = 0;
        if (!parseAmount(f[0], id)) continue;
        int idx = expenses.findIndexById(id);
        if (idx == -1) continue;
        Expense& e = expenses.getExpense(idx);
        if (!trim(f[1]).empty()) { e.location = trim(f[1]); graph.addOrGetNode(e.location); }
        try { e.lat = std::stod(trim(f[2])); e.lng = std::stod(trim(f[3])); } catch (...) {}
        std::string rawItems = trim(f[4]);
        if (!rawItems.empty()) {
            e.items.clear();
            std::stringstream is(rawItems);
            std::string chunk;
            while (std::getline(is, chunk, '|')) {
                size_t col = chunk.rfind(':');
                if (col == std::string::npos) continue;
                std::string nm = trim(chunk.substr(0, col));
                int pr = 0;
                if (!nm.empty() && parseAmount(chunk.substr(col + 1), pr)) e.items.push_back({ nm, pr });
            }
        }
    }
}

// ---------- Gemini Vision API Helper (Built-in Windows WinHTTP, zero extra DLLs!) ----------
static std::string loadGeminiKey() {
    char* envKey = nullptr;
    size_t len = 0;
    if (_dupenv_s(&envKey, &len, "GEMINI_API_KEY") == 0 && envKey != nullptr) {
        std::string k = trim(envKey);
        std::free(envKey);
        if (!k.empty()) return k;
    }
    std::ifstream in("data/gemini_key.txt");
    if (in.is_open()) {
        std::string k;
        std::getline(in, k);
        return trim(k);
    }
    return "";
}

static bool saveGeminiKey(const std::string& key) {
    std::ofstream out("data/gemini_key.txt", std::ios::trunc);
    if (!out.is_open()) return false;
    out << trim(key);
    return true;
}

static std::string callGeminiVision(const std::string& apiKey, const std::string& mimeType,
    const std::string& base64Data, std::string& error) {
    std::string prompt = "Read this receipt photo and return ONLY plain lines with the store name on line 1, "
        "then each purchased item and its integer price in PKR separated by a single space. "
        "No totals, tax, bullets, markdown, or extra commentary. Example:\nImtiaz Mall\nMilk 1L 450\nBrown Bread 220";

    std::string body = "{\"contents\":[{\"parts\":[{\"text\":\"" + jsonEscape(prompt) + "\"},"
        "{\"inlineData\":{\"mimeType\":\"" + jsonEscape(mimeType) + "\",\"data\":\"" + base64Data + "\"}}]}]}";

    std::wstring path = L"/v1beta/models/gemini-2.5-flash:generateContent?key="
        + std::wstring(apiKey.begin(), apiKey.end());

    HINTERNET hSession = WinHttpOpen(L"TrustTree/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) { error = "WinHTTP failed to initialize"; return ""; }

    HINTERNET hConnect = WinHttpConnect(hSession, L"generativelanguage.googleapis.com",
        INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) { WinHttpCloseHandle(hSession); error = "Could not connect to Gemini API"; return ""; }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST", path.c_str(), nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hRequest) {
        WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
        error = "Could not create HTTPS request"; return "";
    }

    const wchar_t* headers = L"Content-Type: application/json\r\n";
    BOOL sent = WinHttpSendRequest(hRequest, headers, (DWORD)-1,
        (LPVOID)body.data(), (DWORD)body.size(), (DWORD)body.size(), 0);
    if (!sent || !WinHttpReceiveResponse(hRequest, nullptr)) {
        WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
        error = "Gemini request failed (check internet or API key)"; return "";
    }

    std::string response;
    DWORD avail = 0;
    do {
        avail = 0;
        if (!WinHttpQueryDataAvailable(hRequest, &avail) || avail == 0) break;
        std::string chunk(avail, '\0');
        DWORD read = 0;
        if (WinHttpReadData(hRequest, chunk.data(), avail, &read)) {
            chunk.resize(read);
            response += chunk;
        }
    } while (avail > 0);

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    // Extract the "text" field inside Gemini's JSON response cleanly without adding a JSON library
    size_t pos = response.find("\"text\"");
    if (pos == std::string::npos) {
        error = "Gemini returned an unexpected response (check your API key or quota)";
        return "";
    }
    pos = response.find('"', response.find(':', pos) + 1);
    if (pos == std::string::npos) { error = "Could not parse Gemini response"; return ""; }
    pos++;
    std::string text;
    while (pos < response.size()) {
        char c = response[pos++];
        if (c == '\\' && pos < response.size()) {
            char next = response[pos++];
            if (next == 'n') text += '\n';
            else if (next == 'r') {}
            else if (next == 't') text += ' ';
            else if (next == '"') text += '"';
            else if (next == '\\') text += '\\';
            else text += next;
        } else if (c == '"') {
            break;
        } else {
            text += c;
        }
    }
    return trim(text);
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

static std::string fmtDouble(double v, int precision) {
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
    loadExpenseExtras(expenses, graph); // restore Mall Trip items, location & GPS pins
    loadTreasuryCsv();                  // restore saved Treasury/Zakat settings on startup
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

    // GET /api/receipt/status : tells UI whether a Gemini API key is configured
    server.Get("/api/receipt/status", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }
        sendOk(res, ",\"configured\":" + std::string(loadGeminiKey().empty() ? "false" : "true"));
    });

    // POST /api/receipt/key (Admin/Dev only): saves Gemini API key locally to data/gemini_key.txt
    server.Post("/api/receipt/key", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(dataLock);
        Session* s = findSession(req);
        if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }
        if (!isAdminOrDev(*s->who)) { sendError(res, 403, "Admin or Dev access required"); return; }
        std::string key = trim(req.get_param_value("key"));
        if (key.length() < 10) { sendError(res, 400, "Enter a valid Gemini API key"); return; }
        if (!saveGeminiKey(key)) { sendError(res, 500, "Could not save key to data/gemini_key.txt"); return; }
        sendOk(res);
    });

    // POST /api/receipt/scan : sends receipt photo directly from C++ server -> Gemini Vision API
    server.Post("/api/receipt/scan", [&](const httplib::Request& req, httplib::Response& res) {
        std::string apiKey, mimeType, b64;
        {
            std::lock_guard<std::mutex> lock(dataLock);
            Session* s = findSession(req);
            if (s == nullptr) { sendError(res, 401, "Not logged in"); return; }
            apiKey = loadGeminiKey();
            if (apiKey.empty()) {
                sendError(res, 400, "No Gemini API key set yet. Click 'Set AI Key' once to enable auto-scanning.");
                return;
            }
            mimeType = trim(req.get_param_value("mimeType"));
            if (mimeType.empty()) mimeType = "image/jpeg";
            b64 = req.get_param_value("imageBase64");
            if (b64.empty()) { sendError(res, 400, "Please attach a receipt photo first"); return; }
        }
        // Perform HTTPS call outside dataLock so other users aren't blocked while AI reads the photo
        std::string err;
        std::string text = callGeminiVision(apiKey, mimeType, b64, err);
        if (!err.empty()) { sendError(res, 502, err); return; }
        sendOk(res, ",\"text\":\"" + jsonEscape(text) + "\"");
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
