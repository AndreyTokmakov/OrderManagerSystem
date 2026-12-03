/**============================================================================
Name        : execution_report_source.hpp
Created on  : 22.08.2026
Author      : Andrei Tokmakov
Description : Execution report source interface.
============================================================================**/

#pragma once

#include "execution/interfaces/execution_report_handler.hpp"

namespace trading::execution
{
    struct IExecutionReportSource
    {
        virtual ~IExecutionReportSource() = default;

        virtual void start() = 0;
        virtual void stop() = 0;

        virtual void setReportHandler(IExecutionReportHandler& handler) = 0;
    };
}
