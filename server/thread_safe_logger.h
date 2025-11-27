#ifndef THREAD_SAFE_LOGGER_H
#define THREAD_SAFE_LOGGER_H

#include <iostream>
#include <sstream>
#include <mutex>
#include <string>
#include <chrono>
#include <iomanip>

/**
 * @class ThreadSafeLogger
 * @brief Thread-safe singleton logger for clean console output
 * 
 * Prevents overlapping messages when multiple threads write to console.
 * Provides formatted output with timestamps and log levels.
 */
class ThreadSafeLogger {
public:
    enum class Level {
        INFO_LEVEL,
        SUCCESS_LEVEL,
        WARNING_LEVEL,
        ERROR_LEVEL,
        DEBUG_LEVEL
    };

    static ThreadSafeLogger& getInstance() {
        static ThreadSafeLogger instance;
        return instance;
    }

    // Delete copy constructor and assignment operator
    ThreadSafeLogger(const ThreadSafeLogger&) = delete;
    ThreadSafeLogger& operator=(const ThreadSafeLogger&) = delete;

    void log(Level level, const std::string& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        std::cout << getTimestamp() << " " 
                  << getLevelPrefix(level) << " " 
                  << message << std::endl;
    }

    void logInfo(const std::string& message) {
        log(Level::INFO_LEVEL, message);
    }

    void logSuccess(const std::string& message) {
        log(Level::SUCCESS_LEVEL, message);
    }

    void logWarning(const std::string& message) {
        log(Level::WARNING_LEVEL, message);
    }

    void logError(const std::string& message) {
        log(Level::ERROR_LEVEL, message);
    }

    void logDebug(const std::string& message) {
        log(Level::DEBUG_LEVEL, message);
    }

    void printBanner(const std::string& title) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::cout << "\n" << std::string(60, '=') << "\n";
        std::cout << "  " << title << "\n";
        std::cout << std::string(60, '=') << "\n" << std::endl;
    }

    void printSection(const std::string& section) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::cout << "\n" << std::string(60, '-') << "\n";
        std::cout << "  " << section << "\n";
        std::cout << std::string(60, '-') << "\n";
    }

    void printSimpleLine(const std::string& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::cout << message << std::endl;
    }

private:
    ThreadSafeLogger() = default;
    std::mutex mutex_;

    std::string getTimestamp() {
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;
        
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time), "%H:%M:%S");
        ss << "." << std::setfill('0') << std::setw(3) << ms.count();
        return ss.str();
    }

    std::string getLevelPrefix(Level level) {
        switch (level) {
            case Level::INFO_LEVEL:    return "[INFO]   ";
            case Level::SUCCESS_LEVEL: return "[SUCCESS]";
            case Level::WARNING_LEVEL: return "[WARNING]";
            case Level::ERROR_LEVEL:   return "[ERROR]  ";
            case Level::DEBUG_LEVEL:   return "[DEBUG]  ";
            default:                   return "[UNKNOWN]";
        }
    }
};

// Convenience macros
#define LOG_INFO(msg)    ThreadSafeLogger::getInstance().logInfo(msg)
#define LOG_SUCCESS(msg) ThreadSafeLogger::getInstance().logSuccess(msg)
#define LOG_WARNING(msg) ThreadSafeLogger::getInstance().logWarning(msg)
#define LOG_ERROR(msg)   ThreadSafeLogger::getInstance().logError(msg)
#define LOG_DEBUG(msg)   ThreadSafeLogger::getInstance().logDebug(msg)

#endif // THREAD_SAFE_LOGGER_H