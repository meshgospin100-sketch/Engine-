#pragma once
#include <string>

namespace engine {
enum class LogLevel { Info, Warning, Error };
class Logger {
public:
    static void write(LogLevel level, const std::string& message);
};
}
