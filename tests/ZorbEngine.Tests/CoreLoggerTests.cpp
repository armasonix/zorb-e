#include "pch.h"
#include "core/Logger.h"
#include "gtest/gtest.h"
#include <sstream>

using namespace Zorb::Core;

TEST(CoreLoggerTests, InfoMessageIsFormattedAndWrittenToStream)
{
    std::ostringstream out;
    Logger logger(out);

    logger.Log(LogLevel::Info, "Hello");

    EXPECT_EQ(std::string("[INFO] Hello\n"), out.str());
}

TEST(CoreLoggerTests, WarningAndErrorUseProperPrefixes)
{
    std::ostringstream out;
    Logger logger(out);

    logger.Log(LogLevel::Warning, "Careful");
    logger.Log(LogLevel::Error, "Boom");

    EXPECT_EQ(std::string("[WARN] Careful\n[ERROR] Boom\n"), out.str());
}

TEST(CoreLoggerTests, LoggerStoresMessagesInMemory)
{
    std::ostringstream out;
    Logger logger(out);

    logger.Log(LogLevel::Info, "One");
    logger.Log(LogLevel::Error, "Two");

    const auto& messages = logger.GetMessages();
    ASSERT_EQ(2u, messages.size());

    EXPECT_EQ(LogLevel::Info, messages[0].level);
    EXPECT_EQ(std::string("One"), messages[0].message);

    EXPECT_EQ(LogLevel::Error, messages[1].level);
    EXPECT_EQ(std::string("Two"), messages[1].message);
}

TEST(CoreLoggerTests, AddSinkMirrorsOutputToSecondStream)
{
    std::ostringstream primary;
    std::ostringstream secondary;
    Logger logger(primary);
    logger.AddSink(secondary);

    logger.Log(LogLevel::Warning, "Mirrored");

    EXPECT_EQ(std::string("[WARN] Mirrored\n"), primary.str());
    EXPECT_EQ(std::string("[WARN] Mirrored\n"), secondary.str());
}

TEST(CoreLoggerTests, ReportCriticalPrefixesMessage)
{
    ShutdownGameLogger();
    EXPECT_TRUE(InitializeGameLogger("logs_test_core"));
    ReportCritical("player missing Health");

    Logger* logger = TryGetGameLogger();
    ASSERT_NE(nullptr, logger);
    const auto& messages = logger->GetMessages();
    ASSERT_FALSE(messages.empty());
    EXPECT_EQ(LogLevel::Error, messages.back().level);
    EXPECT_NE(std::string::npos, messages.back().message.find("CRITICAL: player missing Health"));

    ShutdownGameLogger();
}
