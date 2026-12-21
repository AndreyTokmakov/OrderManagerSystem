/**
 *============================================================================
 * Name        : test_order_modification.cpp
 * Created on  : 21.12.2026
 * Author      : Andrei Tokmakov
 * Description : OMS order modification (replacement) tests
 *============================================================================
 */

#include "oms_fixture.hpp"
#include "test_support/testing.hpp"

#include <expected>
#include <optional>

namespace
{
    using namespace trading;

    using testing::AssertEqual;
    using testing::AssertNotNull;
    using testing::AssertTrue;
    using testing::Action::Terminate;

    using order_management::Order;
    using order_management::OrderCancelRequest;
    using order_management::OrderReplaceRequest;
    using order_management::OrderRequest;
    using order_management::StrategyOrderCommand;

    using strategy::StrategyEvent;
    using strategy::StrategyOrderEvent;

    using execution::CreateOrderCommand;
    using execution::ErrorCode;
    using execution::ExecutionCommand;
    using execution::OrderGatewayError;
    using execution::OrderReplacementEvent;
    using execution::OrderReplacementResult;
    using execution::OrderResponse;
    using execution::OrderSubmissionEvent;
    using execution::OrderSubmissionResult;
    using execution::ReplaceResponse;

    constexpr InstrumentId INSTRUMENT_ID { 1 };

    constexpr StrategyId STRATEGY_ID { 7 };
    constexpr StrategyId OTHER_STRATEGY_ID { 8 };

    constexpr OrderId UNKNOWN_ORDER_ID { 999 };

    constexpr ExchangeOrderId EXCHANGE_ORDER_ID { 12345 };

    constexpr Price ORDER_PRICE { 100 };
    constexpr Price REPLACED_PRICE { 101 };

    constexpr Quantity ORDER_QUANTITY { 100 };
    constexpr Quantity REPLACED_QUANTITY { 150 };

    constexpr Quantity PARTIAL_QUANTITY { 40 };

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
    OrderReplaceRequest makeReplaceRequest(const OrderId orderId,
                                           const std::optional<Price> price = REPLACED_PRICE,
                                           const std::optional<Quantity> quantity = std::nullopt,
                                           const StrategyId strategyId = STRATEGY_ID) noexcept
    {
        return {
            .orderId = orderId,
            .price = price,
            .quantity = quantity,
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
    StrategyOrderEvent popStrategyOrderEvent(tests::OmsFixture& fixture)
    {
        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent");
        return *orderEvent;
    }

    [[nodiscard]]
    CreateOrderCommand popCreateOrderCommand(tests::OmsFixture& fixture)
    {
        const ExecutionCommand command = fixture.popExecutionCommand();
        const CreateOrderCommand* createCommand = std::get_if<CreateOrderCommand>(&command);

        AssertNotNull(createCommand, "Expected CreateOrderCommand");
        return *createCommand;
    }

    [[nodiscard]]
    execution::ReplaceOrderCommand popReplaceOrderCommand(tests::OmsFixture& fixture)
    {
        const ExecutionCommand command = fixture.popExecutionCommand();
        const execution::ReplaceOrderCommand* replaceCommand = std::get_if<execution::ReplaceOrderCommand>(&command);

        AssertNotNull(replaceCommand, "Expected ReplaceOrderCommand");
        return *replaceCommand;
    }

    [[nodiscard]]
    OrderSubmissionEvent makeSubmissionSuccess(const OrderId orderId)
    {
        return {
            .orderId = orderId,
            .response = OrderResponse { OrderSubmissionResult {
                .clientOrderId = orderId,
                .exchangeOrderId = EXCHANGE_ORDER_ID,
                .status = OrderStatus::New
            }},
            .completionTimestamp = {}
        };
    }

    [[nodiscard]]
    OrderReplacementEvent makeReplacementSuccess(const OrderId orderId,
                                                 const Price price,
                                                 const Quantity quantity,
                                                 const OrderStatus status = OrderStatus::New,
                                                 const ExchangeOrderId exchangeOrderId = EXCHANGE_ORDER_ID)
    {
        return {
            .orderId = orderId,
            .response = ReplaceResponse { OrderReplacementResult {
                .clientOrderId = orderId,
                .exchangeOrderId = exchangeOrderId,
                .price = price,
                .quantity = quantity,
                .status = status
            }},
            .completionTimestamp = {}
        };
    }

    [[nodiscard]]
    OrderReplacementEvent makeReplacementRejected(const OrderId orderId)
    {
        return {
            .orderId = orderId,
            .response = std::unexpected { OrderGatewayError {
                .code = ErrorCode::ExchangeRejected,
                .exchangeErrorCode = 0,
                .message = "Test replacement rejection"
            }},
            .completionTimestamp = {}
        };
    }

    [[nodiscard]]
    execution::ExecutionReport makeTradeReport(const OrderId orderId,
                                               const Quantity cumulativeQuantity,
                                               const OrderStatus status)
    {
        execution::ExecutionReport report {};

        report.clientOrderId = orderId;
        report.instrument = INSTRUMENT_ID;
        report.side = Side::Buy;
        report.execType = ExecType::Trade;
        report.status = status;
        report.lastPrice = ORDER_PRICE;
        report.cumulativeQuantity = cumulativeQuantity;

        return report;
    }

    [[nodiscard]]
    OrderId createNewOrder(tests::OmsFixture& fixture,
                    const std::source_location location = std::source_location::current())
    {
        const OrderId orderId = fixture.nextOrderId();

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeOrderRequest() }
        );

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, pendingEvent.orderId, Terminate, location);
        AssertEqual(OrderStatus::PendingNew, pendingEvent.status, Terminate, location);

