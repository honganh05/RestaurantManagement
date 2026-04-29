// Restaurant Management System - C++ Backend
// Uses: httplib (single-header), nlohmann/json (single-header), JSON file storage

//#define CPPHTTPLIB_OPENSSL_SUPPORT 0
#include "httplib.h"
#include "json.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <ctime>
#include <iomanip>
#include <filesystem>

using json = nlohmann::json;
namespace fs = std::filesystem;

// ─── Paths ───────────────────────────────────────────────────────────────────
const std::string DATA_DIR    = "../data/";
const std::string MENU_FILE   = DATA_DIR + "menu.json";
const std::string BAN_FILE    = DATA_DIR + "ban.json";
const std::string DTHU_FILE   = DATA_DIR + "doanhthu.json";
const std::string LISU_FILE   = DATA_DIR + "lichsu.json";
const std::string NV_FILE     = DATA_DIR + "nhanvien.json";
const std::string USERS_FILE  = DATA_DIR + "users.json";

// ─── File helpers ─────────────────────────────────────────────────────────────
json readJson(const std::string& path, json defaultVal = json()) {
    std::ifstream f(path);
    if (!f.is_open()) return defaultVal;
    try { json j; f >> j; return j; }
    catch (...) { return defaultVal; }
}

void writeJson(const std::string& path, const json& j) {
    std::ofstream f(path);
    f << j.dump(2);
}

// ─── Init data files ──────────────────────────────────────────────────────────
void initData() {
    fs::create_directories(DATA_DIR);

    // Users
    if (!fs::exists(USERS_FILE)) {
        json users = json::array({
            {{"username","admin"},{"password","admin123"},{"role","manager"}},
            {{"username","staff"},{"password","staff123"},{"role","staff"}}
        });
        writeJson(USERS_FILE, users);
    }

    // Tables (10 tables)
    if (!fs::exists(BAN_FILE)) {
        json bans = json::array();
        for (int i = 1; i <= 10; i++) {
            bans.push_back({{"soBan",i},{"coKhach",false},{"mon",json::array()}});
        }
        writeJson(BAN_FILE, bans);
    }

    // Menu
    if (!fs::exists(MENU_FILE)) writeJson(MENU_FILE, json::array());

    // Revenue
    if (!fs::exists(DTHU_FILE)) {
        writeJson(DTHU_FILE, {{"tongDoanhThu",0},{"soBill",0}});
    }

    // History
    if (!fs::exists(LISU_FILE)) writeJson(LISU_FILE, json::array());

    // Employees
    if (!fs::exists(NV_FILE)) writeJson(NV_FILE, json::array());
}

// ─── CORS helper ─────────────────────────────────────────────────────────────
void addCors(httplib::Response& res) {
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, DELETE, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
}

void jsonResp(httplib::Response& res, const json& body, int status = 200) {
    addCors(res);
    res.status = status;
    res.set_content(body.dump(), "application/json");
}

