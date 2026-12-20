/**============================================================================
Name        : test_order_lifecycle.cpp
Created on  : 19.12.2026
Author      : Andrei Tokmakov
Description : OMS Order lifecycle tests
============================================================================**/

#include "oms_fixture.hpp"
#include "test_support/testing.hpp"

#include <array>
#include <cstddef>
#include <expected>
#include <optional>

namespace
{
    using namespace trading;

    using testing::AssertEqual;
    using testing::AssertNotNull;
    using testing::AssertTrue;

    using order_management::Order;
    using order_management::OrderCancelRequest;
    using order_management::OrderReplaceRequest;
    using order_management::OrderRequest;
    using order_management::StrategyOrderCommand;

    using strategy::StrategyEvent;
    using strategy::StrategyExecutionEvent;
    using strategy::StrategyOrderEvent;

    using execution::CancelOrderCommand;
    using execution::CreateOrderCommand;
    using execution::ErrorCode;
    using execution::ExecutionCommand;
    using execution::ExecutionReport;
    using execution::OrderCancellationEvent;
    using execution::OrderCancellationResult;
    using execution::OrderGatewayError;
    using execution::OrderResponse;
    using execution::OrderReplacementEvent;
    using execution::OrderReplacementResult;
    using execution::OrderSubmissionEvent;
    using execution::OrderSubmissionResult;
    using execution::ReplaceResponse;

    constexpr InstrumentId INSTRUMENT_ID { 1 };
    constexpr StrategyId STRATEGY_ID { 7 };
    constexpr StrategyId OTHER_STRATEGY_ID { 8 };

    constexpr OrderId UNKNOWN_ORDER_ID { 999 };

    constexpr ExchangeOrderId EXCHANGE_ORDER_ID { 12345 };

    constexpr Quantity ORDER_QUANTITY { 100 };
    constexpr Quantity PARTIAL_QUANTITY { 40 };

    constexpr Price ORDER_PRICE { 100 };
    constexpr Price REPLACED_PRICE { 101 };

    [[nodiscard]]
    OrderRequest makeOrderRequest(const StrategyId strategyId = STRATEGY_ID) noexcept
    {
        return {
            .instrument = INSTRUMENT_ID,
            .side = Side::Buy,
            .type = OrderType::Limit,
            .timeInForce = TimeInForce::GTC,
            .price = ORDER_PRICE,
            .quantity = ORDER_QUANTITY,
            .strategyId = strategyId,
            .timestamp = {}
        };
    }

    [[nodiscard]]
    OrderCancelRequest makeCancelRequest(const OrderId orderId,
                                         const StrategyId strategyId = STRATEGY_ID) noexcept
    {
        return {
            .orderId = orderId,
            .strategyId = strategyId,
            .timestamp = {}
        };
    }

    [[nodiscard]]
    OrderReplaceRequest makeReplaceRequest(const OrderId orderId) noexcept
    {
        return {
            .orderId = orderId,
            .price = REPLACED_PRICE,
            .quantity = std::nullopt,
            .strategyId = STRATEGY_ID,
            .timestamp = {}
        };
    }

    [[nodiscard]]
    StrategyOrderEvent popStrategyOrderEvent(tests::OmsFixture& fixture)
    {
        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent");
        return *orderEvent;
    }

    [[nodiscard]]
    CreateOrderCommand popCreateOrderExecutionCommand(tests::OmsFixture& fixture)
    {
        const ExecutionCommand command = fixture.popExecutionCommand();
        const CreateOrderCommand* createCommand = std::get_if<CreateOrderCommand>(&command);

        AssertNotNull(createCommand, "Expected CreateOrderCommand");
        return *createCommand;
    }

    [[nodiscard]]
    CancelOrderCommand popCancelOrderExecutionCommand(tests::OmsFixture& fixture)
    {
        const ExecutionCommand command = fixture.popExecutionCommand();
        const CancelOrderCommand* cancelCommand = std::get_if<CancelOrderCommand>(&command);

        AssertNotNull(cancelCommand, "Expected CancelOrderCommand");
        return *cancelCommand;
    }

