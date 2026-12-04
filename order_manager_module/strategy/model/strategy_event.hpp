/**============================================================================
Name        : strategy_event.hpp
Created on  : 03.12.2026
Author      : Andrei Tokmakov
Version     : 1.0
Copyright   : Your copyright notice
Description : strategy_event.hpp
============================================================================**/

#pragma once

#include "execution/model/execution_report.hpp"
#include "order_management/model/order.hpp"

#include <variant>

namespace trading::strategy
{
    struct StrategyOrderEvent
    {
        StrategyId strategyId {};
        OrderId orderId {};
        InstrumentId instrument {};
        OrderStatus status { OrderStatus::Unknown };
    };

    struct StrategyExecutionEvent
    {
        StrategyId strategyId {};
        OrderId orderId {};
        execution::ExecutionReport report {};
    };

    using StrategyEvent = std::variant<
        StrategyOrderEvent,
        StrategyExecutionEvent
    >;
}