// ─── Current timestamp ───────────────────────────────────────────────────────
std::string nowStr() {
    auto t = std::time(nullptr);
    auto tm = *std::localtime(&t);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

// ─── Today's date string ─────────────────────────────────────────────────────
std::string todayStr() {
    auto t = std::time(nullptr);
    auto tm = *std::localtime(&t);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d");
    return oss.str();
}

int main() {
    initData();
    httplib::Server svr;

    // ── OPTIONS preflight ─────────────────────────────────────────────────────
    svr.Options(".*", [](const httplib::Request&, httplib::Response& res) {
        addCors(res);
        res.status = 204;
    });

    // ══════════════════════════════════════════════════════════════════════════
    // LOGIN   POST /api/login
    // ══════════════════════════════════════════════════════════════════════════
    svr.Post("/api/login", [](const httplib::Request& req, httplib::Response& res) {
        try {
            auto body = json::parse(req.body);
            std::string username = body.value("username", "");
            std::string password = body.value("password", "");

            auto users = readJson(USERS_FILE, json::array());
            for (auto& u : users) {
                if (u["username"] == username && u["password"] == password) {
                    jsonResp(res, {{"success",true},{"username",username},{"role",u["role"]}});
                    return;
                }
            }
            jsonResp(res, {{"success",false},{"message","Sai tên đăng nhập hoặc mật khẩu"}}, 401);
        } catch (...) {
            jsonResp(res, {{"success",false},{"message","Lỗi server"}}, 500);
        }
    });

    // ══════════════════════════════════════════════════════════════════════════
    // TABLES   GET /api/ban
    // ══════════════════════════════════════════════════════════════════════════
    svr.Get("/api/ban", [](const httplib::Request&, httplib::Response& res) {
        jsonResp(res, readJson(BAN_FILE, json::array()));
    });

    // ══════════════════════════════════════════════════════════════════════════
    // MENU   GET /api/menu
    // ══════════════════════════════════════════════════════════════════════════
    svr.Get("/api/menu", [](const httplib::Request&, httplib::Response& res) {
        jsonResp(res, readJson(MENU_FILE, json::array()));
    });

    // ══════════════════════════════════════════════════════════════════════════
    // MENU ADD   POST /api/menu/add
    // ══════════════════════════════════════════════════════════════════════════
    svr.Post("/api/menu/add", [](const httplib::Request& req, httplib::Response& res) {
        try {
            auto body = json::parse(req.body);
            auto menu = readJson(MENU_FILE, json::array());

            // Auto-generate ID if not provided
            std::string id = body.value("ma", "");
            if (id.empty()) {
                id = "M" + std::to_string(menu.size() + 1);
                if (id.length() < 3) id = "M0" + std::to_string(menu.size() + 1);
            }

            // Check duplicate
            for (auto& m : menu) {
                if (m["ma"] == id) {
                    jsonResp(res, {{"success",false},{"message","Mã món đã tồn tại"}}, 400);
                    return;
                }
            }

            json item = {
                {"ma", id},
                {"ten", body.value("ten", "")},
                {"gia", body.value("gia", 0)},
                {"danhMuc", body.value("danhMuc", "")}
            };
            menu.push_back(item);
            writeJson(MENU_FILE, menu);
            jsonResp(res, {{"success",true},{"item",item}});
        } catch (...) {
            jsonResp(res, {{"success",false},{"message","Lỗi server"}}, 500);
        }
    });

    // ══════════════════════════════════════════════════════════════════════════
    // MENU DELETE   DELETE /api/menu/{id}
    // ══════════════════════════════════════════════════════════════════════════
    svr.Delete(R"(/api/menu/(.+))", [](const httplib::Request& req, httplib::Response& res) {
        std::string id = req.matches[1];
        auto menu = readJson(MENU_FILE, json::array());
        auto orig = menu.size();
        menu.erase(std::remove_if(menu.begin(), menu.end(),
            [&](const json& m){ return m["ma"] == id; }), menu.end());
        if (menu.size() == orig) {
            jsonResp(res, {{"success",false},{"message","Không tìm thấy món"}}, 404);
            return;
        }
        writeJson(MENU_FILE, menu);
        jsonResp(res, {{"success",true}});
    });

    // ══════════════════════════════════════════════════════════════════════════
    // ORDER (GOI MON)   POST /api/goimon
    // Body: { "soBan": 1, "mon": [{"ma":"M01","soLuong":2}] }
    // ══════════════════════════════════════════════════════════════════════════
    svr.Post("/api/goimon", [](const httplib::Request& req, httplib::Response& res) {
        try {
            auto body = json::parse(req.body);
            int soBan = body.value("soBan", -1);
            auto ordered = body.value("mon", json::array());

            if (soBan < 1) {
                jsonResp(res, {{"success",false},{"message","Số bàn không hợp lệ"}}, 400);
                return;
            }

            auto bans = readJson(BAN_FILE, json::array());
            auto menu = readJson(MENU_FILE, json::array());

            // Build menu lookup
            std::map<std::string, json> menuMap;
            for (auto& m : menu) menuMap[m["ma"].get<std::string>()] = m;

            bool found = false;
            for (auto& ban : bans) {
                if (ban["soBan"] == soBan) {
                    found = true;
                    ban["coKhach"] = true;
                    // Merge or add items
                    for (auto& orderedItem : ordered) {
                        std::string ma = orderedItem["ma"];
                        int sl = orderedItem.value("soLuong", 1);
                        if (menuMap.find(ma) == menuMap.end()) continue;

                        bool existed = false;
                        for (auto& existingItem : ban["mon"]) {
                            if (existingItem["ma"] == ma) {
                                existingItem["soLuong"] = existingItem["soLuong"].get<int>() + sl;
                                existed = true;
                                break;
                            }
                        }
                        if (!existed) {
                            ban["mon"].push_back({
                                {"ma", ma},
                                {"ten", menuMap[ma]["ten"]},
                                {"gia", menuMap[ma]["gia"]},
                                {"soLuong", sl}
                            });
                        }
                    }
                    break;
                }
            }

            if (!found) {
                jsonResp(res, {{"success",false},{"message","Không tìm thấy bàn"}}, 404);
                return;
            }

            writeJson(BAN_FILE, bans);
            jsonResp(res, {{"success",true}});
        } catch (const std::exception& e) {
            jsonResp(res, {{"success",false},{"message",std::string("Lỗi: ")+e.what()}}, 500);
        }
    });

    // ══════════════════════════════════════════════════════════════════════════
    // PAYMENT (THANH TOAN)   POST /api/thanhtoan
    // Body: { "soBan": 1 }
    // ══════════════════════════════════════════════════════════════════════════
    svr.Post("/api/thanhtoan", [](const httplib::Request& req, httplib::Response& res) {
        try {
            auto body = json::parse(req.body);
            int soBan = body.value("soBan", -1);

            auto bans  = readJson(BAN_FILE, json::array());
            auto dthu  = readJson(DTHU_FILE, {{"tongDoanhThu",0},{"soBill",0}});
            auto lisu  = readJson(LISU_FILE, json::array());

            bool found = false;
            double total = 0;
            json billItems;

            for (auto& ban : bans) {
                if (ban["soBan"] == soBan) {
                    if (!ban["coKhach"].get<bool>()) {
                        jsonResp(res, {{"success",false},{"message","Bàn chưa có khách"}}, 400);
                        return;
                    }
                    found = true;
                    billItems = ban["mon"];
                    for (auto& item : billItems) {
                        total += item["gia"].get<double>() * item["soLuong"].get<int>();
                    }

                    // Record transaction
                    json bill = {
                        {"soBan", soBan},
                        {"mon", billItems},
                        {"tongTien", total},
                        {"thoiGian", nowStr()},
                        {"ngay", todayStr()}
                    };
                    lisu.push_back(bill);

                    // Update revenue
                    double oldTotal = dthu.value("tongDoanhThu", 0.0);
                    int oldBills = dthu.value("soBill", 0);
                    dthu["tongDoanhThu"] = oldTotal + total;
                    dthu["soBill"] = oldBills + 1;

                    // Reset table
                    ban["coKhach"] = false;
                    ban["mon"] = json::array();
                    break;
                }
            }

            if (!found) {
                jsonResp(res, {{"success",false},{"message","Không tìm thấy bàn"}}, 404);
                return;
            }

            writeJson(BAN_FILE, bans);
            writeJson(DTHU_FILE, dthu);
            writeJson(LISU_FILE, lisu);

            jsonResp(res, {{"success",true},{"tongTien",total},{"mon",billItems}});
        } catch (const std::exception& e) {
            jsonResp(res, {{"success",false},{"message",std::string("Lỗi: ")+e.what()}}, 500);
        }
    });

    // ══════════════════════════════════════════════════════════════════════════
    // REVENUE   GET /api/doanhthu
    // ══════════════════════════════════════════════════════════════════════════
    svr.Get("/api/doanhthu", [](const httplib::Request&, httplib::Response& res) {
        auto dthu = readJson(DTHU_FILE, {{"tongDoanhThu",0},{"soBill",0}});
        double total = dthu.value("tongDoanhThu", 0.0);
        int bills = dthu.value("soBill", 0);
        double avg = bills > 0 ? total / bills : 0;

        // Today's revenue from history
        auto lisu = readJson(LISU_FILE, json::array());
        std::string today = todayStr();
        double todayTotal = 0;
        int todayBills = 0;
        for (auto& b : lisu) {
            if (b.value("ngay","") == today) {
                todayTotal += b.value("tongTien", 0.0);
                todayBills++;
            }
        }

        jsonResp(res, {
            {"tongDoanhThu", total},
            {"soBill", bills},
            {"trungBinhMoiBill", avg},
            {"homNay", todayTotal},
            {"billHomNay", todayBills}
        });
    });

    // ══════════════════════════════════════════════════════════════════════════
    // HISTORY   GET /api/lichsu
    // ══════════════════════════════════════════════════════════════════════════
    svr.Get("/api/lichsu", [](const httplib::Request&, httplib::Response& res) {
        auto lisu = readJson(LISU_FILE, json::array());
        // Return newest first
        json reversed = json::array();
        for (int i = (int)lisu.size()-1; i >= 0; i--) reversed.push_back(lisu[i]);
        jsonResp(res, reversed);
    });

    // ══════════════════════════════════════════════════════════════════════════
    // RESET   POST /api/reset
    // ══════════════════════════════════════════════════════════════════════════
    svr.Post("/api/reset", [](const httplib::Request&, httplib::Response& res) {
        writeJson(DTHU_FILE, {{"tongDoanhThu",0},{"soBill",0}});
        writeJson(LISU_FILE, json::array());

        // Reset all tables
        json bans = json::array();
        for (int i = 1; i <= 10; i++) {
            bans.push_back({{"soBan",i},{"coKhach",false},{"mon",json::array()}});
        }
        writeJson(BAN_FILE, bans);
        jsonResp(res, {{"success",true},{"message","Đã reset toàn bộ dữ liệu"}});
    });

    // ══════════════════════════════════════════════════════════════════════════
    // EMPLOYEES   GET /api/nhanvien
    // ══════════════════════════════════════════════════════════════════════════
    svr.Get("/api/nhanvien", [](const httplib::Request&, httplib::Response& res) {
        jsonResp(res, readJson(NV_FILE, json::array()));
    });

    // ══════════════════════════════════════════════════════════════════════════
    // EMPLOYEE ADD   POST /api/nhanvien/add
    // ══════════════════════════════════════════════════════════════════════════
    svr.Post("/api/nhanvien/add", [](const httplib::Request& req, httplib::Response& res) {
        try {
            auto body = json::parse(req.body);
            auto nv = readJson(NV_FILE, json::array());

            std::string id = body.value("ma", "");
            if (id.empty()) {
                id = "NV" + std::to_string(nv.size() + 1);
                if (id.length() < 4) id = "NV0" + std::to_string(nv.size() + 1);
            }

            for (auto& n : nv) {
                if (n["ma"] == id) {
                    jsonResp(res, {{"success",false},{"message","Mã nhân viên đã tồn tại"}}, 400);
                    return;
                }
            }

            json emp = {
                {"ma", id},
                {"ten", body.value("ten", "")},
                {"chucVu", body.value("chucVu", "")},
                {"caLam", body.value("caLam", "")}
            };
            nv.push_back(emp);
            writeJson(NV_FILE, nv);
            jsonResp(res, {{"success",true},{"nhanVien",emp}});
        } catch (...) {
            jsonResp(res, {{"success",false},{"message","Lỗi server"}}, 500);
        }
    });

    // ══════════════════════════════════════════════════════════════════════════
    // EMPLOYEE DELETE   DELETE /api/nhanvien/{id}
    // ══════════════════════════════════════════════════════════════════════════
    svr.Delete(R"(/api/nhanvien/(.+))", [](const httplib::Request& req, httplib::Response& res) {
        std::string id = req.matches[1];
        auto nv = readJson(NV_FILE, json::array());
        auto orig = nv.size();
        nv.erase(std::remove_if(nv.begin(), nv.end(),
            [&](const json& n){ return n["ma"] == id; }), nv.end());
        if (nv.size() == orig) {
            jsonResp(res, {{"success",false},{"message","Không tìm thấy nhân viên"}}, 404);
            return;
        }
        writeJson(NV_FILE, nv);
        jsonResp(res, {{"success",true}});
    });

    // ── Dashboard summary ─────────────────────────────────────────────────────
    svr.Get("/api/dashboard", [](const httplib::Request&, httplib::Response& res) {
        auto bans = readJson(BAN_FILE, json::array());
        auto menu = readJson(MENU_FILE, json::array());
        auto dthu = readJson(DTHU_FILE, {{"tongDoanhThu",0},{"soBill",0}});
        auto lisu = readJson(LISU_FILE, json::array());

        int occupied = 0, empty = 0;
        for (auto& b : bans) {
            if (b.value("coKhach", false)) occupied++; else empty++;
        }

        std::string today = todayStr();
        double todayRevenue = 0;
        for (auto& b : lisu) {
            if (b.value("ngay","") == today) todayRevenue += b.value("tongTien", 0.0);
        }

        jsonResp(res, {
            {"banCoKhach", occupied},
            {"banTrong", empty},
            {"soMonAn", (int)menu.size()},
            {"doanhThuHomNay", todayRevenue}
        });
    });

    std::cout << "==================================" << std::endl;
    std::cout << "  Restaurant Server started!" << std::endl;
    std::cout << "  http://localhost:8080" << std::endl;
    std::cout << "  Default login: admin / admin123" << std::endl;
    std::cout << "==================================" << std::endl;

    svr.listen("0.0.0.0", 8080);
    return 0;
}
