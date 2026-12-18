/**============================================================================
Name        : test_execution_reports.cpp
Created on  : 11.12.2026
Author      : Andrei Tokmakov
Description : OMS order creation tests
============================================================================**/


#include "oms_fixture.hpp"
#include "test_support/testing.hpp"

#include <source_location>
#include <string>

namespace oms::execution_reports
{
    using namespace trading;

    using testing::AssertEqual;
    using testing::AssertNotNull;
    using testing::AssertTrue;
    using testing::Action::Terminate;

    using strategy::StrategyEvent;
    using strategy::StrategyOrderEvent;
    using strategy::StrategyExecutionEvent;

    using order_management::Order;
    using order_management::OrderRequest;

    using execution::ExecutionReport;
    using execution::OrderSubmissionEvent;
    using execution::OrderSubmissionResult;
    using execution::OrderResponse;

    using position::Position;

    struct OrderRequestParams
    {
        InstrumentId instrument { 1 };
        Side side { Side::Buy };
        OrderType type { OrderType::Limit };
        TimeInForce timeInForce { TimeInForce::GTC };
        Price price { 100 };
        Quantity quantity { 10 };
        StrategyId strategyId { 1 };
        Timestamp timestamp {};
    };

    [[nodiscard]]
    OrderRequest makeRequest(const OrderRequestParams& params = {}) noexcept
    {
        return {
            .instrument = params.instrument,
            .side = params.side,
            .type = params.type,
            .timeInForce = params.timeInForce,
            .price = params.price,
            .quantity = params.quantity,
            .strategyId = params.strategyId,
            .timestamp = params.timestamp
        };
    }

    [[nodiscard]]
    OrderSubmissionEvent makeSuccessEvent(const OrderId orderId,
                                          const ExchangeOrderId exchangeOrderId)
    {
        return {
            .orderId = orderId,
            .response = OrderResponse { OrderSubmissionResult {
                .clientOrderId = orderId,
                .exchangeOrderId = exchangeOrderId,
                .status = OrderStatus::New
            }},
            .completionTimestamp = {}
        };
    }

    [[nodiscard]]
    ExecutionReport makeReport(const OrderId orderId,
                               const ExecType execType,
                               const OrderStatus status = OrderStatus::Unknown,
                               const Quantity lastQuantity = {},
                               const Quantity cumulativeQuantity = {},
                               const Price lastPrice = Price { 100 },
                               const SequenceNumber sequenceNumber = 1,
                               const ExchangeOrderId exchangeOrderId = {})
    {
        return {
            .clientOrderId = orderId,
            .exchangeOrderId = exchangeOrderId,
            .instrument = InstrumentId { 1 },
            .side = Side::Buy,
            .execType = execType,
            .status = status,
            .executionId = std::to_string(sequenceNumber),
            .lastPrice = lastPrice,
            .lastQuantity = lastQuantity,
            .cumulativeQuantity = cumulativeQuantity,
            .leavesQuantity = {},
            .sequenceNumber = sequenceNumber,
            .exchangeTimestamp = {},
            .receiveTimestamp = {}
        };
    }

    void prepareOrder(tests::OmsFixture& fixture,
                       const OrderId orderId = OrderId { 1 },
                       const ExchangeOrderId exchangeOrderId = ExchangeOrderId { 12345 },
                       const OrderRequestParams& params = {})
    {
        fixture.sendStrategyCommand(makeRequest(params));
        fixture.sendExecutionResult(makeSuccessEvent(orderId, exchangeOrderId));
    }

    [[nodiscard]]
    StrategyOrderEvent popStrategyOrderEvent(tests::OmsFixture& fixture,
                                             const std::source_location location = std::source_location::current())
    {
        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent", Terminate, location);
        return *orderEvent;
    }

    [[nodiscard]]
    StrategyExecutionEvent popExecutionEvent(tests::OmsFixture& fixture,
                                             const std::source_location location = std::source_location::current())
    {
        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyExecutionEvent* executionEvent = std::get_if<StrategyExecutionEvent>(&event);

        AssertNotNull(executionEvent, "Expected StrategyExecutionEvent", Terminate, location);
        return *executionEvent;
    }

