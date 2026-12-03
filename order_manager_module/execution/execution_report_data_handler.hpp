/**============================================================================
Name        : execution_report_data_handler.hpp
Created on  : 06.10.2026
Author      : Andrei Tokmakov
Description : execution_report_data_handler.hpp
============================================================================**/

#pragma once

#include "execution/interfaces/execution_report_handler.hpp"
#include "execution/model/execution_work_item.hpp"
#include "common/common.hpp"
#include "metrics/metrics_collector.hpp"
#include "logging/logger.hpp"

namespace trading::execution
{
    class ExecutionReportDataHandler: public IExecutionReportHandler
    {
    public:
        explicit ExecutionReportDataHandler(common::Queue<ExecutionWorkItem>& executionQueue);

        void onExecutionReport(std::string_view message) override;

    private:

        void publish(const ExecutionReport& report) const;

    private:
        common::Queue<ExecutionWorkItem>& executionQueue;

        std::shared_ptr<logging::ILogger> logger;
        static inline thread_local metrics::Metrics& metrics  = metrics::MetricsCollector::getCollector().getThreadLocalMetrics();
    };
}
