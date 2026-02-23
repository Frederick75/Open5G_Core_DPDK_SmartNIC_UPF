#pragma once
#include <string>
namespace cg::log {
enum class Level { Trace, Debug, Info, Warn, Error };
void set_level(Level lvl);
Level level();
void info(const std::string& m);
void warn(const std::string& m);
void error(const std::string& m);
void debug(const std::string& m);
std::string now_iso8601();
} // namespace cg::log