    void checkOrderStatus(const tests::OmsFixture& fixture,
                          const OrderId orderId,
                          const OrderStatus expectedStatus,
                          const std::source_location location = std::source_location::current())
    {
        const Order* order = fixture.findOrder(orderId);

        AssertNotNull(order, "Expected Order to exist", Terminate, location);
        AssertEqual(expectedStatus, order->status, Terminate, location);
    }

    void checkFilledQuantity(const tests::OmsFixture& fixture,
                             const OrderId orderId,
                             const Quantity expectedQuantity,
                             const std::source_location location = std::source_location::current())
    {
        const Order* order = fixture.findOrder(orderId);

        AssertNotNull(order, "Expected Order to exist", Terminate, location);
        AssertEqual(expectedQuantity, order->filledQuantity, Terminate, location );
    }

    void checkPositionQuantity(const tests::OmsFixture& fixture,
                               const InstrumentId instrument,
                               const Quantity expectedQuantity,
                               const std::source_location location = std::source_location::current())
    {
        const Position* position = fixture.findPosition(instrument);
        AssertNotNull(position, "Expected Position to exist", Terminate, location);
        AssertEqual(expectedQuantity, position->quantity(), Terminate, location);
    }
}

namespace oms::execution_reports
{
    /**
     * Verifies that an ExecutionReport with ExecType::New
     * transitions an existing order to New.
     *
     * Test scenario:
     * 1. Submit a valid order.
     * 2. Process a successful submission result.
     * 3. Send an ExecutionReport with ExecType::New.
     * 4. Verify the order status and the StrategyOrderEvent.
     */
    void testExecutionReportNew()
    {
        constexpr OrderId orderId { 1 };
        constexpr ExchangeOrderId exchangeOrderId { 12345 };

        tests::OmsFixture fixture {};
        prepareOrder(fixture, orderId, exchangeOrderId);

        fixture.sendExecutionResult(makeReport(orderId, ExecType::New, OrderStatus::New,
            {},
            {},
            Price { 100 },
            1,
            exchangeOrderId
        ));

        fixture.run();

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);
        const StrategyOrderEvent submissionEvent = popStrategyOrderEvent(fixture);
        const StrategyOrderEvent newEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingNew, pendingEvent.status);
        AssertEqual(OrderStatus::New, submissionEvent.status);
        AssertEqual(OrderStatus::New, newEvent.status);

        AssertEqual(orderId, newEvent.orderId);
        AssertEqual(StrategyId { 1 }, newEvent.strategyId);
        AssertEqual(InstrumentId { 1 }, newEvent.instrument);

        checkOrderStatus(fixture, orderId, OrderStatus::New);
        AssertTrue(!fixture.hasStrategyEvent(), "Unexpected additional StrategyEvent");
    }

    /**
     * Verifies that a partial execution updates filledQuantity,
     * Position and order status.
     *
     * Test scenario:
     * 1. Submit an order with quantity 10.
     * 2. Receive a Trade report for quantity 4.
     * 3. Verify filledQuantity is 4.
     * 4. Verify the position quantity is 4.
     * 5. Verify the order status is PartiallyFilled.
     * 6. Verify Strategy receives the execution event.
     */
    void testPartialFill()
    {
        constexpr OrderId orderId { 1 };
        constexpr InstrumentId instrument { 1 };

        tests::OmsFixture fixture {};

        prepareOrder(fixture);

        fixture.sendExecutionResult(makeReport(orderId, ExecType::Trade, OrderStatus::PartiallyFilled,
            Quantity { 4 },
            Quantity { 4 },
            Price { 100 }
        ));

        fixture.run();

        const auto _ = popStrategyOrderEvent(fixture);
        const auto _ = popStrategyOrderEvent(fixture);

        const StrategyExecutionEvent executionEvent = popExecutionEvent(fixture);
        const StrategyOrderEvent orderEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, executionEvent.orderId);
        AssertEqual(StrategyId { 1 }, executionEvent.strategyId);
        AssertEqual(ExecType::Trade, executionEvent.report.execType);
        AssertEqual(Quantity { 4 }, executionEvent.report.lastQuantity);

        AssertEqual(OrderStatus::PartiallyFilled, orderEvent.status);

        checkOrderStatus(fixture, orderId, OrderStatus::PartiallyFilled);
        checkFilledQuantity(fixture, orderId, Quantity { 4 });
        checkPositionQuantity(fixture, instrument, Quantity { 4 });

        AssertTrue(!fixture.hasStrategyEvent(), "Unexpected additional StrategyEvent");
    }

    /**
     * Verifies that a full execution transitions an order to Filled.
     *
     * Test scenario:
     * 1. Submit an order with quantity 10.
     * 2. Receive a Trade report with cumulativeQuantity equal to 10.
     * 3. Verify filledQuantity is 10.
     * 4. Verify the position quantity is 10.
     * 5. Verify the order status is Filled.
     */
    void testFullFill()
    {
        constexpr OrderId orderId { 1 };
        constexpr InstrumentId instrument { 1 };

        tests::OmsFixture fixture {};
        prepareOrder(fixture);

        fixture.sendExecutionResult(makeReport(orderId, ExecType::Trade, OrderStatus::Filled,
            Quantity { 10 },
            Quantity { 10 },
            Price { 100 }
        ));

        fixture.run();

        const auto _ = popStrategyOrderEvent(fixture);
        const auto _ = popStrategyOrderEvent(fixture);

        const StrategyExecutionEvent executionEvent = popExecutionEvent(fixture);
        const StrategyOrderEvent orderEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, executionEvent.orderId);
        AssertEqual(OrderStatus::Filled, orderEvent.status);

        checkOrderStatus(fixture, orderId, OrderStatus::Filled);
        checkFilledQuantity(fixture, orderId, Quantity { 10 });
        checkPositionQuantity(fixture, instrument, Quantity { 10 });

        AssertTrue(!fixture.hasStrategyEvent(), "Unexpected additional StrategyEvent");
    }

    /**
     * Verifies that multiple partial executions accumulate correctly.
     *
     * Test scenario:
     * 1. Submit an order with quantity 10.
     * 2. Receive a partial execution for quantity 4.
     * 3. Receive another partial execution for quantity 3.
     * 4. Verify filledQuantity is 7, not 3 or 4.
     * 5. Verify the position quantity is 7.
     * 6. Verify the order remains PartiallyFilled.
     */
    void testMultiplePartialFills()
    {
        constexpr OrderId orderId { 1 };
        constexpr InstrumentId instrument { 1 };

        tests::OmsFixture fixture {};
        prepareOrder(fixture);

        fixture.sendExecutionResult(makeReport(orderId, ExecType::Trade, OrderStatus::PartiallyFilled,
            Quantity { 4 },
            Quantity { 4 },
            Price { 100 },
            1
        ));

        fixture.sendExecutionResult(makeReport(orderId, ExecType::Trade, OrderStatus::PartiallyFilled,
            Quantity { 3 },
            Quantity { 7 },
            Price { 101 },
            2
        ));

        fixture.run();

        const auto _ = popStrategyOrderEvent(fixture);
        const auto _ = popStrategyOrderEvent(fixture);

        const StrategyExecutionEvent firstExecution = popExecutionEvent(fixture);
        const StrategyOrderEvent firstOrderEvent    = popStrategyOrderEvent(fixture);

        const StrategyExecutionEvent secondExecution = popExecutionEvent(fixture);
        const StrategyOrderEvent secondOrderEvent    = popStrategyOrderEvent(fixture);

        AssertEqual(Quantity { 4 }, firstExecution.report.lastQuantity);
        AssertEqual(Quantity { 3 }, secondExecution.report.lastQuantity);

        AssertEqual(OrderStatus::PartiallyFilled, firstOrderEvent.status);
        AssertEqual(OrderStatus::PartiallyFilled, secondOrderEvent.status);

        checkOrderStatus(fixture, orderId, OrderStatus::PartiallyFilled);
        checkFilledQuantity(fixture, orderId, Quantity { 7 });
        checkPositionQuantity(fixture, instrument, Quantity { 7 });

        AssertTrue(!fixture.hasStrategyEvent(), "Unexpected additional StrategyEvent");
    }

    /**
     * Verifies the transition from partial execution to full execution.
     *
     * Test scenario:
     * 1. Submit an order with quantity 10.
     * 2. Receive a partial execution for quantity 4.
     * 3. Receive a second execution bringing cumulativeQuantity to 10.
     * 4. Verify the order transitions from PartiallyFilled to Filled.
     * 5. Verify the final filled quantity and position.
     */
    void testPartialFillThenFullFill()
    {
        constexpr OrderId orderId { 1 };
        constexpr InstrumentId instrument { 1 };

        tests::OmsFixture fixture {};
        prepareOrder(fixture);

        fixture.sendExecutionResult(makeReport(orderId, ExecType::Trade, OrderStatus::PartiallyFilled,
            Quantity { 4 },
            Quantity { 4 },
            Price { 100 },
            1
        ));
        fixture.sendExecutionResult(makeReport(orderId, ExecType::Trade, OrderStatus::Filled,
            Quantity { 6 },
            Quantity { 10 },
            Price { 101 },
            2
        ));

        fixture.run();

        const auto _ = popStrategyOrderEvent(fixture);
        const auto _ = popStrategyOrderEvent(fixture);
        const auto _ = popExecutionEvent(fixture);
        const StrategyOrderEvent partialEvent = popStrategyOrderEvent(fixture);

        const auto _ = popExecutionEvent(fixture);
        const StrategyOrderEvent filledEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PartiallyFilled, partialEvent.status);
        AssertEqual(OrderStatus::Filled, filledEvent.status);

        checkOrderStatus(fixture, orderId, OrderStatus::Filled);
        checkFilledQuantity(fixture, orderId, Quantity { 10 });
        checkPositionQuantity(fixture, instrument, Quantity { 10 });

        AssertTrue(!fixture.hasStrategyEvent(), "Unexpected additional StrategyEvent");
    }

    /**
     * Verifies that an ExecutionReport for an unknown order is ignored.
     *
     * Test scenario:
     * 1. Create one valid order.
     * 2. Send an ExecutionReport referencing a different OrderId.
     * 3. Verify the existing order remains unchanged.
     * 4. Verify no position is created for the unknown report.
     * 5. Verify no additional StrategyEvent is published.
     */
    void testExecutionReportUnknownOrder()
    {
        constexpr OrderId orderId { 1 };
        constexpr OrderId unknownOrderId { 999 };
        constexpr InstrumentId instrument { 1 };

        tests::OmsFixture fixture {};
        prepareOrder(fixture);

        fixture.sendExecutionResult(makeReport(unknownOrderId, ExecType::Trade, OrderStatus::Filled,
            Quantity { 10 },
            Quantity { 10 },
            Price { 100 }
        ));

        fixture.run();

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);
        const StrategyOrderEvent newEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingNew, pendingEvent.status);
        AssertEqual(OrderStatus::New, newEvent.status);

        AssertEqual(std::size_t { 1 }, fixture.orderCount());

        checkOrderStatus(fixture, orderId, OrderStatus::New);
        checkFilledQuantity(fixture, orderId, Quantity {});

        AssertTrue(fixture.findPosition(instrument) == nullptr, "Unknown ExecutionReport must not create a Position");
        AssertTrue(!fixture.hasStrategyEvent(), "Unknown ExecutionReport must not publish StrategyEvent");
    }

    /**
     * Verifies that a duplicate Trade report does not double-count execution.
     *
     * Test scenario:
     * 1. Submit an order with quantity 10.
     * 2. Send the same Trade report twice.
     * 3. Verify filledQuantity remains 4.
     * 4. Verify position quantity remains 4.
     * 5. Verify Strategy receives only one StrategyExecutionEvent.
     *
     * Note:
     * This test checks duplicate accounting. Full event-level idempotency
     * requires an explicit contract for duplicate report publication.
     */
    void testDuplicateExecutionReport()
    {
        constexpr OrderId orderId { 1 };
        constexpr InstrumentId instrument { 1 };

        const ExecutionReport report = makeReport(
            orderId,
            ExecType::Trade,
            OrderStatus::PartiallyFilled,
            Quantity { 4 },
            Quantity { 4 },
            Price { 100 },
            1
        );

        tests::OmsFixture fixture {};

        prepareOrder(fixture);

        fixture.sendExecutionResult(report);
        fixture.sendExecutionResult(report);

        fixture.run();

        const auto _ = popStrategyOrderEvent(fixture);
        const auto _ = popStrategyOrderEvent(fixture);

        const StrategyExecutionEvent executionEvent = popExecutionEvent(fixture);

        AssertEqual(orderId, executionEvent.orderId);

        const StrategyOrderEvent firstTradeEvent = popStrategyOrderEvent(fixture);
        const StrategyOrderEvent duplicateTradeEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PartiallyFilled, firstTradeEvent.status);
        AssertEqual(OrderStatus::PartiallyFilled, duplicateTradeEvent.status);

        checkOrderStatus(fixture, orderId, OrderStatus::PartiallyFilled);
        checkFilledQuantity(fixture, orderId, Quantity { 4 });
        checkPositionQuantity(fixture, instrument, Quantity { 4 });

        AssertTrue(
            !fixture.hasStrategyEvent(),
            "Unexpected additional StrategyEvent"
        );
    }

    /**
     * Verifies that ExchangeOrderId from an ExecutionReport is saved in OMS.
     *
     * Test scenario:
     * 1. Submit a valid order.
     * 2. Receive an ExecutionReport containing ExchangeOrderId.
     * 3. Verify OMS stores the ExchangeOrderId.
     * 4. Verify the order remains in New status.
     */
    void testExecutionReportExchangeOrderId()
    {
        constexpr OrderId orderId { 1 };
        constexpr ExchangeOrderId expectedExchangeOrderId { 987654 };

        tests::OmsFixture fixture {};

        prepareOrder(fixture, orderId);

        fixture.sendExecutionResult(makeReport(orderId, ExecType::New, OrderStatus::New,
            {},
            {},
            Price { 100 },
            1,
            expectedExchangeOrderId
        ));

        fixture.run();

        const auto _ = popStrategyOrderEvent(fixture);
        const auto _ = popStrategyOrderEvent(fixture);

        const StrategyOrderEvent newEvent = popStrategyOrderEvent(fixture);
        AssertEqual(OrderStatus::New, newEvent.status);

        const Order* order = fixture.findOrder(orderId);

        AssertNotNull(order, "Expected Order to exist", Terminate);
        AssertEqual(expectedExchangeOrderId, order->exchangeOrderId);
        AssertEqual(OrderStatus::New, order->status);
        AssertTrue(!fixture.hasStrategyEvent(), "Unexpected additional StrategyEvent");
    }

    /**
     * Verifies that order status is consistent with cumulativeQuantity
     * and leavesQuantity.
     *
     * Test scenario:
     * 1. Submit an order with quantity 10.
     * 2. Receive a Trade report with cumulativeQuantity 4 and leavesQuantity 6.
     * 3. Verify the order status is PartiallyFilled.
     * 4. Verify filledQuantity is 4.
     * 5. Verify position quantity is 4.
     *
     * The report does not explicitly specify status. OMS must derive it
     * from the execution quantities.
     */

    void testExecutionReportStatusConsistency()
    {
        constexpr OrderId orderId { 1 };
        constexpr InstrumentId instrument { 1 };

        tests::OmsFixture fixture {};

        prepareOrder(fixture);

        ExecutionReport report = makeReport(orderId, ExecType::Trade, OrderStatus::Unknown,
            Quantity { 4 },
            Quantity { 4 },
            Price { 100 }
        );

        report.leavesQuantity = Quantity { 6 };

        fixture.sendExecutionResult(report);

        fixture.run();

        const auto _ = popStrategyOrderEvent(fixture);
        const auto _ = popStrategyOrderEvent(fixture);

        const StrategyExecutionEvent executionEvent = popExecutionEvent(fixture);
        const StrategyOrderEvent orderEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::Unknown, executionEvent.report.status);
        AssertEqual(Quantity { 4 }, executionEvent.report.cumulativeQuantity);
        AssertEqual(Quantity { 6 }, executionEvent.report.leavesQuantity.value());

        AssertEqual(OrderStatus::PartiallyFilled, orderEvent.status);

        checkOrderStatus(fixture, orderId, OrderStatus::PartiallyFilled);
        checkFilledQuantity(fixture, orderId, Quantity { 4 });
        checkPositionQuantity(fixture, instrument, Quantity { 4 });

        AssertTrue(!fixture.hasStrategyEvent(), "Unexpected additional StrategyEvent");
    }
}