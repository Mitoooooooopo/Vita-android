#pragma once

#include <cstdio>
#include <cstdint>
#include <string>
#include <type_traits>
#include <atomic>
#include <utility>
#include <fmt/format.h>

// Minimal stand-in for Vita3K's util/log.h — no spdlog, no boost.
// Supports plain strings and fmt-style formatted logging.

inline std::string log_format_passthrough(const std::string &s) {
    return s;
}

inline std::string log_format_passthrough(const char *s) {
    return s;
}

template <typename... Args>
std::string log_format_passthrough(fmt::format_string<Args...> f, Args&&... args) {
    return fmt::format(f, std::forward<Args>(args)...);
}

// Logging macros

#define LOG_TRACE(...)    do { std::fputs(log_format_passthrough(__VA_ARGS__).c_str(), stderr); std::fputc('\n', stderr); } while (0)
#define LOG_DEBUG(...)    do { std::fputs(log_format_passthrough(__VA_ARGS__).c_str(), stderr); std::fputc('\n', stderr); } while (0)
#define LOG_INFO(...)     do { std::fputs(log_format_passthrough(__VA_ARGS__).c_str(), stdout); std::fputc('\n', stdout); } while (0)
#define LOG_WARN(...)     do { std::fputs(log_format_passthrough(__VA_ARGS__).c_str(), stderr); std::fputc('\n', stderr); } while (0)
#define LOG_ERROR(...)    do { std::fputs(log_format_passthrough(__VA_ARGS__).c_str(), stderr); std::fputc('\n', stderr); } while (0)
#define LOG_CRITICAL(...) do { std::fputs(log_format_passthrough(__VA_ARGS__).c_str(), stderr); std::fputc('\n', stderr); } while (0)

// Conditional logging

#define LOG_IF(log_function, flag, ...) ((flag) ? (void)log_function(__VA_ARGS__) : (void)0)

#define LOG_TRACE_IF(flag, ...) LOG_IF(LOG_TRACE, flag, __VA_ARGS__)
#define LOG_DEBUG_IF(flag, ...) LOG_IF(LOG_DEBUG, flag, __VA_ARGS__)
#define LOG_INFO_IF(flag, ...) LOG_IF(LOG_INFO, flag, __VA_ARGS__)
#define LOG_WARN_IF(flag, ...) LOG_IF(LOG_WARN, flag, __VA_ARGS__)
#define LOG_ERROR_IF(flag, ...) LOG_IF(LOG_ERROR, flag, __VA_ARGS__)
#define LOG_CRITICAL_IF(flag, ...) LOG_IF(LOG_CRITICAL, flag, __VA_ARGS__)

// Log once (thread-safe)

#define LOG_ONCE(log_function, ...)         \
    do {                                    \
        static std::atomic_flag has_logged; \
        if (!has_logged.test_and_set())     \
            log_function(__VA_ARGS__);      \
    } while (0)

#define LOG_TRACE_ONCE(...) LOG_ONCE(LOG_TRACE, __VA_ARGS__)
#define LOG_DEBUG_ONCE(...) LOG_ONCE(LOG_DEBUG, __VA_ARGS__)
#define LOG_INFO_ONCE(...) LOG_ONCE(LOG_INFO, __VA_ARGS__)
#define LOG_WARN_ONCE(...) LOG_ONCE(LOG_WARN, __VA_ARGS__)
#define LOG_ERROR_ONCE(...) LOG_ONCE(LOG_ERROR, __VA_ARGS__)
#define LOG_CRITICAL_ONCE(...) LOG_ONCE(LOG_CRITICAL, __VA_ARGS__)

// Error handling

#define RET_ERROR(error) \
    ([&]() { return static_cast<int>(error); })()

// Hexadecimal formatting

template <typename T>
std::string log_hex(T val) {
    return fmt::format("0x{:X}", static_cast<typename std::make_unsigned<T>::type>(val));
}

template <typename T>
std::string log_hex_full(T val) {
    return fmt::format("0x{:0{}X}", static_cast<typename std::make_unsigned<T>::type>(val), sizeof(T) * 2);
}
