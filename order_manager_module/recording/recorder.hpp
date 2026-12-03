/**============================================================================
Name        : recorder.hpp
Created on  : 19.08.2026
Author      : Andrei Tokmakov
Description : recorder.hpp
============================================================================**/

#pragma once

#include "execution/model/execution_report.hpp"
#include "market_data/model/market_event.hpp"

namespace trading::recording
{
    struct IRecorder
    {
        virtual ~IRecorder() = default;

        virtual void record(const market_data::MarketEvent& event) = 0;
        virtual void record(const execution::ExecutionReport& report) = 0;
    };
}
