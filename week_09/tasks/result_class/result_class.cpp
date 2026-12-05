#include <type_traits>


template <typename T>
class Result;

namespace {

template <typename T>
struct IsResultClass : std::false_type {};

template <typename T>
struct IsResultClass<Result<T>> : std::true_type {};

} // namespace

enum class ErrorCode {
    NONE,
    INVALID_PARAM,
    NOT_SUPPORTED,
    LOGIC_ERROR,
    RUNTIME_ERROR,
    EXCEPTION,
    UNKNOWN,
};
