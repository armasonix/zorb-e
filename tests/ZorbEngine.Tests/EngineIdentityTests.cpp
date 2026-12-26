#include "gtest/gtest.h"
#include "pch.h"
#include "Engine.h"

namespace Zorb
{
    TEST(EngineIdentityTests, ReturnsCorrectName)
    {
        // expect fix name of the engine
        EXPECT_EQ("Zorb Engine", Engine::GetName());
    }

	struct Version; // only forward declaration
}

// #include "Engine.h" // after namespace for using full declaration

namespace Zorb
{
    TEST(EngineIdentityTests, ReturnsCorrectVersionStruct)
    {
        Version v = Engine::GetVersion();

        EXPECT_EQ(0, v.major);
        EXPECT_EQ(1, v.minor);
        EXPECT_EQ(0, v.patch);
        EXPECT_EQ("0.1.0", v.ToString());
    }
}