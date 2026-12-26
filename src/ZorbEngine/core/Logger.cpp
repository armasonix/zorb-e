#include "pch.h"
#include "Logger.h"
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>

namespace Zorb::Core
{
    namespace
    {
        const char* ToPrefix(LogLevel level)
        {
            switch (level)
            {
            case LogLevel::Info:    return "INFO";
            case LogLevel::Warning: return "WARN";
            case LogLevel::Error:   return "ERROR";
            default:                return "INFO";
            }
        }

        struct GameLoggerState
        {
            std::ofstream file;
            std::unique_ptr<Logger> logger;
            std::string path;
        };

        GameLoggerState& State()
        {
            static GameLoggerState state;
            return state;
        }

        std::mutex& StateMutex()
        {
            static std::mutex mutex;
            return mutex;
        }

        std::string MakeSessionFileName()
        {
            using clock = std::chrono::system_clock;
            const std::time_t now = clock::to_time_t(clock::now());
            std::tm local{};
#if defined(_WIN32)
            localtime_s(&local, &now);
#else
            localtime_r(&now, &local);
#endif
            char stamp[32];
            std::snprintf(stamp, sizeof(stamp), "zorb_%04d%02d%02d_%02d%02d%02d.log",
                local.tm_year + 1900,
                local.tm_mon + 1,
                local.tm_mday,
                local.tm_hour,
                local.tm_min,
                local.tm_sec);
            return stamp;
        }

        void EmitFallback(LogLevel level, const std::string& message)
        {
            std::cerr << '[' << ToPrefix(level) << "] " << message << '\n';
            std::cerr.flush();
        }
    }

    Logger::Logger(std::ostream& output)
    {
        m_sinks.push_back(&output);
    }

    void Logger::AddSink(std::ostream& sink)
    {
        for (std::ostream* existing : m_sinks)
        {
            if (existing == &sink)
                return;
        }
        m_sinks.push_back(&sink);
    }

    void Logger::Log(LogLevel level, const std::string& message)
    {
        m_messages.push_back(LogMessage{ level, message });

        const std::string line = std::string("[") + ToPrefix(level) + "] " + message + '\n';
        for (std::ostream* sink : m_sinks)
        {
            if (!sink)
                continue;
            (*sink) << line;
            sink->flush();
        }
    }

    bool InitializeGameLogger(const std::string& logsDirectory)
    {
        std::lock_guard<std::mutex> lock(StateMutex());
        GameLoggerState& state = State();
        if (state.logger)
            return true;

        namespace fs = std::filesystem;
        std::error_code ec;
        fs::create_directories(logsDirectory, ec);
        if (ec)
        {
            EmitFallback(LogLevel::Error,
                std::string("Failed to create logs directory '") + logsDirectory + "': " + ec.message());
            return false;
        }

        const fs::path path = fs::path(logsDirectory) / MakeSessionFileName();
        state.file.open(path, std::ios::out | std::ios::trunc);
        if (!state.file.is_open())
        {
            EmitFallback(LogLevel::Error,
                std::string("Failed to open session log file '") + path.string() + "'");
            return false;
        }

        state.path = path.string();
        state.logger = std::make_unique<Logger>(std::cout);
        state.logger->AddSink(state.file);
        state.logger->Log(LogLevel::Info, "Session log started: " + state.path);
        return true;
    }

    void ShutdownGameLogger() noexcept
    {
        std::lock_guard<std::mutex> lock(StateMutex());
        GameLoggerState& state = State();
        if (state.logger)
        {
            state.logger->Log(LogLevel::Info, "Session log closed");
            state.logger.reset();
        }
        if (state.file.is_open())
            state.file.close();
        state.path.clear();
    }

    Logger* TryGetGameLogger() noexcept
    {
        return State().logger.get();
    }

    Logger& GetGameLogger()
    {
        Logger* logger = TryGetGameLogger();
        if (!logger)
            throw std::runtime_error("Game logger is not initialized");
        return *logger;
    }

    void LogInfo(const std::string& message)
    {
        if (Logger* logger = TryGetGameLogger())
            logger->Log(LogLevel::Info, message);
        else
            EmitFallback(LogLevel::Info, message);
    }

    void LogWarn(const std::string& message)
    {
        if (Logger* logger = TryGetGameLogger())
            logger->Log(LogLevel::Warning, message);
        else
            EmitFallback(LogLevel::Warning, message);
    }

    void LogError(const std::string& message)
    {
        if (Logger* logger = TryGetGameLogger())
            logger->Log(LogLevel::Error, message);
        else
            EmitFallback(LogLevel::Error, message);
    }

    void ReportCritical(const std::string& message) noexcept
    {
        try
        {
            LogError(std::string("CRITICAL: ") + message);
        }
        catch (...)
        {
            EmitFallback(LogLevel::Error, std::string("CRITICAL: ") + message);
        }
    }
}