        const CreateOrderCommand command = popCreateOrderCommand(fixture);

        AssertEqual(orderId, command.orderId, Terminate, location);

        fixture.sendExecutionResult(makeSubmissionSuccess(orderId));

        const StrategyOrderEvent newEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, newEvent.orderId, Terminate, location);
        AssertEqual(OrderStatus::New, newEvent.status, Terminate, location);

        const Order* order = fixture.findOrder(orderId);

        AssertNotNull(order, Terminate, location);
        AssertEqual(EXCHANGE_ORDER_ID, order->exchangeOrderId, Terminate, location);

        return orderId;
    }

    void sendTrade(tests::OmsFixture& fixture,
                   const OrderId orderId,
                   const Quantity cumulativeQuantity,
                   const OrderStatus status,
                    const std::source_location location = std::source_location::current())
    {
        fixture.sendExecutionResult(
            makeTradeReport(orderId, cumulativeQuantity, status)
        );

        const StrategyEvent executionEvent = fixture.popStrategyEvent();

        AssertTrue(std::holds_alternative<strategy::StrategyExecutionEvent>(executionEvent), Terminate, location);

        const StrategyOrderEvent orderEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, orderEvent.orderId, Terminate, location);
        AssertEqual(status, orderEvent.status, Terminate, location);
    }

    void checkOrder(const tests::OmsFixture& fixture,
                    const OrderId orderId,
                    const OrderStatus status,
                    const Price price,
                    const Quantity quantity,
                    const Quantity filledQuantity,
                    const ExchangeOrderId exchangeOrderId = EXCHANGE_ORDER_ID,
                    const std::source_location location = std::source_location::current())
    {
        const Order* order = fixture.findOrder(orderId);

        AssertNotNull(order);

        AssertEqual(orderId, order->clientOrderId, Terminate, location);
        AssertEqual(status, order->status, Terminate, location);
        AssertEqual(price, order->price, Terminate, location);
        AssertEqual(quantity, order->quantity, Terminate, location);
        AssertEqual(filledQuantity, order->filledQuantity, Terminate, location);
        AssertEqual(exchangeOrderId, order->exchangeOrderId, Terminate, location);
    }
}

