#include "pch.h"
#include "Engine.h"

#include <string>

std::string Zorb::Version::ToString() const
{
    return std::to_string(this->major) + "." +
        std::to_string(this->minor) + "." +
        std::to_string(this->patch);
}

std::string Zorb::Engine::GetName()
{
    return "Zorb Engine";
}

Zorb::Version Zorb::Engine::GetVersion()
{
    // initial engine version
    return Zorb::Version{ 0, 1, 0 };
}