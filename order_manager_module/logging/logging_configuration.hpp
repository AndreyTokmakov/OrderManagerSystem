/**============================================================================
Name        : logging_configuration.hpp
Created on  : 24.08.2026
Author      : Andrei Tokmakov
Description : Configuration of the trading system logging infrastructure.
============================================================================**/

#pragma once

#include <cstddef>
#include <string>

namespace trading::logging
{
    struct LoggingConfiguration
    {
        std::string loggerName { "trading" };
        std::string logFilePath { "trading.log" };

        std::size_t maxFileSize { 10 * 1024 * 1024 };
        std::size_t maxFiles { 5 };
    };
}
