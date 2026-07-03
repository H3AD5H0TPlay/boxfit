#pragma once
#include <fstream>
#include <string>
#include <mutex>
#include <iostream>

class Logger {
public:
    static void init() {
        std::ofstream out("crash.log", std::ios::trunc);
        out << "=== Application Started ===\n";
    }
    static void log(const std::string& msg) {
        static std::mutex m;
        std::lock_guard<std::mutex> lock(m);
        std::ofstream out("crash.log", std::ios::app);
        out << msg << "\n";
        out.flush();
    }
};

#define LOG(msg) Logger::log(msg)
