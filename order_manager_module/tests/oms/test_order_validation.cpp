/**============================================================================
Name        : test_order_validation.сpp
Created on  : 10.12.2026
Author      : Andrei Tokmakov
============================================================================**/

#include "oms_fixture.hpp"
#include "test_support/testing.hpp"

namespace oms::order_validation
{
    using namespace trading;

    using testing::AssertEqual;
    using testing::AssertNotEqual;
    using testing::AssertNotNull;
    using testing::AssertTrue;

    using strategy::StrategyOrderEvent;
    using strategy::StrategyEvent;
    using order_management::Order;
    using order_management::OrderRequest;
    using execution::CreateOrderCommand;
    using execution::ExecutionCommand;
    using order_management::StrategyOrderCommand;


    struct OrderRequestParams
    {
        InstrumentId instrument { 1};
        Side side { Side::Buy };
        OrderType type { OrderType::Limit };
        TimeInForce timeInForce { TimeInForce::GTC };
        Price price { 100 };
        Quantity quantity { 10};
        StrategyId strategyId { 1 };
        Timestamp timestamp {};
    };

    [[nodiscard]]
    OrderRequest makeRequest(const OrderRequestParams &params = {}) noexcept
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

    void checkRejectedEvent(tests::OmsFixture& fixture)
    {
        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertTrue(orderEvent != nullptr, "Expected StrategyOrderEvent");
        AssertTrue(orderEvent->status == OrderStatus::Rejected, "Expected Rejected status");
        AssertTrue(orderEvent->orderId == 0, "Rejected request must not have an OrderId");
    }
}

namespace oms::order_validation
{
    void testInvalidInstrument()
    {
        tests::OmsFixture fixture;

        OrderRequestParams params {};
        params.instrument = 0;

        const OrderRequest request = makeRequest(params);

        fixture.sendStrategyCommand(StrategyOrderCommand { request });
        fixture.stop();

        AssertTrue(fixture.orderCount() == 0,"Invalid instrument must not create an order");
        checkRejectedEvent(fixture);
    }

    void testInvalidQuantity()
    {
        tests::OmsFixture fixture;

        OrderRequestParams params {};
        params.quantity = Quantity { 0 };

        const OrderRequest request = makeRequest(params);

        fixture.sendStrategyCommand(StrategyOrderCommand { request });
        fixture.stop();
        AssertTrue(fixture.orderCount() == 0, "Invalid quantity must not create an order");
        checkRejectedEvent(fixture);
    }

    void testInvalidLimitPrice()
    {
        tests::OmsFixture fixture;

        OrderRequestParams params {};
        params.price = Price { 0 };

        const OrderRequest request = makeRequest(params);

        fixture.sendStrategyCommand(StrategyOrderCommand { request });

        fixture.stop();
        AssertTrue(fixture.orderCount() == 0,"Invalid limit price must not create an order");

        checkRejectedEvent(fixture);
    }

    // Проверяем, что отрицательное количество отклоняется.
    void testNegativeQuantity()
    {
        tests::OmsFixture fixture;

        const OrderRequest request = makeRequest({
            .quantity = Quantity { -10 }
        });

        fixture.sendStrategyCommand(StrategyOrderCommand { request });

        fixture.stop();

        AssertEqual(std::size_t { 0 }, fixture.orderCount());

        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent =
            std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent");
        AssertEqual(OrderStatus::Rejected, orderEvent->status);
        AssertEqual(OrderId {}, orderEvent->orderId);
    }

    // Проверяем, что отрицательная цена отклоняется.
    void testNegativeLimitPrice()
    {
        tests::OmsFixture fixture;

        const OrderRequest request = makeRequest({
            .price = Price { -100 }
        });

        fixture.sendStrategyCommand(StrategyOrderCommand { request });

        fixture.stop();

        AssertEqual(std::size_t { 0 }, fixture.orderCount());

        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent");
        AssertEqual(OrderStatus::Rejected, orderEvent->status);
        AssertEqual(OrderId {}, orderEvent->orderId);
    }