    [[nodiscard]]
    OrderSubmissionEvent makeSubmissionSuccess(const OrderId orderId,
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
    OrderSubmissionEvent makeSubmissionRejected(const OrderId orderId)
    {
        return {
            .orderId = orderId,
            .response = std::unexpected { OrderGatewayError {
                .code = ErrorCode::ExchangeRejected,
                .exchangeErrorCode = 0,
                .message = "Test submission rejection"
            }},
            .completionTimestamp = {}
        };
    }

    [[nodiscard]]
    OrderCancellationEvent makeCancellationSuccess(const OrderId orderId,
                                                   const ExchangeOrderId exchangeOrderId)
    {
        return {
            .orderId = orderId,
            .response = OrderCancellationResult {
                .exchangeOrderId = exchangeOrderId,
                .status = OrderStatus::Canceled
            },
            .completionTimestamp = {}
        };
    }

    [[nodiscard]]
    OrderCancellationEvent makeCancellationRejected(const OrderId orderId)
    {
        return {
            .orderId = orderId,
            .response = std::unexpected {OrderGatewayError {
                .code = ErrorCode::ExchangeRejected,
                .exchangeErrorCode = 0,
                .message = "Test cancellation rejection"
            }},
            .completionTimestamp = {}
        };
    }

    [[nodiscard]]
    OrderReplacementEvent makeReplacementSuccess(const OrderId orderId)
    {
        return {
            .orderId = orderId,
            .response = ReplaceResponse {OrderReplacementResult {
                .clientOrderId = orderId,
                .exchangeOrderId = EXCHANGE_ORDER_ID,
                .price = REPLACED_PRICE,
                .quantity = ORDER_QUANTITY,
                .status = OrderStatus::New
            }},
            .completionTimestamp = {}
        };
    }

    [[nodiscard]]
    OrderReplacementEvent makeReplacementRejected(const OrderId orderId)
    {
        return {
            .orderId = orderId,
            .response = std::unexpected {OrderGatewayError {
                .code = ErrorCode::ExchangeRejected,
                .exchangeErrorCode = 0,
                .message = "Test replacement rejection"
            }},
            .completionTimestamp = {}
        };
    }

    [[nodiscard]]
    ExecutionReport makeExecutionReport(const OrderId orderId,
                                        const ExecType execType,
                                        const Quantity cumulativeQuantity = {},
                                        const OrderStatus status = OrderStatus::Unknown)
    {
        ExecutionReport report {};

        report.clientOrderId = orderId;
        report.instrument = INSTRUMENT_ID;
        report.side = Side::Buy;
        report.execType = execType;
        report.lastPrice = ORDER_PRICE;
        report.cumulativeQuantity = cumulativeQuantity;
        report.status = status;

        return report;
    }

    void checkOrderStatus(const tests::OmsFixture& fixture,
                          const OrderId orderId,
                          const OrderStatus expectedStatus)
    {
        const Order* order = fixture.findOrder(orderId);

        AssertNotNull(order, "Expected Order to exist");
        AssertEqual(expectedStatus, order->status);
    }

    [[nodiscard]]
    OrderId createPendingNewOrder(tests::OmsFixture& fixture)
    {
        const OrderId orderId = fixture.nextOrderId();

        fixture.sendStrategyCommand(StrategyOrderCommand { makeOrderRequest() });

        // Receiving the event confirms that OMS processed the command.
        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);
        AssertEqual(orderId, pendingEvent.orderId);
        AssertEqual(OrderStatus::PendingNew, pendingEvent.status);

        const CreateOrderCommand command = popCreateOrderExecutionCommand(fixture);
        AssertEqual(orderId, command.orderId);

        return orderId;
    }

    [[nodiscard]]
    OrderId createNewOrder(tests::OmsFixture& fixture)
    {
        const OrderId orderId = createPendingNewOrder(fixture);

        fixture.sendExecutionResult(makeSubmissionSuccess(orderId, EXCHANGE_ORDER_ID));
        const StrategyOrderEvent newEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, newEvent.orderId);
        AssertEqual(OrderStatus::New, newEvent.status);

        const Order* order = fixture.findOrder(orderId);

        AssertNotNull(order);
        AssertEqual(EXCHANGE_ORDER_ID, order->exchangeOrderId);

