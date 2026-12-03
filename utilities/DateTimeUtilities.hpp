/**============================================================================
Name        : DateTimeUtilities.h
Created on  : 05.07.2025
Author      : Andrei Tokmakov
Description : DateTimeUtilities.h
============================================================================**/

#pragma once

#include <chrono>

namespace DateTimeUtilities
{
    [[nodiscard]]
    std::string timeString(const std::chrono::time_point<std::chrono::system_clock>& timestamp
            = std::chrono::system_clock::now());

    [[nodiscard]]
    std::string getCurrentTime(const std::chrono::time_point<std::chrono::system_clock>& timestamp
            = std::chrono::system_clock::now());
}
