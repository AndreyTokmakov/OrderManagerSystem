/**============================================================================
Name        : test_order_creation.cpp
Created on  : 11.12.2026
Author      : Andrei Tokmakov
Version     : 1.0
Description : OMS order creation tests
============================================================================**/

#include "oms_fixture.hpp"
#include "test_support/testing.hpp"

namespace oms::order_creation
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
    using order_management::StrategyOrderCommand;
    using execution::CreateOrderCommand;
    using execution::ExecutionCommand;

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
}

namespace oms::order_creation
{
    /// Создание корректного ордера. Проверяем все поля Order, статус PendingNew
    /// и публикацию CreateOrderCommand.
    void testValidOrderCreation()
    {
        tests::OmsFixture fixture;

        const OrderRequest request = makeRequest();
        fixture.sendStrategyCommand(StrategyOrderCommand { request });

        fixture.stop();

        AssertEqual(std::size_t { 1 }, fixture.orderCount(), "OMS must contain one order");

        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent");

        AssertEqual(request.strategyId, orderEvent->strategyId);
        AssertEqual(request.instrument, orderEvent->instrument);
        AssertEqual(OrderStatus::PendingNew, orderEvent->status);

        const Order* order = fixture.findOrder(orderEvent->orderId);

        AssertNotNull(order, "Created order must exist in OMS");

        AssertEqual(request.instrument, order->instrument);
        AssertEqual(request.side, order->side);
        AssertEqual(request.type, order->type);
        AssertEqual(request.timeInForce, order->timeInForce);
        AssertEqual(request.price, order->price);
        AssertEqual(request.quantity, order->quantity);
        AssertEqual(request.strategyId, order->strategyId);
        AssertEqual(OrderStatus::PendingNew, order->status);

        const ExecutionCommand command = fixture.popExecutionCommand();
        const CreateOrderCommand* createCommand = std::get_if<CreateOrderCommand>(&command);

        AssertNotNull(createCommand, "Expected CreateOrderCommand");

        AssertEqual(orderEvent->orderId, createCommand->orderId);
        AssertEqual(request.instrument, createCommand->instrument);
        AssertEqual(request.side, createCommand->side);
        AssertEqual(request.type, createCommand->type);
        AssertEqual(request.timeInForce, createCommand->timeInForce);
        AssertEqual(request.price, createCommand->price);
        AssertEqual(request.quantity, createCommand->quantity);
    }

    ///  Каждому новому ордеру присваивается уникальный OrderId.
    void testOrderIdIncrement()
    {
        tests::OmsFixture fixture;

        const OrderRequest firstRequest = makeRequest();

        OrderRequest secondRequest = makeRequest();
        secondRequest.strategyId = 2;

        fixture.sendStrategyCommand(StrategyOrderCommand { firstRequest });
        fixture.sendStrategyCommand(StrategyOrderCommand { secondRequest });

        fixture.stop();

        AssertEqual(std::size_t { 2 }, fixture.orderCount(), "OMS must contain two orders");

        const StrategyEvent firstEvent = fixture.popStrategyEvent();
        const StrategyEvent secondEvent = fixture.popStrategyEvent();
        const StrategyOrderEvent* firstOrderEvent = std::get_if<StrategyOrderEvent>(&firstEvent);
        const StrategyOrderEvent* secondOrderEvent = std::get_if<StrategyOrderEvent>(&secondEvent);

        AssertNotNull(firstOrderEvent);
        AssertNotNull(secondOrderEvent);

        AssertNotEqual(firstOrderEvent->orderId, secondOrderEvent->orderId, "Order IDs must be unique");
        AssertTrue(secondOrderEvent->orderId > firstOrderEvent->orderId, "Order IDs must increase");
        AssertNotNull(fixture.findOrder(firstOrderEvent->orderId));
        AssertNotNull(fixture.findOrder(secondOrderEvent->orderId));
    }