        return orderId;
    }

    void sendTrade(tests::OmsFixture& fixture,
                   const OrderId orderId,
                   const Quantity cumulativeQuantity,
                   const OrderStatus status)
    {
        fixture.sendExecutionResult(makeExecutionReport(orderId, ExecType::Trade, cumulativeQuantity, status));

        const StrategyEvent executionEvent = fixture.popStrategyEvent();
        AssertTrue(std::holds_alternative<StrategyExecutionEvent>(executionEvent));

        const StrategyOrderEvent orderEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, orderEvent.orderId);
        AssertEqual(status, orderEvent.status);
    }

    void cancelOrder(tests::OmsFixture& fixture, const OrderId orderId)
    {
        fixture.sendStrategyCommand(StrategyOrderCommand { makeCancelRequest(orderId) });
    }

    void acknowledgeCancellation(tests::OmsFixture& fixture, const OrderId orderId)
    {
        fixture.sendExecutionResult(makeCancellationSuccess(orderId, EXCHANGE_ORDER_ID));

        const StrategyOrderEvent event = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, event.orderId);
        AssertEqual(OrderStatus::Canceled, event.status);
    }

    void makeTerminalOrder(tests::OmsFixture& fixture,
                           const OrderStatus terminalStatus,
                           const OrderId orderId)
    {
        switch (terminalStatus)
        {
            case OrderStatus::Filled:
            {
                sendTrade(fixture, orderId, ORDER_QUANTITY, OrderStatus::Filled);
                break;
            }

            case OrderStatus::Canceled:
            {
                cancelOrder(fixture, orderId);

                const StrategyOrderEvent event = popStrategyOrderEvent(fixture);
                AssertEqual(OrderStatus::PendingCancel, event.status);

                const CancelOrderCommand command = popCancelOrderExecutionCommand(fixture);

                AssertEqual(orderId, command.orderId);

                acknowledgeCancellation(fixture, orderId);
                break;
            }

            case OrderStatus::Rejected:
            {
                // This case is handled by testPendingNewToRejected.
                break;
            }

            case OrderStatus::Expired:
            {
                fixture.sendExecutionResult(makeExecutionReport(orderId, ExecType::Expired, {},OrderStatus::Expired));

                const StrategyOrderEvent event = popStrategyOrderEvent(fixture);
                AssertEqual(OrderStatus::Expired, event.status);
                break;
            }

            default:
                AssertTrue(false, "Expected terminal OrderStatus");
                break;
        }
    }
}

namespace oms::order_lifecycle
{
    /**
     * Checks that an order in the Filled state cannot be canceled.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send a Trade execution report with the full order quantity.
     * 3. Verify that the order transitions to Filled.
     * 4. Send a cancellation request for the filled order.
     * 5. Stop OMS and verify that the order state remains unchanged.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Execution --> OMS: ExecutionReport (Trade, cumulative quantity = ORDER_QUANTITY).
     * - OMS --> Strategy: StrategyExecutionEvent (trade execution).
     * - OMS --> Strategy: StrategyOrderEvent (Filled).
     * - Strategy --> OMS: StrategyOrderCommand (OrderCancelRequest).
     * - OMS: Ignores the cancellation request because the order is already Filled.
     * - OMS --> Strategy: No StrategyEvent generated for the cancellation request.
     * - OMS --> Execution: No CancelOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: Filled.
     * - Filled quantity: ORDER_QUANTITY.
     */
    void testCancelFilledOrder()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        sendTrade(fixture, orderId, ORDER_QUANTITY, OrderStatus::Filled);
        cancelOrder(fixture, orderId);

        // Cancellation of a terminal order produces no event.
        // Stop drains the input queues and joins the OMS thread.
        fixture.stop();

        checkOrderStatus(fixture, orderId, OrderStatus::Filled);

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks cancellation of a partially filled order.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send a Trade execution report for a partial quantity.
     * 3. Verify the PartiallyFilled state and filled quantity.
     * 4. Send a cancellation request.
     * 5. Verify the PendingCancel state.
     * 6. Verify the generated cancellation command.
     * 7. Send a successful cancellation response.
     * 8. Verify the Canceled state and preserved filled quantity.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Execution --> OMS: ExecutionReport (Trade, cumulative quantity = PARTIAL_QUANTITY).
     * - OMS --> Strategy: StrategyExecutionEvent (partial trade execution).
     * - OMS --> Strategy: StrategyOrderEvent (PartiallyFilled).
     * - Strategy --> OMS: StrategyOrderCommand (OrderCancelRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingCancel).
     * - OMS --> Execution: CancelOrderCommand.
     * - Execution --> OMS: OrderCancellationEvent (successful cancellation).
     * - OMS --> Strategy: StrategyOrderEvent (Canceled).
     *
     * Final state:
     * - OrderStatus: Canceled.
     * - Filled quantity: PARTIAL_QUANTITY.
     */
    void testCancelPartiallyFilledOrder()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        sendTrade(fixture, orderId, PARTIAL_QUANTITY, OrderStatus::PartiallyFilled);

        const Order* orderBeforeCancel = fixture.findOrder(orderId);

        AssertNotNull(orderBeforeCancel);
        AssertEqual(PARTIAL_QUANTITY, orderBeforeCancel->filledQuantity);

