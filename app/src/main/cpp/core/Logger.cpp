#include "Logger.h"
#include <android/log.h>

namespace engine {
void Logger::write(LogLevel level, const std::string& message) {
    int priority = ANDROID_LOG_INFO;
    if (level == LogLevel::Warning) priority = ANDROID_LOG_WARN;
    if (level == LogLevel::Error) priority = ANDROID_LOG_ERROR;
    __android_log_write(priority, "Engine", message.c_str());
}
}
