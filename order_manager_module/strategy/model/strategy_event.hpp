/**
============================================================================
Name        : strategy_event.hpp
Created on  : 03.12.2026
Author      : Andrei Tokmakov
Version     : 1.0
Copyright   : Your copyright notice
Description : Events published by OMS to Strategy Module.
============================================================================
*/

#pragma once

#include "execution/model/execution_report.hpp"
#include "order_management/model/order.hpp"

#include <variant>

namespace trading::strategy
{
    /**
     * Reports a change in the state of an order managed by OMS.
     *
     * Provides Strategy with the order identifier, instrument and
     * current order status.
     *
     * Used by Strategy to maintain its local view of order states
     * without directly accessing OMS internal data.
     */
    struct StrategyOrderEvent
    {
        StrategyId strategyId {};
        OrderId orderId {};
        InstrumentId instrument {};
        OrderStatus status { OrderStatus::Unknown };
    };

    /**
     * Reports an execution received and processed by OMS.
     *
     * Contains the original ExecutionReport with information about
     * the exchange execution, including execution price, quantity,
     * cumulative quantity and execution type.
     *
     * The strategyId and orderId identify the strategy and OMS order
     * associated with the execution.
     *
     * Used by Strategy to track fills and update its trading state.
     */
    struct StrategyExecutionEvent
    {
        StrategyId strategyId {};
        OrderId orderId {};
        execution::ExecutionReport report {};
    };

    /**
     * Common event type used for communication from OMS to Strategy Module.
     *
     * Provides information about order state changes and executions.
     *
     * Strategy consumes these events to maintain its local order state
     * and react to changes in order execution.
     */
    using StrategyEvent = std::variant<
        StrategyOrderEvent,
        StrategyExecutionEvent
    >;
}