        cancelOrder(fixture, orderId);

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingCancel, pendingEvent.status);

        const CancelOrderCommand command = popCancelOrderExecutionCommand(fixture);

        AssertEqual(orderId, command.orderId);
        AssertEqual(EXCHANGE_ORDER_ID, command.exchangeOrderId);

        const Order* pendingOrder = fixture.findOrder(orderId);

        AssertNotNull(pendingOrder);
        AssertEqual(OrderStatus::PendingCancel, pendingOrder->status);
        AssertEqual(PARTIAL_QUANTITY, pendingOrder->filledQuantity);

        acknowledgeCancellation(fixture, orderId);

        const Order* canceledOrder = fixture.findOrder(orderId);

        AssertNotNull(canceledOrder);
        AssertEqual(OrderStatus::Canceled, canceledOrder->status);
        AssertEqual(PARTIAL_QUANTITY, canceledOrder->filledQuantity);
    }

    /**
     * Checks that a strategy cannot cancel an order owned by another strategy.
     *
     * Steps:
     * 1. Create a new order owned by STRATEGY_ID.
     * 2. Send a cancellation request from OTHER_STRATEGY_ID.
     * 3. Stop OMS and verify that the order remains New.
     * 4. Verify that no cancellation command or strategy event was published.
     *
     * Events flow:
     * - Strategy (STRATEGY_ID) --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy (STRATEGY_ID): StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy (STRATEGY_ID): StrategyOrderEvent (New).
     * - Strategy (OTHER_STRATEGY_ID) --> OMS: StrategyOrderCommand (OrderCancelRequest).
     * - OMS: Rejects the cancellation request because the strategy does not own the order.
     * - OMS --> Strategy: No StrategyOrderEvent generated for the unauthorized request.
     * - OMS --> Execution: No CancelOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: New.
     * - Order ownership remains with STRATEGY_ID.
     */
    void testCancelStrategyOwnership()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeCancelRequest(orderId, OTHER_STRATEGY_ID) }
        );

        // The request is intentionally ignored and produces no event.
        fixture.stop();

        checkOrderStatus(fixture, orderId, OrderStatus::New);

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that a cancellation request for an unknown order is ignored.
     *
     * Steps:
     * 1. Send a cancellation request for UNKNOWN_ORDER_ID.
     * 2. Stop OMS.
     * 3. Verify that no order was created.
     * 4. Verify that no strategy event or execution command was published.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderCancelRequest for UNKNOWN_ORDER_ID).
     * - OMS: Ignores the cancellation request because the order does not exist.
     * - OMS --> Strategy: No StrategyEvent generated.
     * - OMS --> Execution: No ExecutionCommand generated.
     *
     * Final state:
     * - Order collection is empty.
     * - No order state changes.
     */
    void testCancelUnknownOrder()
    {
        tests::OmsFixture fixture {};

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeCancelRequest(UNKNOWN_ORDER_ID) }
        );

        fixture.stop();

        AssertEqual(std::size_t { 0 }, fixture.orderCount());

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that an already canceled order cannot be canceled again.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send a cancellation request.
     * 3. Verify PendingCancel and the generated CancelOrderCommand.
     * 4. Send a successful cancellation response.
     * 5. Verify the Canceled state.
     * 6. Send another cancellation request for the same order.
     * 7. Verify that the second request produces no output.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (first OrderCancelRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingCancel).
     * - OMS --> Execution: CancelOrderCommand.
     * - Execution --> OMS: OrderCancellationEvent (successful cancellation).
     * - OMS --> Strategy: StrategyOrderEvent (Canceled).
     * - Strategy --> OMS: StrategyOrderCommand (second OrderCancelRequest).
     * - OMS: Ignores the second cancellation request because the order is Canceled.
     * - OMS --> Strategy: No event generated for the second cancellation request.
     * - OMS --> Execution: No additional CancelOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: Canceled.
     */
    void testCancelAlreadyCanceledOrder()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        cancelOrder(fixture, orderId);

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);
        AssertEqual(OrderStatus::PendingCancel, pendingEvent.status);

        const CancelOrderCommand command = popCancelOrderExecutionCommand(fixture);
        AssertEqual(orderId, command.orderId);

        acknowledgeCancellation(fixture, orderId);

        cancelOrder(fixture, orderId);

        fixture.stop();

        checkOrderStatus(fixture, orderId, OrderStatus::Canceled);

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that an order in PendingNew cannot be canceled.
     *
     * Steps:
     * 1. Submit a new order.
     * 2. Verify PendingNew and the generated CreateOrderCommand.
     * 3. Send a cancellation request before receiving the submission response.
     * 4. Stop OMS and verify that the order remains PendingNew.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Strategy --> OMS: StrategyOrderCommand (OrderCancelRequest).
     * - OMS: Ignores the cancellation request because the order is PendingNew.
     * - OMS --> Strategy: No event generated for the cancellation request.
     * - OMS --> Execution: No CancelOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: PendingNew.
     */
    void testCancelPendingNewOrder()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createPendingNewOrder(fixture);

        cancelOrder(fixture, orderId);

        fixture.stop();

        checkOrderStatus(fixture, orderId, OrderStatus::PendingNew);

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks the successful order submission state transition.
     *
     * Steps:
     * 1. Submit a new order.
     * 2. Receive the PendingNew event.
     * 3. Verify the generated CreateOrderCommand.
     * 4. Send a successful submission response.
     * 5. Verify the New state and assigned exchange order ID.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     *
     * Final state:
     * - OrderStatus: New.
     * - ExchangeOrderId: EXCHANGE_ORDER_ID.
     */
    void testPendingNewToNew()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        checkOrderStatus(fixture, orderId, OrderStatus::New);
    }

    /**
     * Checks the order submission rejection state transition.
     *
     * Steps:
     * 1. Submit a new order.
     * 2. Verify PendingNew and the generated CreateOrderCommand.
     * 3. Send a submission rejection response.
     * 4. Verify the Rejected state.
     * 5. Verify that the order is no longer open.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (ExchangeRejected).
     * - OMS --> Strategy: StrategyOrderEvent (Rejected).
     *
     * Final state:
     * - OrderStatus: Rejected.
     * - Order is not open.
     */
    void testPendingNewToRejected()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createPendingNewOrder(fixture);

        fixture.sendExecutionResult(makeSubmissionRejected(orderId));

        const StrategyOrderEvent event = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, event.orderId);
        AssertEqual(OrderStatus::Rejected, event.status);

        checkOrderStatus(fixture, orderId, OrderStatus::Rejected);

        AssertTrue(!fixture.isOrderOpen(orderId));
    }

    /**
     * Checks the transition from New to PartiallyFilled after a partial trade.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send a Trade execution report with a partial cumulative quantity.
     * 3. Verify the PartiallyFilled state.
     * 4. Verify the updated filled quantity.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Execution --> OMS: ExecutionReport (Trade, cumulative quantity = PARTIAL_QUANTITY).
     * - OMS --> Strategy: StrategyExecutionEvent (partial trade execution).
     * - OMS --> Strategy: StrategyOrderEvent (PartiallyFilled).
     *
     * Final state:
     * - OrderStatus: PartiallyFilled.
     * - Filled quantity: PARTIAL_QUANTITY.
     */
    void testNewToPartiallyFilled()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        sendTrade(fixture, orderId, PARTIAL_QUANTITY, OrderStatus::PartiallyFilled);

        const Order* order = fixture.findOrder(orderId);

        AssertNotNull(order);
        AssertEqual(PARTIAL_QUANTITY, order->filledQuantity);
        AssertEqual(OrderStatus::PartiallyFilled, order->status);
    }

    /**
     * Checks the transition from PartiallyFilled to Filled.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send a partial Trade execution report.
     * 3. Verify PartiallyFilled.
     * 4. Send another Trade execution report with the full cumulative quantity.
     * 5. Verify Filled and the final filled quantity.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Execution --> OMS: ExecutionReport (Trade, cumulative quantity = PARTIAL_QUANTITY).
     * - OMS --> Strategy: StrategyExecutionEvent.
     * - OMS --> Strategy: StrategyOrderEvent (PartiallyFilled).
     * - Execution --> OMS: ExecutionReport (Trade, cumulative quantity = ORDER_QUANTITY).
     * - OMS --> Strategy: StrategyExecutionEvent.
     * - OMS --> Strategy: StrategyOrderEvent (Filled).
     *
     * Final state:
     * - OrderStatus: Filled.
     * - Filled quantity: ORDER_QUANTITY.
     */
    void testPartiallyFilledToFilled()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        sendTrade(fixture, orderId, PARTIAL_QUANTITY, OrderStatus::PartiallyFilled);
        sendTrade(fixture, orderId, ORDER_QUANTITY, OrderStatus::Filled);

        const Order* order = fixture.findOrder(orderId);

        AssertNotNull(order);
        AssertEqual(ORDER_QUANTITY, order->filledQuantity);
        AssertEqual(OrderStatus::Filled, order->status);
    }

    /**
     * Checks the transition from New to PendingCancel.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send a cancellation request.
     * 3. Verify the PendingCancel state.
     * 4. Verify the generated CancelOrderCommand and its exchange order ID.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderCancelRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingCancel).
     * - OMS --> Execution: CancelOrderCommand.
     *
     * Final state:
     * - OrderStatus: PendingCancel.
     */
    void testNewToPendingCancel()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        cancelOrder(fixture, orderId);

        const StrategyOrderEvent event = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, event.orderId);
        AssertEqual(OrderStatus::PendingCancel, event.status);

        const CancelOrderCommand command = popCancelOrderExecutionCommand(fixture);

        AssertEqual(orderId, command.orderId);
        AssertEqual(EXCHANGE_ORDER_ID, command.exchangeOrderId);

        checkOrderStatus(fixture, orderId, OrderStatus::PendingCancel);
    }

    /**
     * Checks the successful cancellation state transition:
     * PendingCancel -> Canceled.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send a cancellation request.
     * 3. Verify PendingCancel and the generated CancelOrderCommand.
     * 4. Send a successful cancellation response.
     * 5. Verify the Canceled state.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderCancelRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingCancel).
     * - OMS --> Execution: CancelOrderCommand.
     * - Execution --> OMS: OrderCancellationEvent (successful cancellation).
     * - OMS --> Strategy: StrategyOrderEvent (Canceled).
     *
     * Final state:
     * - OrderStatus: Canceled.
     */
    void testPendingCancelToCanceled()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        cancelOrder(fixture, orderId);

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);
        AssertEqual(OrderStatus::PendingCancel, pendingEvent.status);

        const CancelOrderCommand command = popCancelOrderExecutionCommand(fixture);
        AssertEqual(orderId, command.orderId);

        acknowledgeCancellation(fixture, orderId);

        checkOrderStatus(fixture, orderId, OrderStatus::Canceled);
    }

    /**
     * Checks that a rejected cancellation restores the order to New.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send a cancellation request.
     * 3. Verify PendingCancel and the generated CancelOrderCommand.
     * 4. Send a cancellation rejection response.
     * 5. Verify that the order returns to New.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderCancelRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingCancel).
     * - OMS --> Execution: CancelOrderCommand.
     * - Execution --> OMS: OrderCancellationEvent (ExchangeRejected).
     * - OMS --> Strategy: StrategyOrderEvent (New, restored after cancellation rejection).
     *
     * Final state:
     * - OrderStatus: New.
     * - Order remains open and can be traded or canceled again.
     */
    void testPendingCancelToNew()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        cancelOrder(fixture, orderId);

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);
        AssertEqual(OrderStatus::PendingCancel, pendingEvent.status);

        const CancelOrderCommand command = popCancelOrderExecutionCommand(fixture);
        AssertEqual(orderId, command.orderId);

        fixture.sendExecutionResult(makeCancellationRejected(orderId));

        const StrategyOrderEvent rejectedEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, rejectedEvent.orderId);
        AssertEqual(OrderStatus::New, rejectedEvent.status);

        checkOrderStatus(fixture, orderId, OrderStatus::New);
    }

    /**
     * Checks the transition from New to PendingReplace.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send an order replacement request with a new price.
     * 3. Verify PendingReplace.
     * 4. Verify the generated ReplaceOrderCommand and its parameters.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest, price = REPLACED_PRICE).
     * - OMS --> Strategy: StrategyOrderEvent (PendingReplace).
     * - OMS --> Execution: ReplaceOrderCommand (new price = REPLACED_PRICE).
     *
     * Final state:
     * - OrderStatus: PendingReplace.
     * - Requested replacement price: REPLACED_PRICE.
     */
    void testNewToPendingReplace()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeReplaceRequest(orderId) }
        );

        const StrategyOrderEvent event = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, event.orderId);
        AssertEqual(OrderStatus::PendingReplace, event.status);

        const ExecutionCommand command = fixture.popExecutionCommand();
        const execution::ReplaceOrderCommand* replaceCommand = std::get_if<execution::ReplaceOrderCommand>(&command);

        AssertNotNull(replaceCommand);

        AssertEqual(orderId, replaceCommand->orderId);
        AssertEqual(EXCHANGE_ORDER_ID, replaceCommand->exchangeOrderId);
        AssertEqual(REPLACED_PRICE, replaceCommand->price);

        checkOrderStatus(fixture, orderId, OrderStatus::PendingReplace);
    }

    /**
     * Checks successful order replacement:
     * PendingReplace -> New.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send an order replacement request.
     * 3. Verify PendingReplace and the generated ReplaceOrderCommand.
     * 4. Send a successful replacement response.
     * 5. Verify that the order returns to New with the updated price.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest, price = REPLACED_PRICE).
     * - OMS --> Strategy: StrategyOrderEvent (PendingReplace).
     * - OMS --> Execution: ReplaceOrderCommand.
     * - Execution --> OMS: OrderReplacementEvent (successful replacement).
     * - OMS --> Strategy: StrategyOrderEvent (New, updated order parameters).
     *
     * Final state:
     * - OrderStatus: New.
     * - Order price: REPLACED_PRICE.
     */
    void testPendingReplaceToNew()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeReplaceRequest(orderId) }
        );

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingReplace, pendingEvent.status);

        const ExecutionCommand command = fixture.popExecutionCommand();

        AssertTrue(std::holds_alternative<execution::ReplaceOrderCommand>(command));

        fixture.sendExecutionResult(makeReplacementSuccess(orderId));

        const StrategyOrderEvent newEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, newEvent.orderId);
        AssertEqual(OrderStatus::New, newEvent.status);

        const Order* order = fixture.findOrder(orderId);

        AssertNotNull(order);
        AssertEqual(OrderStatus::New, order->status);
        AssertEqual(REPLACED_PRICE, order->price);
    }

    /**
     * Checks that a rejected replacement restores the original order state.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send an order replacement request with a new price.
     * 3. Verify PendingReplace and the generated ReplaceOrderCommand.
     * 4. Send a replacement rejection response.
     * 5. Verify that the order returns to New.
     * 6. Verify that the original price has been preserved.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest, price = REPLACED_PRICE).
     * - OMS --> Strategy: StrategyOrderEvent (PendingReplace).
     * - OMS --> Execution: ReplaceOrderCommand (requested price = REPLACED_PRICE).
     * - Execution --> OMS: OrderReplacementEvent (ExchangeRejected).
     * - OMS --> Strategy: StrategyOrderEvent (New, original order parameters restored).
     *
     * Final state:
     * - OrderStatus: New.
     * - Order price: ORDER_PRICE (original price preserved).
     */
    void testPendingReplaceRejected()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(StrategyOrderCommand { makeReplaceRequest(orderId) });

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);
        AssertEqual(OrderStatus::PendingReplace, pendingEvent.status);

        const ExecutionCommand command = fixture.popExecutionCommand();

        AssertTrue(std::holds_alternative<execution::ReplaceOrderCommand>(command));

        fixture.sendExecutionResult(makeReplacementRejected(orderId));

        const StrategyOrderEvent rejectedEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, rejectedEvent.orderId);
        AssertEqual(OrderStatus::New, rejectedEvent.status);

        const Order* order = fixture.findOrder(orderId);

        AssertNotNull(order);
        AssertEqual(OrderStatus::New, order->status);
        AssertEqual(ORDER_PRICE, order->price);
    }

    /**
     * Checks that terminal order states cannot be changed by late events.
     *
     * The test covers Filled, Canceled, Rejected and Expired states.
     *
     * Steps:
     * 1. Create an order and move it to one of the terminal states.
     * 2. Save its status, filled quantity, price, quantity and exchange order ID.
     * 3. Send late execution reports: New, Trade, Cancel and Expired.
     * 4. Send late cancellation rejection and acknowledgment events.
     * 5. Send a late replacement acknowledgment.
     * 6. Send a late submission acknowledgment.
     * 7. Stop OMS and verify that all saved order fields remain unchanged.
     * 8. Verify that no Strategy events or Execution commands were published.
     *
     * Events flow:
     *
     * Initial order creation:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     *
     * Initial terminal state:
     * - For Filled, Canceled and Expired:
     *   - Execution --> OMS: ExecutionReport (terminal state transition).
     *   - OMS --> Strategy: StrategyOrderEvent (terminal status).
     *
     * - For Rejected:
     *   - Execution --> OMS: OrderSubmissionEvent (ExchangeRejected).
     *   - OMS --> Strategy: StrategyOrderEvent (Rejected).
     *
     * Late events sent for each terminal order:
     * - Execution --> OMS: ExecutionReport (New).
     * - Execution --> OMS: ExecutionReport (Trade).
     * - Execution --> OMS: ExecutionReport (Cancel).
     * - Execution --> OMS: ExecutionReport (Expired).
     * - Execution --> OMS: OrderCancellationEvent (ExchangeRejected).
     * - Execution --> OMS: OrderCancellationEvent (successful cancellation).
     * - Execution --> OMS: OrderReplacementEvent (successful replacement).
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     *
     * Expected behavior for all late events:
     * - OMS ignores the events because the order is already in a terminal state.
     * - OMS --> Strategy: No events published.
     * - OMS --> Execution: No commands generated.
     *
     * Final state:
     * - OrderStatus: Unchanged terminal status (Filled, Canceled, Rejected or Expired).
     * - Filled quantity: Unchanged.
     * - Price: Unchanged.
     * - Quantity: Unchanged.
     * - Exchange order ID: Unchanged.
     */
    void testTerminalStateImmutability()
    {
        constexpr std::array terminalStatuses {
            OrderStatus::Filled,
            OrderStatus::Canceled,
            OrderStatus::Rejected,
            OrderStatus::Expired
        };

        for (const OrderStatus terminalStatus : terminalStatuses)
        {
            tests::OmsFixture fixture {};

            OrderId orderId {};
            if (terminalStatus == OrderStatus::Rejected)
            {
                orderId = createPendingNewOrder(fixture);
                fixture.sendExecutionResult(makeSubmissionRejected(orderId));

                const StrategyOrderEvent event = popStrategyOrderEvent(fixture);
                AssertEqual(OrderStatus::Rejected, event.status);
            }
            else
            {
                orderId = createNewOrder(fixture);
                makeTerminalOrder(fixture, terminalStatus, orderId);
            }

            const Order* terminalOrder = fixture.findOrder(orderId);

            AssertNotNull(terminalOrder);
            AssertEqual(terminalStatus, terminalOrder->status);

            const Quantity originalFilledQuantity = terminalOrder->filledQuantity;

            const Price originalPrice = terminalOrder->price;
            const Quantity originalQuantity = terminalOrder->quantity;
            const ExchangeOrderId originalExchangeOrderId = terminalOrder->exchangeOrderId;

            // Late New report.
            fixture.sendExecutionResult(makeExecutionReport(orderId, ExecType::New, {}, OrderStatus::New)
            );

            // Late Trade report.
            fixture.sendExecutionResult(makeExecutionReport(
                orderId,
                ExecType::Trade,
                PARTIAL_QUANTITY,
                OrderStatus::PartiallyFilled
            ));

            // Late Cancel report.
            fixture.sendExecutionResult(makeExecutionReport(
                orderId,
                ExecType::Cancel,
{},
                OrderStatus::Canceled
            ));

            // Late Expired report.
            fixture.sendExecutionResult(makeExecutionReport(
                orderId,
                ExecType::Expired,
                {},
                OrderStatus::Expired
            ));

            // Late cancellation rejection.
            fixture.sendExecutionResult(makeCancellationRejected(orderId));

            // Late cancellation ACK.
            fixture.sendExecutionResult(makeCancellationSuccess(orderId, EXCHANGE_ORDER_ID));

            // Late replacement ACK.
            fixture.sendExecutionResult(makeReplacementSuccess(orderId));

            // Late submission ACK.
            fixture.sendExecutionResult(makeSubmissionSuccess(orderId, ExchangeOrderId { 99999 }));

            /*
             * These reports are intentionally ignored and do not publish
             * events. Stop closes the input queues, waits until OMS drains
             * them, and joins the worker thread.
             *
             * State inspection below is therefore performed only after
             * the OMS thread has stopped.
             */
            fixture.stop();

            const Order* order = fixture.findOrder(orderId);

            AssertNotNull(order);
            AssertEqual(terminalStatus, order->status);
            AssertEqual(originalFilledQuantity, order->filledQuantity);
            AssertEqual(originalPrice, order->price);
            AssertEqual(originalQuantity, order->quantity);
            AssertEqual(originalExchangeOrderId, order->exchangeOrderId);

            AssertTrue(!fixture.hasStrategyEvent());
            AssertTrue(!fixture.hasExecutionCommand());
        }
    }

    /**
     * Checks that a late Trade execution report does not modify an order
     * after its cancellation has been confirmed.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send a cancellation request.
     * 3. Verify PendingCancel and the generated CancelOrderCommand.
     * 4. Send a successful cancellation response.
     * 5. Verify Canceled and zero filled quantity.
     * 6. Send a late Trade execution report.
     * 7. Stop OMS and verify that the order remains Canceled.
     * 8. Verify that the late trade did not change the position.
     *
     * Input events:
     * - StrategyOrderCommand: OrderRequest.
     * - OrderSubmissionEvent: successful submission.
     * - StrategyOrderCommand: OrderCancelRequest.
     * - OrderCancellationEvent: successful cancellation.
     * - ExecutionReport: late Trade after cancellation confirmation.
     *
     * Expected output:
     * - StrategyOrderEvent: PendingNew.
     * - CreateOrderCommand.
     * - StrategyOrderEvent: New.
     * - StrategyOrderEvent: PendingCancel.
     * - CancelOrderCommand.
     * - StrategyOrderEvent: Canceled.
     * - No StrategyExecutionEvent or StrategyOrderEvent for the late Trade.
     * - No position update.
     */
    void testLateExecutionReportAfterCancel()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        cancelOrder(fixture, orderId);

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);
        AssertEqual(OrderStatus::PendingCancel, pendingEvent.status);

        const CancelOrderCommand command = popCancelOrderExecutionCommand(fixture);

        AssertEqual(orderId, command.orderId);

        acknowledgeCancellation(fixture, orderId);

        const Order* canceledOrder = fixture.findOrder(orderId);

        AssertNotNull(canceledOrder);
        AssertEqual(OrderStatus::Canceled, canceledOrder->status);
        AssertEqual(Quantity {}, canceledOrder->filledQuantity);

        // A late Trade report arrives after cancellation confirmation.
        fixture.sendExecutionResult(
            makeExecutionReport(
                orderId,
                ExecType::Trade,
                PARTIAL_QUANTITY,
                OrderStatus::PartiallyFilled
            )
        );

        /*
         * The late report does not produce an event. Stop waits for OMS
         * to consume the report before the order and position are inspected.
         */
        fixture.stop();

        const Order* order = fixture.findOrder(orderId);

        AssertNotNull(order);
        AssertEqual(OrderStatus::Canceled, order->status);
        AssertEqual(Quantity {}, order->filledQuantity);

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(fixture.findPosition(INSTRUMENT_ID) == nullptr);
    }
}