#pragma once

#include <memory>

namespace utils::logger {

enum class Tag {
    INFO,
    WARN,
    ERROR
};

class Logger {
public:
    static std::shared_ptr<Logger> GetLogger();

    void Log();

private:
    Logger();    
};

}  // namespace utils::logger