    /// OMS корректно создаёт несколько ордеров последовательно.
    void testMultipleOrdersCreation()
    {
        tests::OmsFixture fixture;

        const OrderRequest firstRequest = makeRequest();
        const OrderRequest secondRequest = makeRequest({
            .instrument = 2,
            .side = Side::Sell,
            .price = Price { 200 },
            .quantity = Quantity { 20 },
            .strategyId = 2
        });

        const OrderRequest thirdRequest = makeRequest({
            .instrument = 3,
            .price = Price { 300 },
            .quantity = Quantity { 30 },
            .strategyId = 3
        });

        fixture.sendStrategyCommand(StrategyOrderCommand { firstRequest });
        fixture.sendStrategyCommand(StrategyOrderCommand { secondRequest });
        fixture.sendStrategyCommand(StrategyOrderCommand { thirdRequest });

        fixture.stop();

        AssertEqual(std::size_t { 3 }, fixture.orderCount(),
                    "OMS must contain three orders");

        const StrategyEvent firstEvent  = fixture.popStrategyEvent();
        const StrategyEvent secondEvent = fixture.popStrategyEvent();
        const StrategyEvent thirdEvent  = fixture.popStrategyEvent();

        const StrategyOrderEvent* firstOrderEvent  = std::get_if<StrategyOrderEvent>(&firstEvent);
        const StrategyOrderEvent* secondOrderEvent = std::get_if<StrategyOrderEvent>(&secondEvent);
        const StrategyOrderEvent* thirdOrderEvent  = std::get_if<StrategyOrderEvent>(&thirdEvent);

        AssertNotNull(firstOrderEvent);
        AssertNotNull(secondOrderEvent);
        AssertNotNull(thirdOrderEvent);

        AssertNotEqual(firstOrderEvent->orderId, secondOrderEvent->orderId);
        AssertNotEqual(firstOrderEvent->orderId, thirdOrderEvent->orderId);
        AssertNotEqual(secondOrderEvent->orderId, thirdOrderEvent->orderId);

        const Order* firstOrder  = fixture.findOrder(firstOrderEvent->orderId);
        const Order* secondOrder = fixture.findOrder(secondOrderEvent->orderId);
        const Order* thirdOrder  = fixture.findOrder(thirdOrderEvent->orderId);

        AssertNotNull(firstOrder);
        AssertNotNull(secondOrder);
        AssertNotNull(thirdOrder);

        AssertEqual(firstRequest.instrument, firstOrder->instrument);
        AssertEqual(secondRequest.instrument, secondOrder->instrument);
        AssertEqual(thirdRequest.instrument, thirdOrder->instrument);

        AssertEqual(firstRequest.strategyId, firstOrder->strategyId);
        AssertEqual(secondRequest.strategyId, secondOrder->strategyId);
        AssertEqual(thirdRequest.strategyId, thirdOrder->strategyId);
    }

    /// После регистрации ордера Strategy получает StrategyOrderEvent со статусом PendingNew.
    void testOrderCreationEventPublished()
    {
        tests::OmsFixture fixture;

        const OrderRequest request = makeRequest();
        fixture.sendStrategyCommand(StrategyOrderCommand { request });

        fixture.stop();

        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent");
        AssertEqual(request.strategyId, orderEvent->strategyId);
        AssertEqual(request.instrument, orderEvent->instrument);
        AssertEqual(OrderStatus::PendingNew, orderEvent->status);
        AssertNotEqual(OrderId { 0 }, orderEvent->orderId, "Created order must have a valid OrderId");
    }

    /// После регистрации ордера Execution получает CreateOrderCommand с корректными параметрами.
    void testCreateOrderCommandPublished()
    {
        tests::OmsFixture fixture;

        const OrderRequest request = makeRequest();
        fixture.sendStrategyCommand(StrategyOrderCommand { request });

        fixture.stop();

        const ExecutionCommand command = fixture.popExecutionCommand();
        const CreateOrderCommand* createCommand = std::get_if<CreateOrderCommand>(&command);

        AssertNotNull(createCommand, "Expected CreateOrderCommand");

        AssertEqual(request.instrument, createCommand->instrument);
        AssertEqual(request.side, createCommand->side);
        AssertEqual(request.type, createCommand->type);
        AssertEqual(request.timeInForce, createCommand->timeInForce);
        AssertEqual(request.price, createCommand->price);
        AssertEqual(request.quantity, createCommand->quantity);
        AssertNotEqual(OrderId { 0 }, createCommand->orderId,"CreateOrderCommand must have a valid OrderId");
    }

