/**============================================================================
Name        : logger.hpp
Created on  : 24.08.2026
Author      : Andrei Tokmakov
Description : Logging abstraction used by the trading system.
============================================================================**/

#pragma once

#include <spdlog/spdlog.h>

namespace trading::logging
{
    class ILogger
    {
    public:
        virtual ~ILogger() = default;

        template<typename... Args>
        void trace(fmt::format_string<Args...> format, Args&&... args)
        {
            traceImpl(fmt::format(format, std::forward<Args>(args)...));
        }

        template<typename... Args>
        void debug(fmt::format_string<Args...> format, Args&&... args)
        {
            debugImpl(fmt::format(format, std::forward<Args>(args)...));
        }

        template<typename... Args>
        void info(fmt::format_string<Args...> format, Args&&... args)
        {
            infoImpl(fmt::format(format, std::forward<Args>(args)...));
        }

        template<typename... Args>
        void warn(fmt::format_string<Args...> format, Args&&... args)
        {
            warnImpl(fmt::format(format, std::forward<Args>(args)...));
        }

        template<typename... Args>
        void error(fmt::format_string<Args...> format, Args&&... args)
        {
            errorImpl(fmt::format(format, std::forward<Args>(args)...));
        }

        template<typename... Args>
        void critical(fmt::format_string<Args...> format, Args&&... args)
        {
            criticalImpl(fmt::format(format, std::forward<Args>(args)...));
        }

    private:
        virtual void traceImpl(std::string message) = 0;
        virtual void debugImpl(std::string message) = 0;
        virtual void infoImpl(std::string message) = 0;
        virtual void warnImpl(std::string message) = 0;
        virtual void errorImpl(std::string message) = 0;
        virtual void criticalImpl(std::string message) = 0;
    };
}
