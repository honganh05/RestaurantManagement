#!/bin/bash
# setup.sh — Run once to download libraries and build the server
# Requirements: g++ with C++17 support, curl

set -e
echo "=== Restaurant Management System Setup ==="

mkdir -p backend data frontend

cd backend

echo "Downloading cpp-httplib..."
curl -L -o httplib.h \
  "https://raw.githubusercontent.com/yhirose/cpp-httplib/master/httplib.h"

echo "Downloading nlohmann/json..."
curl -L -o json.hpp \
  "https://raw.githubusercontent.com/nlohmann/json/develop/single_include/nlohmann/json.hpp"

echo "Compiling server..."
g++ -std=c++17 -O2 -o server main.cpp -lstdc++fs -lpthread

echo ""
echo "Build successful! Run:  ./backend/server"
cd ..
