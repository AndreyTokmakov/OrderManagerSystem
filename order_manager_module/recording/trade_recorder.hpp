/**============================================================================
Name        : trade_recorder.hpp
Created on  : 19.08.2026
Author      : Andrei Tokmakov
Description : trade_recorder.hpp
============================================================================**/

#pragma once

#include "recorder.hpp"

#include <vector>

namespace trading::recording
{
    class TradeRecorder final : public IRecorder
    {
    public:
        void record(const market_data::MarketEvent& event) override;
        void record(const execution::ExecutionReport& report) override;

        [[nodiscard]]
        const std::vector<market_data::MarketEvent>& marketEvents() const noexcept;

        [[nodiscard]]
        const std::vector<execution::ExecutionReport>& executionReports() const noexcept;

        [[nodiscard]]
        std::size_t marketEventCount() const noexcept;

        [[nodiscard]]
        std::size_t executionReportCount() const noexcept;

        void clear() noexcept;

    private:
        std::vector<market_data::MarketEvent> marketEventsVec;
        std::vector<execution::ExecutionReport> executionReportsVec;
    };
}
