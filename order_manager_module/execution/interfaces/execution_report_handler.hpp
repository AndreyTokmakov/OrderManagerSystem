/**============================================================================
Name        : execution_report_handler.hpp
Created on  : 06.10.2026
Author      : Andrei Tokmakov
Description : execution_report_handler.hpp
============================================================================**/

#pragma once

#include <string_view>

namespace trading::execution
{
    struct IExecutionReportHandler
    {
        virtual ~IExecutionReportHandler() = default;
        virtual void onExecutionReport(std::string_view message) = 0;
    };
}
