#include "common/log.hpp"
#include <atomic>
#include <chrono>
#include <ctime>
#include <iostream>

namespace cg::log {
static std::atomic<Level> g_level{Level::Info};
void set_level(Level lvl) { g_level.store(lvl, std::memory_order_relaxed); }
Level level() { return g_level.load(std::memory_order_relaxed); }

std::string now_iso8601() {
    using namespace std::chrono;
    auto now = system_clock::now();
    std::time_t t = system_clock::to_time_t(now);
    std::tm tm{};
    gmtime_r(&t, &tm);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}
static void print(Level lvl, const char* tag, const std::string& m) {
    if ((int)lvl < (int)level()) return;
    std::cerr << now_iso8601() << " [" << tag << "] " << m << "\n";
}
void info(const std::string& m) { print(Level::Info, "INFO", m); }
void warn(const std::string& m) { print(Level::Warn, "WARN", m); }
void error(const std::string& m){ print(Level::Error,"ERROR",m); }
void debug(const std::string& m){ print(Level::Debug,"DEBUG",m); }
} // namespace cg::log
