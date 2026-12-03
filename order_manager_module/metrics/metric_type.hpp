/**============================================================================
Name        : metric_type.hpp
Created on  : 29.08.2026
Author      : Andrei Tokmakov
Description : Defines metric types collected by the trading system.
============================================================================**/

#pragma once

#include <cstdint>

namespace trading::metrics
{
    enum class MetricType : uint16_t
    {
        // Market Data
        MarketDataReceived,
        MarketDataParsed,
        MarketDataParseErrors,
        MarketDataSequenceErrors,
        MarketDataSnapshots,
        MarketDataSnapshotsFetchFailed,
        MarketDataSnapshotApplyFailed,
        MarketDataUpdates,

        // Order Book
        OrderBookUpdates,
        OrderBookRebuilds,
        OrderBookSequenceErrors,

        // Strategy
        StrategySignals,
        StrategySignalsRejected,

        // Risk
        RiskChecks,
        RiskAccepted,
        RiskRejected,

        // Order Management
        OrderRequests,
        OrdersSubmitted,
        OrdersRejected,
        OrdersCancelled,
        OrdersAmended,
        OrdersCompleted,
        InvalidOrdersRequest,

        // Execution
        ExecutionReports,
        ExecutionAcknowledgements,
        ExecutionRejects,
        ExecutionFills,
        ExecutionPartiallyFilled,
        ExecutionFullyFilled,
        ExecutionCancels,
        ExecutionErrors,
        InvalidExecutionReport,

        // Position / Trading State
        PositionUpdates,
        PositionLimitBreaches,
        ExposureLimitBreaches,
        TradingHaltEvents,
        TradingResumeEvents,

        // Connectivity / Gateways
        GatewayConnections,
        GatewayDisconnections,
        GatewayReconnects,
        GatewayErrors,

        // Performance / Latency
        MarketDataLatency,
        OrderBookLatency,
        StrategyLatency,
        RiskLatency,
        OrderSubmissionLatency,
        ExecutionLatency,
        EndToEndLatency,

        // Errors
        Errors,
        ComponentErrors,
        FatalErrors,

        _Count
    };
}
