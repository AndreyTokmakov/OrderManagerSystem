#include "oms_fixture.hpp"
#include "test_support/testing.hpp"

namespace oms::risk_management
{
    using namespace trading;

    using testing::AssertEqual;
    using testing::AssertNotEqual;
    using testing::AssertNotNull;
    using testing::AssertTrue;

    using strategy::StrategyEvent;
    using strategy::StrategyOrderEvent;

    using order_management::Order;
    using order_management::OrderRequest;
    using order_management::StrategyOrderCommand;

    using execution::CreateOrderCommand;
    using execution::ExecutionCommand;

    using risk::RiskLimits;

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
    config::Config makeConfig(const RiskLimits& limits)
    {
        config::Config cfg {};
        cfg.riskLimits = limits;
        return cfg;
    }

    [[nodiscard]]
    StrategyOrderEvent popOrderEvent(tests::OmsFixture& fixture,
                                     const std::source_location location = std::source_location::current())
    {
        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent", testing::Action::Terminate, location);

        return *orderEvent;
    }

    [[nodiscard]]
    CreateOrderCommand popCreateOrderCommand(tests::OmsFixture& fixture,
                                             const std::source_location location = std::source_location::current())
    {
        const ExecutionCommand command = fixture.popExecutionCommand();
        const CreateOrderCommand* createCommand = std::get_if<CreateOrderCommand>(&command);

        AssertNotNull(createCommand, "Expected CreateOrderCommand", testing::Action::Terminate, location);

        return *createCommand;
    }

    void checkRejectedEvent(tests::OmsFixture& fixture,
                            const std::source_location location = std::source_location::current())
    {
        const StrategyOrderEvent event = popOrderEvent(fixture);
        AssertEqual(OrderStatus::Rejected, event.status, testing::Action::Terminate, location);
    }

    [[nodiscard]]
    StrategyOrderEvent checkAcceptedEvent(tests::OmsFixture& fixture,
                            const std::source_location location = std::source_location::current())
    {
        const StrategyOrderEvent event = popOrderEvent(fixture);
        AssertEqual(OrderStatus::PendingNew, event.status, testing::Action::Terminate, location);
        AssertTrue(event.orderId != 0, "Accepted order must have an OrderId", testing::Action::Terminate, location);
        return event;
    }
}


namespace oms::risk_management
{
    void testMaxOrderQuantityExceeded()
    {
        constexpr RiskLimits limits {
            .maxOrderQuantity = Quantity { 10 },
            .maxPositionQuantity = Quantity { 1000 },
            .maxNotional = Price { 1'000'000 }
        };

        const config::Config cfg = makeConfig(limits);
        tests::OmsFixture fixture { cfg };

        fixture.sendStrategyCommand(makeRequest({
            .quantity = Quantity { 11 }
        }));

        fixture.stop();

        checkRejectedEvent(fixture);
        AssertEqual(std::size_t { 0 }, fixture.orderCount());
    }

    void testMaxOrderQuantityAccepted()
    {
        constexpr RiskLimits limits {
            .maxOrderQuantity = Quantity { 10 },
            .maxPositionQuantity = Quantity { 1000 },
            .maxNotional = Price { 1'000'000 }
        };

        const config::Config cfg = makeConfig(limits);
        tests::OmsFixture fixture { cfg };

        fixture.sendStrategyCommand(makeRequest({
            .quantity = Quantity { 10 }
        }));

        fixture.stop();

        const StrategyOrderEvent event = checkAcceptedEvent(fixture);
        const CreateOrderCommand command = popCreateOrderCommand(fixture);

        AssertNotEqual(OrderId {}, event.orderId);
        AssertEqual(std::size_t { 1 }, fixture.orderCount());
    }

    void testMaxPositionQuantityExceeded()
    {
        constexpr RiskLimits limits {
            .maxOrderQuantity = Quantity { 1000 },
            .maxPositionQuantity = Quantity { 10 },
            .maxNotional = Price { 1'000'000 }
        };

        const config::Config cfg = makeConfig(limits);
        tests::OmsFixture fixture { cfg };

        fixture.sendStrategyCommand(makeRequest({
            .quantity = Quantity { 11 }
        }));

        fixture.stop();

        checkRejectedEvent(fixture);
        AssertEqual(std::size_t { 0 }, fixture.orderCount());
    }

    void testMaxPositionQuantityAccepted()
    {
        constexpr RiskLimits limits {
            .maxOrderQuantity = Quantity { 1000 },
            .maxPositionQuantity = Quantity { 10 },
            .maxNotional = Price { 1'000'000 }
        };

        const config::Config cfg = makeConfig(limits);
        tests::OmsFixture fixture { cfg };

        fixture.sendStrategyCommand(makeRequest({
            .quantity = Quantity { 10 }
        }));

        fixture.stop();

        const StrategyOrderEvent event = checkAcceptedEvent(fixture);
        const CreateOrderCommand command = popCreateOrderCommand(fixture);

        AssertNotEqual(OrderId {}, event.orderId);
        AssertEqual(std::size_t { 1 }, fixture.orderCount());
    }

