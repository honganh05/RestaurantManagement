# Restaurant Management System

A complete local restaurant management system with C++ backend and HTML/JS frontend.

---

## Project Structure

```
project/
├── backend/
│   ├── main.cpp          ← C++ HTTP server (all logic)
│   ├── httplib.h         ← (download in setup)
│   └── json.hpp          ← (download in setup)
├── frontend/
│   ├── login.html
│   ├── dashboard.html
│   ├── goimon.html
│   ├── thanhtoan.html
│   ├── thucdon.html
│   ├── thongke.html
│   ├── nhanvien.html
│   └── shared.js
├── data/                 ← auto-created on first run
│   ├── users.json
│   ├── menu.json
│   ├── ban.json
│   ├── doanhthu.json
│   ├── lichsu.json
│   └── nhanvien.json
├── .vscode/
│   └── tasks.json
├── setup.ps1             ← Windows setup script
├── setup.sh              ← Linux/Mac setup script
└── README.md
```

---

## Quick Start

### Prerequisites
- **g++** with C++17 support
  - **Windows**: Install [MinGW-w64](https://winlibs.com/) or [MSYS2](https://www.msys2.org/)
  - **Linux**: `sudo apt install g++`
  - **macOS**: `xcode-select --install`
- **curl** (for downloading headers)

---

### Step 1 — Download libraries and build

**Windows (PowerShell):**
```powershell
powershell -ExecutionPolicy Bypass -File setup.ps1
```

**Linux / macOS:**
```bash
chmod +x setup.sh && ./setup.sh
```

This downloads two single-header libraries into `backend/`:
- `httplib.h` — C++ HTTP server
- `json.hpp` — JSON parsing (nlohmann)

---

### Step 2 — Run the server

**Windows:**
```cmd
cd backend
server.exe
```

**Linux / macOS:**
```bash
cd backend
./server
```

You should see:
```
==================================
  Restaurant Server started!
  http://localhost:8080
  Default login: admin / admin123
==================================
```

---

### Step 3 — Open the frontend

Open `frontend/login.html` in your browser.

> Tip: Use VS Code's **Live Server** extension, or just double-click the file.

**Default credentials:**
| Username | Password   | Role    |
|----------|-----------|---------|
| admin    | admin123  | manager |
| staff    | staff123  | staff   |

---

## REST API Reference

| Method | Endpoint             | Description               |
|--------|----------------------|---------------------------|
| POST   | /api/login           | Login                     |
| GET    | /api/ban             | Get all tables            |
| GET    | /api/menu            | Get menu items            |
| POST   | /api/menu/add        | Add menu item             |
| DELETE | /api/menu/{id}       | Delete menu item          |
| POST   | /api/goimon          | Place order for a table   |
| POST   | /api/thanhtoan       | Pay and close table       |
| GET    | /api/doanhthu        | Get revenue stats         |
| GET    | /api/lichsu          | Get transaction history   |
| POST   | /api/reset           | Reset all data            |
| GET    | /api/nhanvien        | Get employees             |
| POST   | /api/nhanvien/add    | Add employee              |
| DELETE | /api/nhanvien/{id}   | Delete employee           |
| GET    | /api/dashboard       | Dashboard summary         |

---

## API Examples

### Login
```json
POST /api/login
{ "username": "admin", "password": "admin123" }
```

### Add menu item
```json
POST /api/menu/add
{ "ma": "M01", "ten": "Phở bò tái", "gia": 65000, "danhMuc": "Món chính" }
```

### Place order
```json
POST /api/goimon
{ "soBan": 1, "mon": [{"ma": "M01", "soLuong": 2}, {"ma": "M02", "soLuong": 1}] }
```

### Payment
```json
POST /api/thanhtoan
{ "soBan": 1 }
```

---

## VS Code Integration

Use `Ctrl+Shift+B` → **Tasks** to run:
- `1. Setup` — Download libs + build
- `2. Build Server` — Compile only
- `3. Run Server` — Start server

---

## Data Storage

All data is stored as JSON files in the `data/` folder:
- **Persistent** across server restarts
- **Human-readable** — you can edit them directly
- **Auto-initialized** on first run

---

## Troubleshooting

| Problem | Solution |
|---------|----------|
| `g++ not found` | Install MinGW or g++ and add to PATH |
| `Cannot connect to server` | Make sure server.exe is running |
| Blank page / no data | Check browser console for CORS errors |
| Port 8080 in use | Kill existing process or change port in main.cpp |
| `filesystem` compile error | Add `-lstdc++fs` flag (already in scripts) |

---

## Workflow

```
Login → Dashboard (table grid)
  ↓
Click empty table → Gọi Món (select items + confirm)
  ↓
Table turns red (occupied)
  ↓
Click occupied table → Thanh Toán (view bill + pay)
  ↓
Revenue updated → Table reset to empty
  ↓
Thống Kê (view history + total revenue)
```