namespace oms::order_modification
{
    /**
     * Checks that replacing the price of an existing order preserves its identity.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send an OrderReplaceRequest with a new price.
     * 3. Verify PendingReplace.
     * 4. Verify the generated ReplaceOrderCommand and its parameters.
     * 5. Send a successful replacement response.
     * 6. Verify the updated price and preserved order identity.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest, new price).
     * - OMS --> Strategy: StrategyOrderEvent (PendingReplace).
     * - OMS --> Execution: ReplaceOrderCommand (new price = REPLACED_PRICE).
     * - Execution --> OMS: OrderReplacementEvent (successful replacement).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     *
     * Final state:
     * - OrderStatus: New.
     * - Order price: REPLACED_PRICE.
     * - Order quantity: ORDER_QUANTITY.
     * - ClientOrderId: unchanged.
     * - ExchangeOrderId: unchanged.
     * - Order count: 1.
     */
    void TestReplaceOrderPrice()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeReplaceRequest(orderId) }
        );

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, pendingEvent.orderId);
        AssertEqual(OrderStatus::PendingReplace, pendingEvent.status);

        const execution::ReplaceOrderCommand command = popReplaceOrderCommand(fixture);

        AssertEqual(orderId, command.orderId);
        AssertEqual(EXCHANGE_ORDER_ID, command.exchangeOrderId);
        AssertEqual(REPLACED_PRICE, command.price);
        AssertEqual(ORDER_QUANTITY, command.quantity);

        fixture.sendExecutionResult(
            makeReplacementSuccess(orderId, REPLACED_PRICE, ORDER_QUANTITY)
        );

        const StrategyOrderEvent newEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, newEvent.orderId);
        AssertEqual(OrderStatus::New, newEvent.status);

        checkOrder(fixture,
                   orderId,
                   OrderStatus::New,
                   REPLACED_PRICE,
                   ORDER_QUANTITY,
                   Quantity {}
        );

        AssertEqual(std::size_t { 1 }, fixture.orderCount());
    }

    /**
     * Checks that replacing the quantity of an existing order preserves its identity.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send an OrderReplaceRequest with a new quantity.
     * 3. Verify PendingReplace.
     * 4. Verify the generated ReplaceOrderCommand.
     * 5. Send a successful replacement response.
     * 6. Verify the updated quantity and unchanged price.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest, new quantity).
     * - OMS --> Strategy: StrategyOrderEvent (PendingReplace).
     * - OMS --> Execution: ReplaceOrderCommand (new quantity = REPLACED_QUANTITY).
     * - Execution --> OMS: OrderReplacementEvent (successful replacement).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     *
     * Final state:
     * - OrderStatus: New.
     * - Order price: ORDER_PRICE.
     * - Order quantity: REPLACED_QUANTITY.
     * - ClientOrderId: unchanged.
     * - Order count: 1.
     */

    void TestReplaceOrderQuantity()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(
            StrategyOrderCommand {
                makeReplaceRequest(
                    orderId,
                    std::nullopt,
                    REPLACED_QUANTITY
                )
            }
        );

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, pendingEvent.orderId);
        AssertEqual(OrderStatus::PendingReplace, pendingEvent.status);

        const execution::ReplaceOrderCommand command = popReplaceOrderCommand(fixture);

        AssertEqual(orderId, command.orderId);
        AssertEqual(EXCHANGE_ORDER_ID, command.exchangeOrderId);
        AssertEqual(ORDER_PRICE, command.price);
        AssertEqual(REPLACED_QUANTITY, command.quantity);

        fixture.sendExecutionResult(
            makeReplacementSuccess(orderId, ORDER_PRICE, REPLACED_QUANTITY)
        );

        const StrategyOrderEvent newEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, newEvent.orderId);
        AssertEqual(OrderStatus::New, newEvent.status);

        checkOrder(fixture,
                   orderId,
                   OrderStatus::New,
                   ORDER_PRICE,
                   REPLACED_QUANTITY,
                   Quantity {}
        );

        AssertEqual(std::size_t { 1 }, fixture.orderCount());
    }

    /**
     * Checks that price and quantity can be replaced in one request.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send an OrderReplaceRequest with both price and quantity.
     * 3. Verify the generated ReplaceOrderCommand contains both new values.
     * 4. Send a successful replacement response.
     * 5. Verify both order parameters were updated.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest, price and quantity).
     * - OMS --> Strategy: StrategyOrderEvent (PendingReplace).
     * - OMS --> Execution: ReplaceOrderCommand (updated price and quantity).
     * - Execution --> OMS: OrderReplacementEvent (successful replacement).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     *
     * Final state:
     * - OrderStatus: New.
     * - Order price: REPLACED_PRICE.
     * - Order quantity: REPLACED_QUANTITY.
     * - Order count: 1.
     */
    void TestReplaceOrderPriceAndQuantity()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(StrategyOrderCommand {makeReplaceRequest(
            orderId,
            REPLACED_PRICE,
            REPLACED_QUANTITY
        )});

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, pendingEvent.orderId);
        AssertEqual(OrderStatus::PendingReplace, pendingEvent.status);

        const execution::ReplaceOrderCommand command = popReplaceOrderCommand(fixture);

        AssertEqual(orderId, command.orderId);
        AssertEqual(REPLACED_PRICE, command.price);
        AssertEqual(REPLACED_QUANTITY, command.quantity);

        fixture.sendExecutionResult(
            makeReplacementSuccess(orderId, REPLACED_PRICE, REPLACED_QUANTITY)
        );

        const StrategyOrderEvent newEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, newEvent.orderId);
        AssertEqual(OrderStatus::New, newEvent.status);

        checkOrder(fixture,
                   orderId,
                   OrderStatus::New,
                   REPLACED_PRICE,
                   REPLACED_QUANTITY,
                   Quantity {}
        );

        AssertEqual(std::size_t { 1 }, fixture.orderCount());
    }

    /**
     * Checks that a partially filled order can be replaced.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send a partial Trade execution report.
     * 3. Verify PartiallyFilled and the filled quantity.
     * 4. Send an OrderReplaceRequest with a new price and quantity.
     * 5. Verify PendingReplace and the generated ReplaceOrderCommand.
     * 6. Send a successful replacement response.
     * 7. Verify the updated parameters and preserved filled quantity.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Execution --> OMS: ExecutionReport (Trade, cumulative quantity = PARTIAL_QUANTITY).
     * - OMS --> Strategy: StrategyExecutionEvent (partial trade).
     * - OMS --> Strategy: StrategyOrderEvent (PartiallyFilled).
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingReplace).
     * - OMS --> Execution: ReplaceOrderCommand.
     * - Execution --> OMS: OrderReplacementEvent (successful replacement).
     * - OMS --> Strategy: StrategyOrderEvent (PartiallyFilled).
     *
     * Final state:
     * - OrderStatus: PartiallyFilled.
     * - Order price: REPLACED_PRICE.
     * - Order quantity: REPLACED_QUANTITY.
     * - Filled quantity: PARTIAL_QUANTITY.
     * - Order count: 1.
     */
    void TestReplacePartiallyFilledOrder()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        sendTrade(fixture, orderId, PARTIAL_QUANTITY, OrderStatus::PartiallyFilled );

        fixture.sendStrategyCommand(StrategyOrderCommand { makeReplaceRequest(
            orderId,
            REPLACED_PRICE,
            REPLACED_QUANTITY)
        });

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, pendingEvent.orderId);
        AssertEqual(OrderStatus::PendingReplace, pendingEvent.status);

        const execution::ReplaceOrderCommand command = popReplaceOrderCommand(fixture);

        AssertEqual(orderId, command.orderId);
        AssertEqual(REPLACED_PRICE, command.price);
        AssertEqual(REPLACED_QUANTITY, command.quantity);

        fixture.sendExecutionResult(makeReplacementSuccess(
            orderId,
            REPLACED_PRICE,
            REPLACED_QUANTITY,
            OrderStatus::PartiallyFilled
        ));

        const StrategyOrderEvent replacedEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, replacedEvent.orderId);
        AssertEqual(OrderStatus::PartiallyFilled, replacedEvent.status);

        checkOrder(
            fixture,
            orderId,
            OrderStatus::PartiallyFilled,
            REPLACED_PRICE,
            REPLACED_QUANTITY,
            PARTIAL_QUANTITY
        );

        AssertEqual(std::size_t { 1 }, fixture.orderCount());
    }

    /**
     * Checks that a rejected replacement restores the original New order state.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send an OrderReplaceRequest with a new price.
     * 3. Verify PendingReplace and the generated ReplaceOrderCommand.
     * 4. Send a replacement rejection response.
     * 5. Verify that the order returns to New.
     * 6. Verify that the original price and quantity are preserved.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingReplace).
     * - OMS --> Execution: ReplaceOrderCommand.
     * - Execution --> OMS: OrderReplacementEvent (ExchangeRejected).
     * - OMS --> Strategy: StrategyOrderEvent (New, original parameters restored).
     *
     * Final state:
     * - OrderStatus: New.
     * - Order price: ORDER_PRICE.
     * - Order quantity: ORDER_QUANTITY.
     */
    void TestReplaceOrderRejected()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeReplaceRequest(orderId) }
        );

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingReplace, pendingEvent.status);

        const execution::ReplaceOrderCommand command = popReplaceOrderCommand(fixture);

        AssertEqual(orderId, command.orderId);

        fixture.sendExecutionResult(makeReplacementRejected(orderId));

        const StrategyOrderEvent rejectedEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, rejectedEvent.orderId);
        AssertEqual(OrderStatus::New, rejectedEvent.status);

        checkOrder(
            fixture,
            orderId,
            OrderStatus::New,
            ORDER_PRICE,
            ORDER_QUANTITY,
            Quantity {}
        );
    }

    /**
     * Checks that a rejected replacement restores a partially filled order.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Partially fill the order.
     * 3. Send an OrderReplaceRequest.
     * 4. Verify PendingReplace.
     * 5. Send a replacement rejection response.
     * 6. Verify that the order returns to PartiallyFilled.
     * 7. Verify that all original order parameters and filled quantity are preserved.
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
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingReplace).
     * - OMS --> Execution: ReplaceOrderCommand.
     * - Execution --> OMS: OrderReplacementEvent (ExchangeRejected).
     * - OMS --> Strategy: StrategyOrderEvent (PartiallyFilled).
     *
     * Final state:
     * - OrderStatus: PartiallyFilled.
     * - Order price: ORDER_PRICE.
     * - Order quantity: ORDER_QUANTITY.
     * - Filled quantity: PARTIAL_QUANTITY.
     */
    void TestReplacePartiallyFilledOrderRejected()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        sendTrade(
            fixture,
            orderId,
            PARTIAL_QUANTITY,
            OrderStatus::PartiallyFilled
        );

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeReplaceRequest(orderId) }
        );

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingReplace, pendingEvent.status);

        const execution::ReplaceOrderCommand command = popReplaceOrderCommand(fixture);

        AssertEqual(orderId, command.orderId);

        fixture.sendExecutionResult(makeReplacementRejected(orderId));

        const StrategyOrderEvent rejectedEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, rejectedEvent.orderId);
        AssertEqual(OrderStatus::PartiallyFilled, rejectedEvent.status);

        checkOrder(
            fixture,
            orderId,
            OrderStatus::PartiallyFilled,
            ORDER_PRICE,
            ORDER_QUANTITY,
            PARTIAL_QUANTITY
        );
    }

    /**
     * Checks that multiple sequential replacements modify the same order.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Replace its price and verify the successful response.
     * 3. Replace its quantity and verify the successful response.
     * 4. Verify that both replacements use the original client order ID.
     * 5. Verify that OMS still contains exactly one order.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (first OrderReplaceRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingReplace).
     * - OMS --> Execution: ReplaceOrderCommand.
     * - Execution --> OMS: OrderReplacementEvent (successful replacement).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (second OrderReplaceRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingReplace).
     * - OMS --> Execution: ReplaceOrderCommand.
     * - Execution --> OMS: OrderReplacementEvent (successful replacement).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     *
     * Final state:
     * - OrderStatus: New.
     * - Order price: REPLACED_PRICE.
     * - Order quantity: REPLACED_QUANTITY.
     * - ClientOrderId: unchanged across both replacements.
     * - Order count: 1.
     */
    void TestReplaceOrderMultipleTimes()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(
            StrategyOrderCommand {
                makeReplaceRequest(orderId, REPLACED_PRICE, std::nullopt)
            }
        );

        const StrategyOrderEvent firstPendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingReplace, firstPendingEvent.status);

        const execution::ReplaceOrderCommand firstCommand = popReplaceOrderCommand(fixture);

        AssertEqual(orderId, firstCommand.orderId);
        AssertEqual(REPLACED_PRICE, firstCommand.price);
        AssertEqual(ORDER_QUANTITY, firstCommand.quantity);

        fixture.sendExecutionResult(
            makeReplacementSuccess(orderId, REPLACED_PRICE, ORDER_QUANTITY)
        );

        const StrategyOrderEvent firstResultEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::New, firstResultEvent.status);

        fixture.sendStrategyCommand(
            StrategyOrderCommand {
                makeReplaceRequest(orderId, std::nullopt, REPLACED_QUANTITY)
            }
        );

        const StrategyOrderEvent secondPendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingReplace, secondPendingEvent.status);

        const execution::ReplaceOrderCommand secondCommand = popReplaceOrderCommand(fixture);

        AssertEqual(orderId, secondCommand.orderId);
        AssertEqual(REPLACED_PRICE, secondCommand.price);
        AssertEqual(REPLACED_QUANTITY, secondCommand.quantity);

        fixture.sendExecutionResult(
            makeReplacementSuccess(orderId, REPLACED_PRICE, REPLACED_QUANTITY)
        );

        const StrategyOrderEvent secondResultEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::New, secondResultEvent.status);

        checkOrder(
            fixture,
            orderId,
            OrderStatus::New,
            REPLACED_PRICE,
            REPLACED_QUANTITY,
            Quantity {}
        );

        AssertEqual(std::size_t { 1 }, fixture.orderCount());
    }

    /**
     * Checks that a replacement request for an unknown order is ignored.
     *
     * Steps:
     * 1. Send an OrderReplaceRequest for UNKNOWN_ORDER_ID.
     * 2. Stop OMS.
     * 3. Verify that no order was created.
     * 4. Verify that no Strategy event or Execution command was published.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest).
     * - OMS: Ignores the request because the order does not exist.
     * - OMS --> Strategy: No StrategyEvent generated.
     * - OMS --> Execution: No ExecutionCommand generated.
     *
     * Final state:
     * - Order collection is empty.
     */
    void TestReplaceUnknownOrder()
    {
        tests::OmsFixture fixture {};

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeReplaceRequest(UNKNOWN_ORDER_ID) }
        );

        fixture.stop();

        AssertEqual(std::size_t { 0 }, fixture.orderCount());

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that a replacement request without any changes is ignored.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send an OrderReplaceRequest without price or quantity.
     * 3. Stop OMS.
     * 4. Verify that the order remains unchanged.
     * 5. Verify that no replacement command or additional Strategy event was published.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (empty OrderReplaceRequest).
     * - OMS: Ignores the request because no replacement fields were specified.
     * - OMS --> Strategy: No additional StrategyEvent generated.
     * - OMS --> Execution: No ReplaceOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: New.
     * - Original order parameters are unchanged.
     */
    void TestReplaceOrderWithoutChanges()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(
            StrategyOrderCommand {
                makeReplaceRequest(orderId, std::nullopt, std::nullopt)
            }
        );

        fixture.stop();

        checkOrder(fixture,
                   orderId,
                   OrderStatus::New,
                   ORDER_PRICE,
                   ORDER_QUANTITY,
                   Quantity {}
        );

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that an order in PendingNew cannot be replaced.
     *
     * Steps:
     * 1. Submit a new order.
     * 2. Verify PendingNew and the generated CreateOrderCommand.
     * 3. Send an OrderReplaceRequest before receiving the submission response.
     * 4. Stop OMS and verify that the order remains PendingNew.
     * 5. Verify that no replacement command was generated.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest).
     * - OMS: Ignores the request because the order is PendingNew.
     * - OMS --> Strategy: No additional StrategyEvent generated.
     * - OMS --> Execution: No ReplaceOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: PendingNew.
     */
    void TestReplacePendingNewOrder()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = fixture.nextOrderId();

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeOrderRequest() }
        );

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, pendingEvent.orderId);
        AssertEqual(OrderStatus::PendingNew, pendingEvent.status);

        const CreateOrderCommand createCommand = popCreateOrderCommand(fixture);

        AssertEqual(orderId, createCommand.orderId);

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeReplaceRequest(orderId) }
        );

        fixture.stop();

        checkOrder(
            fixture,
            orderId,
            OrderStatus::PendingNew,
            ORDER_PRICE,
            ORDER_QUANTITY,
            Quantity {},
            ExchangeOrderId {}
        );

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that an order in PendingCancel cannot be replaced.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send a cancellation request.
     * 3. Verify PendingCancel and the generated CancelOrderCommand.
     * 4. Send an OrderReplaceRequest while cancellation is pending.
     * 5. Stop OMS and verify that the order remains PendingCancel.
     * 6. Verify that no ReplaceOrderCommand was generated.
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
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest).
     * - OMS: Ignores the request because the order is PendingCancel.
     * - OMS --> Strategy: No additional StrategyEvent generated.
     * - OMS --> Execution: No ReplaceOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: PendingCancel.
     */
    void TestReplacePendingCancelOrder()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(StrategyOrderCommand {
            makeCancelRequest(orderId)
        });

        const StrategyOrderEvent pendingCancelEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingCancel, pendingCancelEvent.status);

        const ExecutionCommand cancelCommand = fixture.popExecutionCommand();

        AssertTrue(std::holds_alternative<execution::CancelOrderCommand>(cancelCommand));

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeReplaceRequest(orderId) }
        );

        fixture.stop();

        checkOrder(fixture,
            orderId,
            OrderStatus::PendingCancel,
            ORDER_PRICE,
            ORDER_QUANTITY,
            Quantity {}
        );

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that a canceled order cannot be replaced.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Cancel the order and receive a successful cancellation response.
     * 3. Verify Canceled.
     * 4. Send an OrderReplaceRequest for the canceled order.
     * 5. Stop OMS and verify that the order remains unchanged.
     * 6. Verify that no replacement command was generated.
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
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest).
     * - OMS: Ignores the request because the order is Canceled.
     * - OMS --> Strategy: No additional StrategyEvent generated.
     * - OMS --> Execution: No ReplaceOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: Canceled.
     */
    void TestReplaceCanceledOrder()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(
            StrategyOrderCommand {
                makeCancelRequest(orderId)
            }
        );

        const StrategyOrderEvent pendingCancelEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingCancel, pendingCancelEvent.status);

        const ExecutionCommand cancelCommand = fixture.popExecutionCommand();

        AssertTrue(std::holds_alternative<execution::CancelOrderCommand>(cancelCommand));

        fixture.sendExecutionResult(execution::OrderCancellationEvent {
            .orderId = orderId,
            .response = execution::OrderCancellationResult {
                .exchangeOrderId = EXCHANGE_ORDER_ID,
                .status = OrderStatus::Canceled
            },
            .completionTimestamp = {}
        });

        const StrategyOrderEvent canceledEvent = popStrategyOrderEvent(fixture);

        AssertEqual(orderId, canceledEvent.orderId);
        AssertEqual(OrderStatus::Canceled, canceledEvent.status);

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeReplaceRequest(orderId) }
        );

        fixture.stop();

        checkOrder(
            fixture,
            orderId,
            OrderStatus::Canceled,
            ORDER_PRICE,
            ORDER_QUANTITY,
            Quantity {}
        );

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that a filled order cannot be replaced.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send a Trade execution report with the full order quantity.
     * 3. Verify Filled.
     * 4. Send an OrderReplaceRequest for the filled order.
     * 5. Stop OMS and verify that the order remains Filled.
     * 6. Verify that no replacement command was generated.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Execution --> OMS: ExecutionReport (Trade, cumulative quantity = ORDER_QUANTITY).
     * - OMS --> Strategy: StrategyExecutionEvent.
     * - OMS --> Strategy: StrategyOrderEvent (Filled).
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest).
     * - OMS: Ignores the request because the order is Filled.
     * - OMS --> Strategy: No additional StrategyEvent generated.
     * - OMS --> Execution: No ReplaceOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: Filled.
     * - Filled quantity: ORDER_QUANTITY.
     */
    void TestReplaceFilledOrder()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        sendTrade(
            fixture,
            orderId,
            ORDER_QUANTITY,
            OrderStatus::Filled
        );

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeReplaceRequest(orderId) }
        );

        fixture.stop();

        checkOrder(
            fixture,
            orderId,
            OrderStatus::Filled,
            ORDER_PRICE,
            ORDER_QUANTITY,
            ORDER_QUANTITY
        );

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that a replacement request from another strategy is rejected.
     *
     * Steps:
     * 1. Create a new order owned by STRATEGY_ID.
     * 2. Send an OrderReplaceRequest from OTHER_STRATEGY_ID.
     * 3. Stop OMS.
     * 4. Verify that the order remains unchanged.
     * 5. Verify that no replacement command or Strategy event was published.
     *
     * Events flow:
     * - Strategy (STRATEGY_ID) --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy (STRATEGY_ID): StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy (STRATEGY_ID): StrategyOrderEvent (New).
     * - Strategy (OTHER_STRATEGY_ID) --> OMS: StrategyOrderCommand (OrderReplaceRequest).
     * - OMS: Rejects the request because the strategy does not own the order.
     * - OMS --> Strategy: No additional StrategyEvent generated.
     * - OMS --> Execution: No ReplaceOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: New.
     * - Order ownership remains with STRATEGY_ID.
     *
     * Note:
     * This test exposes the missing strategy ownership check in the current
     * OrderManagementSystem::process(const OrderReplaceRequest&) implementation.
     */
    void TestReplaceOrderStrategyOwnership()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(StrategyOrderCommand {makeReplaceRequest(
            orderId,
            REPLACED_PRICE,
            std::nullopt,
            OTHER_STRATEGY_ID
        )});

        fixture.stop();

        checkOrder(fixture,
                   orderId,
                   OrderStatus::New,
                   ORDER_PRICE,
                   ORDER_QUANTITY,
                   Quantity {}
        );

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that a replacement request with a non-positive price is ignored.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send an OrderReplaceRequest with price equal to zero.
     * 3. Stop OMS.
     * 4. Verify that the original order remains unchanged.
     * 5. Verify that no replacement command was generated.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest, price = 0).
     * - OMS: Ignores the request because the replacement price is invalid.
     * - OMS --> Strategy: No additional StrategyEvent generated.
     * - OMS --> Execution: No ReplaceOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: New.
     * - Original price and quantity are unchanged.
     */
    void TestReplaceOrderWithInvalidPrice()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(StrategyOrderCommand { makeReplaceRequest(
            orderId,
            Price {},
            std::nullopt
        )});

        fixture.stop();

        checkOrder(fixture,
                   orderId,
                   OrderStatus::New,
                   ORDER_PRICE,
                   ORDER_QUANTITY,
                   Quantity {}
        );

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that a replacement request with a non-positive quantity is ignored.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send an OrderReplaceRequest with quantity equal to zero.
     * 3. Stop OMS.
     * 4. Verify that the original order remains unchanged.
     * 5. Verify that no replacement command was generated.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest, quantity = 0).
     * - OMS: Ignores the request because the replacement quantity is invalid.
     * - OMS --> Strategy: No additional StrategyEvent generated.
     * - OMS --> Execution: No ReplaceOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: New.
     * - Original price and quantity are unchanged.
     */
    void TestReplaceOrderWithInvalidQuantity()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(StrategyOrderCommand { makeReplaceRequest(
            orderId,
            std::nullopt,
            Quantity {}
        )});

        fixture.stop();

        checkOrder(
            fixture,
            orderId,
            OrderStatus::New,
            ORDER_PRICE,
            ORDER_QUANTITY,
            Quantity {}
        );

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that replacement quantity cannot be lower than the filled quantity.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Partially fill the order.
     * 3. Send an OrderReplaceRequest with quantity below the filled quantity.
     * 4. Stop OMS.
     * 5. Verify that the order remains PartiallyFilled and unchanged.
     * 6. Verify that no replacement command was generated.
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
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest, quantity < filled quantity).
     * - OMS: Ignores the request because the new quantity is invalid.
     * - OMS --> Strategy: No additional StrategyEvent generated.
     * - OMS --> Execution: No ReplaceOrderCommand generated.
     *
     * Final state:
     * - OrderStatus: PartiallyFilled.
     * - Order price: ORDER_PRICE.
     * - Order quantity: ORDER_QUANTITY.
     * - Filled quantity: PARTIAL_QUANTITY.
     */
    void TestReplaceQuantityBelowFilledQuantity()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        sendTrade(fixture,
            orderId,
            PARTIAL_QUANTITY,
            OrderStatus::PartiallyFilled
        );

        constexpr Quantity invalidQuantity { 20 };

        fixture.sendStrategyCommand(StrategyOrderCommand { makeReplaceRequest(
            orderId,
            std::nullopt,
            invalidQuantity
        )});

        fixture.stop();

        checkOrder(
            fixture,
            orderId,
            OrderStatus::PartiallyFilled,
            ORDER_PRICE,
            ORDER_QUANTITY,
            PARTIAL_QUANTITY
        );

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }

    /**
     * Checks that a replacement response for a different client order ID is ignored.
     *
     * Steps:
     * 1. Create a new order.
     * 2. Send an OrderReplaceRequest.
     * 3. Verify PendingReplace and the generated ReplaceOrderCommand.
     * 4. Send a successful replacement response with a different client order ID.
     * 5. Stop OMS.
     * 6. Verify that the original order remains PendingReplace and unchanged.
     *
     * Events flow:
     * - Strategy --> OMS: StrategyOrderCommand (OrderRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingNew).
     * - OMS --> Execution: CreateOrderCommand.
     * - Execution --> OMS: OrderSubmissionEvent (successful submission).
     * - OMS --> Strategy: StrategyOrderEvent (New).
     * - Strategy --> OMS: StrategyOrderCommand (OrderReplaceRequest).
     * - OMS --> Strategy: StrategyOrderEvent (PendingReplace).
     * - OMS --> Execution: ReplaceOrderCommand.
     * - Execution --> OMS: OrderReplacementEvent (mismatched clientOrderId).
     * - OMS: Ignores the response because its client order ID does not match.
     * - OMS --> Strategy: No additional StrategyEvent generated.
     *
     * Final state:
     * - OrderStatus: PendingReplace.
     * - Original order parameters are unchanged.
     */
    void TestReplaceResponseWithMismatchedOrderId()
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = createNewOrder(fixture);

        fixture.sendStrategyCommand(
            StrategyOrderCommand { makeReplaceRequest(orderId) }
        );

        const StrategyOrderEvent pendingEvent = popStrategyOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingReplace, pendingEvent.status);

        const execution::ReplaceOrderCommand command = popReplaceOrderCommand(fixture);

        AssertEqual(orderId, command.orderId);

        fixture.sendExecutionResult(
            makeReplacementSuccess(
                OrderId { 9999 },
                REPLACED_PRICE,
                ORDER_QUANTITY
            )
        );

        fixture.stop();

        checkOrder(
            fixture,
            orderId,
            OrderStatus::PendingReplace,
            ORDER_PRICE,
            ORDER_QUANTITY,
            Quantity {}
        );

        AssertTrue(!fixture.hasStrategyEvent());
        AssertTrue(!fixture.hasExecutionCommand());
    }
}