    void testMaxNotionalExceeded()
    {
        constexpr RiskLimits limits {
            .maxOrderQuantity = Quantity { 1000 },
            .maxPositionQuantity = Quantity { 1000 },
            .maxNotional = Price { 1000 }
        };

        const config::Config cfg = makeConfig(limits);
        tests::OmsFixture fixture { cfg };

        fixture.sendStrategyCommand(makeRequest({
            .price = Price { 100 },
            .quantity = Quantity { 11 }
        }));

        fixture.stop();

        checkRejectedEvent(fixture);
        AssertEqual(std::size_t { 0 }, fixture.orderCount());
    }

    void testMaxNotionalAccepted()
    {
        constexpr RiskLimits limits {
            .maxOrderQuantity = Quantity { 1000 },
            .maxPositionQuantity = Quantity { 1000 },
            .maxNotional = Price { 1000 }
        };

        const config::Config cfg = makeConfig(limits);
        tests::OmsFixture fixture { cfg };

        fixture.sendStrategyCommand(makeRequest({
            .price = Price { 100 },
            .quantity = Quantity { 10 }
        }));

        fixture.stop();

        const StrategyOrderEvent event = checkAcceptedEvent(fixture);
        const CreateOrderCommand _ = popCreateOrderCommand(fixture);

        AssertNotEqual(OrderId {}, event.orderId);
        AssertEqual(std::size_t { 1 }, fixture.orderCount());
    }

    void testRiskLimitsFromConfig()
    {
        constexpr RiskLimits limits {
            .maxOrderQuantity = Quantity { 10 },
            .maxPositionQuantity = Quantity { 1000 },
            .maxNotional = Price { 1'000'000 }
        };

        const config::Config cfg = makeConfig(limits);
        tests::OmsFixture fixture { cfg };

        fixture.sendStrategyCommand(makeRequest({
            .quantity = Quantity { 11 }
        }));

        fixture.stop();

        checkRejectedEvent(fixture);
        AssertEqual(std::size_t { 0 }, fixture.orderCount());
    }

    void testRiskRejectionEventPublished()
    {
        constexpr RiskLimits limits {
            .maxOrderQuantity = Quantity { 10 },
            .maxPositionQuantity = Quantity { 1000 },
            .maxNotional = Price { 1'000'000 }
        };

        const config::Config cfg = makeConfig(limits);
        tests::OmsFixture fixture { cfg };

        fixture.sendStrategyCommand(makeRequest({
            .quantity = Quantity { 11 }
        }));

        fixture.stop();

        const StrategyOrderEvent event = popOrderEvent(fixture);

        AssertEqual(OrderStatus::Rejected, event.status);
        AssertEqual(InstrumentId { 1 }, event.instrument);
        AssertEqual(StrategyId { 1 }, event.strategyId);
    }

    void testRiskRejectionDoesNotCreateOrder()
    {
        constexpr RiskLimits limits {
            .maxOrderQuantity = Quantity { 10 },
            .maxPositionQuantity = Quantity { 1000 },
            .maxNotional = Price { 1'000'000 }
        };

        const config::Config cfg = makeConfig(limits);
        tests::OmsFixture fixture { cfg };

        fixture.sendStrategyCommand(makeRequest({
            .quantity = Quantity { 11 }
        }));

        fixture.stop();

        checkRejectedEvent(fixture);
        AssertEqual(std::size_t { 0 }, fixture.orderCount());
    }

    void testRiskRejectionDoesNotPublishExecutionCommand()
    {
        constexpr RiskLimits limits {
            .maxOrderQuantity = Quantity { 10 },
            .maxPositionQuantity = Quantity { 1000 },
            .maxNotional = Price { 1'000'000 }
        };

        const config::Config cfg = makeConfig(limits);
        tests::OmsFixture fixture { cfg };

        fixture.sendStrategyCommand(makeRequest({
            .quantity = Quantity { 11 }
        }));

        fixture.stop();

        checkRejectedEvent(fixture);
        AssertTrue(!fixture.hasExecutionCommand(),"Rejected order must not publish an ExecutionCommand");
    }

    void testOrderIdNotConsumedOnRiskRejection()
    {
        constexpr RiskLimits limits {
            .maxOrderQuantity = Quantity { 10 },
            .maxPositionQuantity = Quantity { 1000 },
            .maxNotional = Price { 1'000'000 }
        };

        const config::Config cfg = makeConfig(limits);
        tests::OmsFixture fixture { cfg };

        const OrderId expectedOrderId = fixture.nextOrderId();

        fixture.sendStrategyCommand(makeRequest({
            .quantity = Quantity { 11 }
        }));

        fixture.stop();

        checkRejectedEvent(fixture);
        AssertEqual(expectedOrderId, fixture.nextOrderId());
    }
}