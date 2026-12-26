#pragma once
#include <ostream>
#include <string>
#include <vector>

namespace Zorb::Core
{
    enum class LogLevel
    {
        Info,
        Warning,
        Error
    };

    struct LogMessage
    {
        LogLevel    level;
        std::string message;
    };

    class Logger
    {
    public:
        explicit Logger(std::ostream& output);

        void AddSink(std::ostream& sink);
        void Log(LogLevel level, const std::string& message);

        const std::vector<LogMessage>& GetMessages() const noexcept { return m_messages; }

    private:
        std::vector<std::ostream*> m_sinks;
        std::vector<LogMessage>    m_messages;
    };

    // opens logs/zorb_YYYYMMDD_HHMMSS.log and mirrors to console
    bool InitializeGameLogger(const std::string& logsDirectory = "logs");
    void ShutdownGameLogger() noexcept;
    Logger* TryGetGameLogger() noexcept;
    Logger& GetGameLogger();

    void LogInfo(const std::string& message);
    void LogWarn(const std::string& message);
    void LogError(const std::string& message);

    // critical path: always emits Error and never throws
    void ReportCritical(const std::string& message) noexcept;
}