    // Проверяем, что Market Order принимается с нулевой ценой.
    // Для Market Order положительная Limit Price не требуется.
    void testValidMarketOrder()
    {
        tests::OmsFixture fixture;

        const OrderRequest request = makeRequest({
            .type = OrderType::Market,
            .price = Price {}
        });

        fixture.sendStrategyCommand(StrategyOrderCommand { request });

        fixture.stop();

        AssertEqual(std::size_t { 1 }, fixture.orderCount());

        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent =  std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent");
        AssertEqual(OrderStatus::PendingNew, orderEvent->status);

        const Order* order = fixture.findOrder(orderEvent->orderId);

        AssertNotNull(order, "Market order must exist in OMS");
        AssertEqual(OrderType::Market, order->type);
        AssertEqual(Price {}, order->price);

        const ExecutionCommand command = fixture.popExecutionCommand();
        const CreateOrderCommand* createCommand = std::get_if<CreateOrderCommand>(&command);

        AssertNotNull(createCommand, "Expected CreateOrderCommand");
        AssertEqual(OrderType::Market, createCommand->type);
        AssertEqual(Price {}, createCommand->price);
    }

    void testInvalidOrderType()
    {
        tests::OmsFixture fixture;
        const OrderRequest request = makeRequest({
            .type = static_cast<OrderType>(255)
        });

        fixture.sendStrategyCommand(StrategyOrderCommand { request });
        fixture.stop();

        AssertEqual(std::size_t { 0 }, fixture.orderCount());

        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent");
        AssertEqual(OrderStatus::Rejected, orderEvent->status);
        AssertEqual(OrderId {}, orderEvent->orderId);
    }

    void testInvalidTimeInForce()
    {
        tests::OmsFixture fixture;

        const OrderRequest request = makeRequest({
            .timeInForce = static_cast<TimeInForce>(255)
        });

        fixture.sendStrategyCommand(StrategyOrderCommand { request });
        fixture.stop();

        AssertEqual(std::size_t { 0 }, fixture.orderCount());

        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent");
        AssertEqual(OrderStatus::Rejected, orderEvent->status);
        AssertEqual(OrderId {}, orderEvent->orderId);
    }

    // Проверяем, что отклонённый запрос не расходует OrderId.
    void testOrderIdNotConsumedOnValidationFailure()
    {
        tests::OmsFixture fixture;

        const OrderId expectedOrderId = fixture.nextOrderId();
        const OrderRequest invalidRequest = makeRequest({
            .quantity = Quantity { 0 }
        });

        const OrderRequest validRequest = makeRequest();

        fixture.sendStrategyCommand(StrategyOrderCommand { invalidRequest });
        fixture.sendStrategyCommand(StrategyOrderCommand { validRequest });

        fixture.stop();

        AssertEqual(std::size_t { 1 }, fixture.orderCount());

        const StrategyEvent rejectedEvent = fixture.popStrategyEvent();
        const StrategyOrderEvent* rejectedOrderEvent = std::get_if<StrategyOrderEvent>(&rejectedEvent);

        AssertNotNull(rejectedOrderEvent, "Expected StrategyOrderEvent");
        AssertEqual(OrderStatus::Rejected, rejectedOrderEvent->status);
        AssertEqual(OrderId {}, rejectedOrderEvent->orderId);

        const StrategyEvent acceptedEvent = fixture.popStrategyEvent();
        const StrategyOrderEvent* acceptedOrderEvent = std::get_if<StrategyOrderEvent>(&acceptedEvent);

        AssertNotNull(acceptedOrderEvent, "Expected StrategyOrderEvent");
        AssertEqual(OrderStatus::PendingNew, acceptedOrderEvent->status);
        AssertEqual(expectedOrderId, acceptedOrderEvent->orderId);

        const Order* order = fixture.findOrder(expectedOrderId);

        AssertNotNull(order, "Expected created order");

        const ExecutionCommand command = fixture.popExecutionCommand();
        const CreateOrderCommand* createCommand = std::get_if<CreateOrderCommand>(&command);

        AssertNotNull(createCommand, "Expected CreateOrderCommand");
        AssertEqual(expectedOrderId, createCommand->orderId);
    }
}