    /// Новый ордер создаётся с нулевым filledQuantity.
    void testCreatedOrderHasZeroFilledQuantity()
    {
        tests::OmsFixture fixture;

        const OrderRequest request = makeRequest();

        fixture.sendStrategyCommand(StrategyOrderCommand { request });
        fixture.stop();

        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent");

        const Order* order = fixture.findOrder(orderEvent->orderId);

        AssertNotNull(order, "Created order must exist in OMS");
        AssertEqual(Quantity {}, order->filledQuantity);
    }

    /// До получения ответа от Exchange у ордера отсутствует ExchangeOrderId.
    void testCreatedOrderHasNoExchangeOrderId()
    {
        tests::OmsFixture fixture;

        const OrderRequest request = makeRequest();

        fixture.sendStrategyCommand(StrategyOrderCommand { request });
        fixture.stop();

        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent");

        const Order* order = fixture.findOrder(orderEvent->orderId);

        AssertNotNull(order, "Created order must exist in OMS");
        AssertEqual(ExchangeOrderId { 0 }, order->exchangeOrderId);
    }


    /// Новый ордер находится в открытом состоянии.
    void testCreatedOrderIsOpen()
    {
        tests::OmsFixture fixture;

        const OrderRequest request = makeRequest();

        fixture.sendStrategyCommand(StrategyOrderCommand { request });
        fixture.stop();

        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent");

        const Order* order = fixture.findOrder(orderEvent->orderId);

        AssertNotNull(order, "Created order must exist in OMS");
        AssertTrue(fixture.isOrderOpen(orderEvent->orderId));
    }

    /// Создание ордера не изменяет текущую позицию.
    void testOrderCreationDoesNotModifyPosition()
    {
        tests::OmsFixture fixture;
        const OrderRequest request = makeRequest();

        AssertTrue(fixture.findPosition(request.instrument) == nullptr, "Position must not exist before order creation");

        fixture.sendStrategyCommand(StrategyOrderCommand { request });
        fixture.stop();

        AssertTrue(fixture.findPosition(request.instrument) == nullptr, "Order creation must not create or modify a position");
    }

    void testOrderCreationDoesNotModifyExistingOrders()
    {
        tests::OmsFixture fixture;

        const OrderRequest firstRequest = makeRequest();

        const OrderRequest secondRequest = makeRequest({
            .instrument = 2,
            .side = Side::Sell,
            .price = Price { 200 },
            .quantity = Quantity { 20 },
            .strategyId = 2
        });

        fixture.sendStrategyCommand(StrategyOrderCommand { firstRequest });
        fixture.sendStrategyCommand(StrategyOrderCommand { secondRequest });

        fixture.stop();

        AssertEqual(std::size_t { 2 }, fixture.orderCount());

        const StrategyEvent firstEvent = fixture.popStrategyEvent();
        const StrategyEvent secondEvent = fixture.popStrategyEvent();

        const StrategyOrderEvent* firstOrderEvent = std::get_if<StrategyOrderEvent>(&firstEvent);
        const StrategyOrderEvent* secondOrderEvent = std::get_if<StrategyOrderEvent>(&secondEvent);

        AssertNotNull(firstOrderEvent);
        AssertNotNull(secondOrderEvent);

        const Order* firstOrder = fixture.findOrder(firstOrderEvent->orderId);
        const Order* secondOrder = fixture.findOrder(secondOrderEvent->orderId);

        AssertNotNull(firstOrder);
        AssertNotNull(secondOrder);

        AssertEqual(firstRequest.instrument, firstOrder->instrument);
        AssertEqual(firstRequest.side, firstOrder->side);
        AssertEqual(firstRequest.price, firstOrder->price);
        AssertEqual(firstRequest.quantity, firstOrder->quantity);
        AssertEqual(firstRequest.strategyId, firstOrder->strategyId);

        AssertEqual(secondRequest.instrument, secondOrder->instrument);
        AssertEqual(secondRequest.side, secondOrder->side);
        AssertEqual(secondRequest.price, secondOrder->price);
        AssertEqual(secondRequest.quantity, secondOrder->quantity);
        AssertEqual(secondRequest.strategyId, secondOrder->strategyId);
    }

}
