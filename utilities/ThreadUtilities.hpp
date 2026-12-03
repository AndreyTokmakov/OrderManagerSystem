/**============================================================================
Name        : ThreadUtilities.h
Created on  : 05.07.2025
Author      : Andrei Tokmakov
Description : ThreadUtilities.h
============================================================================**/

#pragma once

#include <cstdint>

namespace ThreadUtilities
{
    bool setThreadCore(uint32_t coreId) noexcept;
    int32_t getCpu() noexcept;
}

