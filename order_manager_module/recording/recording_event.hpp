/**============================================================================
Name        : recording_event.hpp
Created on  : 19.08.2026
Author      : Andrei Tokmakov
Description : Event passed to the recording module.
============================================================================**/

#pragma once

#include "execution/model/execution_report.hpp"
#include "order_management/model/order.hpp"
#include "market_data/model/market_event.hpp"

#include <variant>

namespace trading::recording
{
    using RecordingEvent = std::variant<
        market_data::MarketEvent,
        order_management::OrderRequest,
        execution::ExecutionReport
    >;
}
