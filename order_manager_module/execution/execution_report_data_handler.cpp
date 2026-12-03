/**============================================================================
Name        : execution_report_data_handler.cpp
Created on  : 06.10.2026
Author      : Andrei Tokmakov
Description : execution_report_data_handler.cpp
============================================================================**/

#include "execution_report_data_handler.hpp"
#include "logging/logger_factory.hpp"
#include <iostream>

namespace trading::execution
{
    ExecutionReportDataHandler::ExecutionReportDataHandler(common::Queue<ExecutionWorkItem>& executionQueue):
        executionQueue { executionQueue },
        logger { logging::LoggerFactory::getLogger() }
    {

    }

    void ExecutionReportDataHandler::onExecutionReport(const std::string_view message)
    {
        logger->info("{}", message);

        // TODO:
        //  - parse message
        //  - create ExecutionReport
        //  - publish ExecutionReport
    }

    // TODO: Check if we need it
    void ExecutionReportDataHandler::publish(const ExecutionReport& report) const
    {
        executionQueue.push(report);
    }
}
