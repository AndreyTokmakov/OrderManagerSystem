/**
*============================================================================
 *Name        : execution_report.hpp
 *Created on  : 16.08.2026
 *Author      : Andrei Tokmakov
 *Description : execution_report.hpp
 *============================================================================
 */

#pragma once

#include "core/price.hpp"
#include "core/quantity.hpp"
#include "core/types.hpp"
#include "core/timestamp.hpp"

#include <optional>
#include <string>

namespace trading::execution
{
    struct ExecutionReport
    {
        OrderId clientOrderId {};
        ExchangeOrderId exchangeOrderId {};

        InstrumentId instrument {};
        Side side { Side::Buy };

        ExecType execType { ExecType::Status };
        OrderStatus status { OrderStatus::Unknown };

        std::string executionId {};

        Price lastPrice {};
        Quantity lastQuantity {};

        Quantity cumulativeQuantity {};
        std::optional<Quantity> leavesQuantity {};

        SequenceNumber sequenceNumber {};

        std::optional<Timestamp> exchangeTimestamp {};
        std::optional<Timestamp> receiveTimestamp {};
    };
}