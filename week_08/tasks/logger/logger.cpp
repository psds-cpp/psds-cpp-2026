#include <chrono>
#include <functional>


enum class Level {
    DEBUG,
    INFO,
    WARNING,
    ERROR,
    FATAL
};

class Logger {
public:
    using Clock = std::function<std::chrono::system_clock::time_point()>;

private:
    Clock clock_ = std::chrono::system_clock::now;
};