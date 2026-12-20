/**============================================================================
Name        : test_order_submission.cpp.hpp
Created on  : 10.12.2026
Author      : Andrei Tokmakov
============================================================================**/

#include "oms_fixture.hpp"
#include "test_support/testing.hpp"

#include <source_location>

namespace oms::order_submission
{
    using namespace trading;

    using testing::AssertEqual;
    using testing::AssertNotEqual;
    using testing::AssertNotNull;
    using testing::AssertTrue;
    using testing::Action::Terminate;

    using strategy::StrategyEvent;
    using strategy::StrategyOrderEvent;

    using order_management::Order;
    using order_management::OrderRequest;
    using order_management::StrategyOrderCommand;

    using execution::CreateOrderCommand;
    using execution::ErrorCode;
    using execution::ExecutionCommand;
    using execution::OrderGatewayError;
    using execution::OrderResponse;
    using execution::OrderSubmissionEvent;
    using execution::OrderSubmissionResult;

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
            params.instrument,
            params.side,
            params.type,
            params.timeInForce,
            params.price,
            params.quantity,
            params.strategyId,
            params.timestamp
        };
    }

    [[nodiscard]]
    StrategyOrderEvent popOrderEvent(tests::OmsFixture& fixture,
                                     const std::source_location location = std::source_location::current())
    {
        const StrategyEvent event = fixture.popStrategyEvent();
        const StrategyOrderEvent* orderEvent = std::get_if<StrategyOrderEvent>(&event);

        AssertNotNull(orderEvent, "Expected StrategyOrderEvent", Terminate, location);
        return *orderEvent;
    }

    [[nodiscard]]
    CreateOrderCommand popCreateOrderCommand(tests::OmsFixture& fixture,
                                             const std::source_location location = std::source_location::current())
    {
        const ExecutionCommand command = fixture.popExecutionCommand();
        const CreateOrderCommand* createCommand = std::get_if<CreateOrderCommand>(&command);

        AssertNotNull(
            createCommand,
            "Expected CreateOrderCommand",
            testing::Action::Terminate,
            location
        );

        return *createCommand;
    }

    [[nodiscard]]
    OrderSubmissionEvent makeSuccessEvent(const OrderId orderId,
                                          const ExchangeOrderId exchangeOrderId,
                                          const OrderStatus status = OrderStatus::New)
    {
        return {
            .orderId = orderId,
            .response = OrderResponse {OrderSubmissionResult {
                .clientOrderId = orderId,
                .exchangeOrderId = exchangeOrderId,
                .status = status
            }},
            .completionTimestamp = {}
        };
    }

    [[nodiscard]]
    OrderSubmissionEvent makeErrorEvent(const OrderId orderId,
                                        const ErrorCode errorCode)
    {
        return {
            .orderId = orderId,
            .response = std::unexpected {OrderGatewayError {
                .code = errorCode,
                .exchangeErrorCode = 0,
                .message = "Test submission error"
            }},
            .completionTimestamp = {}
        };
    }

    [[nodiscard]]
    OrderSubmissionEvent makeMismatchedSuccessEvent(const OrderId orderId,
                                                    const OrderId responseOrderId,
                                                    const ExchangeOrderId exchangeOrderId)
    {
        return {
            .orderId = orderId,
            .response = OrderResponse { OrderSubmissionResult {
                .clientOrderId = responseOrderId,
                .exchangeOrderId = exchangeOrderId,
                .status = OrderStatus::New
            }},
            .completionTimestamp = {}
        };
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

    void checkSubmissionError(const ErrorCode errorCode,
                              const OrderStatus expectedStatus,
                              const bool expectStrategyEvent,
                              const std::source_location location = std::source_location::current())
    {
        tests::OmsFixture fixture {};

        const OrderId orderId = fixture.nextOrderId();

        fixture.sendStrategyCommand(makeRequest());
        fixture.sendExecutionResult(makeErrorEvent(orderId, errorCode));
        fixture.stop();

        // OMS always publishes PendingNew after creating the order.
        const StrategyOrderEvent pendingEvent = popOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingNew, pendingEvent.status, Terminate, location);
        AssertEqual(orderId, pendingEvent.orderId, Terminate, location);

        if (expectStrategyEvent)
        {
            const StrategyOrderEvent event = popOrderEvent(fixture);

            AssertEqual(expectedStatus, event.status, Terminate, location);
            AssertEqual(orderId, event.orderId, Terminate, location);
        }

        checkOrderStatus(fixture, orderId, expectedStatus, location);

        AssertEqual(false, fixture.hasStrategyEvent(), Terminate, location);
    }
}

namespace oms::order_submission
{
    /**
     * Successful submission response changes order status from PendingNew to New.
     *
     * Test steps:
     * 1. Send a new order request from Strategy to OMS.
     *    - OMS creates the order with PendingNew status.
     *    - Strategy receives a StrategyOrderEvent with PendingNew status.
     *    - OMS publishes a CreateOrderCommand to Execution.
     * 2. Send a successful submission response from Execution containing:
     *    - the corresponding OrderId;
     *    - the ExchangeOrderId assigned by Exchange;
     *    - the New order status.
     * 3. Run OMS to process the order request and submission response.
     * 4. Verify that Strategy receives an order event with New status.
     * 5. Verify that both events refer to the same order.
     * 6. Verify that the order stored in OMS has the New status.
     */
    void testOrderSubmissionSuccess()
    {
        tests::OmsFixture fixture {};

        fixture.sendStrategyCommand(makeRequest());
        fixture.sendExecutionResult(makeSuccessEvent(
            OrderId { 1 },
            ExchangeOrderId { 12345 }
        ));

        fixture.stop();

        const StrategyOrderEvent pendingEvent = popOrderEvent(fixture);
        const StrategyOrderEvent newEvent = popOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingNew, pendingEvent.status);
        AssertEqual(OrderStatus::New, newEvent.status);
        AssertEqual(pendingEvent.orderId, newEvent.orderId);

        checkOrderStatus(fixture, newEvent.orderId, OrderStatus::New);
    }

    /**
     * Explicit Exchange rejection changes order status to Rejected.
     *
     * Test steps:
     * 1. Send a new order request from Strategy to OMS.
     *    - OMS creates the order with PendingNew status.
     *    - Strategy receives a StrategyOrderEvent with PendingNew status.
     *    - OMS publishes a CreateOrderCommand to Execution.
     * 2. Send an OrderSubmissionEvent from Execution containing an ExchangeRejected error.
     * 3. Verify that Strategy receives an order event with Rejected status.
     * 4. Verify that both events refer to the same order.
     * 5. Verify that the order stored in OMS has the Rejected status.
     */
    void testOrderSubmissionRejected()
    {
        tests::OmsFixture fixture {};

        fixture.sendStrategyCommand(makeRequest());
        fixture.sendExecutionResult(makeErrorEvent(
            OrderId { 1 },
            ErrorCode::ExchangeRejected
        ));

        fixture.stop();

        const StrategyOrderEvent pendingEvent = popOrderEvent(fixture);
        const StrategyOrderEvent rejectedEvent = popOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingNew, pendingEvent.status);
        AssertEqual(OrderStatus::Rejected, rejectedEvent.status);
        AssertEqual(pendingEvent.orderId, rejectedEvent.orderId);

        checkOrderStatus(fixture, rejectedEvent.orderId, OrderStatus::Rejected);
    }

    /**
     * OMS stores the ExchangeOrderId received from the Exchange.
     *
     * Test steps:
     * 1. Send a new order request from Strategy to OMS.
     *    - OMS creates the order with PendingNew status.
     *    - Strategy receives a StrategyOrderEvent with PendingNew status.
     *    - OMS publishes a CreateOrderCommand to Execution.
     * 2. Send a successful submission response from Execution containing:
     *    - the corresponding OrderId;
     *    - the ExchangeOrderId assigned by Exchange;
     *    - the New order status.
     * 3. Run OMS to process the order request and submission response.
     * 4. Verify that Strategy receives an order event with New status.
     * 5. Verify that both events refer to the same order.
     * 6. Verify that OMS stores the ExchangeOrderId received from Exchange.
     */
    void testOrderSubmissionExchangeOrderId()
    {
        constexpr ExchangeOrderId expectedExchangeOrderId { 987654 };

        tests::OmsFixture fixture {};

        fixture.sendStrategyCommand(makeRequest());
        fixture.sendExecutionResult(makeSuccessEvent(
            OrderId { 1 },
            expectedExchangeOrderId
        ));

        fixture.stop();

        const StrategyOrderEvent pendingEvent = popOrderEvent(fixture);
        const StrategyOrderEvent newEvent = popOrderEvent(fixture);

        AssertEqual(pendingEvent.orderId, newEvent.orderId);

        const Order* order = fixture.findOrder(newEvent.orderId);

        AssertNotNull(order, "Expected Order to exist", Terminate);

        AssertEqual(OrderStatus::PendingNew, pendingEvent.status);
        AssertEqual(OrderStatus::New, newEvent.status);
        AssertEqual(expectedExchangeOrderId, order->exchangeOrderId);
    }

#if 0
    /**
     * Verifies the order lifecycle during successful order submission.
     *
     * Test steps:
     * 1. Send a new order request from Strategy to OMS.
     * 2. Verify that OMS creates a new Order:
     *    - assigns an internal OrderId;
     *    - sets the initial status to PendingNew;
     *    - leaves ExchangeOrderId unset.
     * 3. Send a successful order submission response from Execution to OMS.
     * 4. Verify that OMS updates the existing Order:
     *    - changes its status to New;
     *    - stores the ExchangeOrderId assigned by Exchange.
     *
     * Expected result:
     * The same Order instance is updated throughout its lifecycle.
     * Its internal OrderId remains unchanged, while its ExchangeOrderId
     * is assigned only after successful submission.
     */
    void testOrderLifecycleSubmissionSuccess()
    {
        constexpr OrderId expectedOrderId { 1 };
        constexpr ExchangeOrderId expectedExchangeOrderId { 987654 };

        tests::OmsFixture fixture {};

        // Step 1: Strategy sends a new order request.
        fixture.sendStrategyCommand(makeRequest());

        // Process the Strategy command here.

        const order_management::Order* order =
            fixture.findOrder(expectedOrderId);

        AssertNotNull(order);
        AssertEqual(order->clientOrderId, expectedOrderId);
        AssertEqual(order->status, OrderStatus::PendingNew);
        AssertEqual(order->exchangeOrderId, ExchangeOrderId { 0 });

        // Step 2: Execution reports successful order submission.
        fixture.sendExecutionResult(makeSuccessEvent(
            expectedOrderId,
            expectedExchangeOrderId
        ));

        // Process the Execution result here.

        order = fixture.findOrder(expectedOrderId);

        AssertNotNull(order);
        AssertEqual(order->status, OrderStatus::New);
        AssertEqual(order->exchangeOrderId, expectedExchangeOrderId);
    }
#endif

    /**
     * Verifies that OMS publishes Strategy events after processing an order submission result.
     *
     * Test steps:
     * 1. Send a new order request from Strategy to OMS.
     * 2. OMS creates the order:
     *    - assigns an internal OrderId;
     *    - sets the initial status to PendingNew;
     *    - publishes a StrategyOrderEvent with PendingNew status.
     * 3. Send a successful order submission result from Execution to OMS.
     * 4. OMS processes the submission result:
     *    - updates the order status to New;
     *    - stores the ExchangeOrderId assigned by Exchange;
     *    - publishes a StrategyOrderEvent with New status.
     * 5. Verify that:
     *    - Strategy receives both PendingNew and New events;
     *    - both events refer to the same order;
     *    - the New event contains the expected InstrumentId and StrategyId;
     *    - no unexpected Strategy events are published.
     */
    void testOrderSubmissionEventPublished()
    {
        constexpr ExchangeOrderId exchangeOrderId { 12345 };

        tests::OmsFixture fixture {};

        fixture.sendStrategyCommand(makeRequest({
            .instrument = InstrumentId { 42 },
            .strategyId = StrategyId { 7 }
        }));

        fixture.sendExecutionResult(makeSuccessEvent(
            OrderId { 1 },
            exchangeOrderId
        ));

        fixture.stop();

        const StrategyOrderEvent pendingEvent = popOrderEvent(fixture);
        const StrategyOrderEvent newEvent = popOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingNew, pendingEvent.status);
        AssertEqual(OrderStatus::New, newEvent.status);
        AssertEqual(pendingEvent.orderId, newEvent.orderId);
        AssertEqual(InstrumentId { 42 }, newEvent.instrument);
        AssertEqual(StrategyId { 7 }, newEvent.strategyId);
        AssertTrue(!fixture.hasStrategyEvent(), "Unexpected additional StrategyEvent");
    }

    /**
     * Verifies OMS order state handling for different submission errors.
     *
     * Test scenarios:
     *
     * 1. Definitive submission errors:
     *    - InvalidRequest;
     *    - SigningFailed;
     *    - ExchangeRejected;
     *    - RateLimited;
     *    - SessionUnavailable.
     *
     *    Expected behavior:
     *    - OMS treats the submission as definitively failed;
     *    - the order status changes to Rejected;
     *    - Strategy receives an order event with Rejected status.
     *
     * 2. Ambiguous submission errors:
     *    - TransportError;
     *    - InvalidResponse;
     *    - Timeout;
     *    - Unknown.
     *
     *    Expected behavior:
     *    - OMS cannot determine whether Exchange accepted the order;
     *    - the order remains in PendingNew;
     *    - OMS does not treat the order as definitively rejected;
     *    - the order remains subject to subsequent reconciliation.
     *
     * The test verifies that definitive failures and ambiguous outcomes
     * are handled differently and do not result in incorrect order states.
     */
    void testSubmissionErrorHandling()
    {
        // Definitive errors.
        checkSubmissionError(ErrorCode::InvalidRequest, OrderStatus::Rejected, true);
        checkSubmissionError(ErrorCode::SigningFailed, OrderStatus::Rejected, true);
        checkSubmissionError(ErrorCode::ExchangeRejected, OrderStatus::Rejected, true);
        checkSubmissionError(ErrorCode::RateLimited, OrderStatus::Rejected, true);
        checkSubmissionError(ErrorCode::SessionUnavailable, OrderStatus::Rejected, true);

        // Ambiguous errors.
        checkSubmissionError(ErrorCode::TransportError, OrderStatus::PendingNew, false);
        checkSubmissionError(ErrorCode::InvalidResponse, OrderStatus::PendingNew, false);
        checkSubmissionError(ErrorCode::Timeout, OrderStatus::PendingNew, false);
        checkSubmissionError(ErrorCode::Unknown, OrderStatus::PendingNew, false);
    }


    /**
     * Submission result for an unknown OrderId must not modify existing orders.
     */
    void testUnknownOrderSubmission()
    {
        tests::OmsFixture fixture {};

        fixture.sendStrategyCommand(makeRequest());
        fixture.sendExecutionResult(makeSuccessEvent(
            OrderId { 999999 },
            ExchangeOrderId { 12345 }
        ));

        fixture.stop();

        const StrategyOrderEvent pendingEvent = popOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingNew, pendingEvent.status);
        AssertTrue(!fixture.hasStrategyEvent(),"Unknown submission result must not publish StrategyEvent");
        AssertEqual(std::size_t { 1 }, fixture.orderCount());

        checkOrderStatus(fixture, pendingEvent.orderId, OrderStatus::PendingNew);
    }

    /**
     * Repeated identical submission result must be processed idempotently.
     *
     * The second ACK must not:
     * - modify the order state;
     * - publish another StrategyEvent;
     * - publish another ExecutionCommand.
     */
    void testDuplicateSubmissionResult()
    {
        constexpr ExchangeOrderId exchangeOrderId { 12345 };
        tests::OmsFixture fixture {};

        fixture.sendStrategyCommand(makeRequest());
        fixture.sendExecutionResult(makeSuccessEvent(OrderId { 1 }, exchangeOrderId));
        fixture.sendExecutionResult(makeSuccessEvent(OrderId { 1 }, exchangeOrderId));
        fixture.stop();

        const StrategyOrderEvent pendingEvent = popOrderEvent(fixture);
        const StrategyOrderEvent newEvent = popOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingNew, pendingEvent.status);
        AssertEqual(OrderStatus::New, newEvent.status);
        AssertEqual(pendingEvent.orderId, newEvent.orderId);

        checkOrderStatus(fixture, newEvent.orderId, OrderStatus::New);

        const Order* order = fixture.findOrder(newEvent.orderId);

        AssertNotNull(order, "Expected Order to exist", Terminate);
        AssertEqual(exchangeOrderId, order->exchangeOrderId);
        AssertTrue(!fixture.hasStrategyEvent(), "Duplicate submission result must not publish another StrategyEvent");

        const CreateOrderCommand command = popCreateOrderCommand(fixture);

        AssertEqual(newEvent.orderId, command.orderId);
        AssertTrue(!fixture.hasExecutionCommand(), "Duplicate submission result must not publish another ExecutionCommand");
    }

    /**
     * Verifies that OMS ignores a successful submission result when its
     * clientOrderId does not match the order associated with the event.
     *
     * Test scenario:
     * 1. Send a new order request from Strategy to OMS.
     * 2. OMS creates the order with an internal OrderId and sets its status
     *    to PendingNew.
     * 3. Send a successful submission result containing:
     *    - the OrderId of the existing order in the event;
     *    - a different clientOrderId in the response;
     *    - a valid ExchangeOrderId.
     * 4. Verify that OMS ignores the mismatched result:
     *    - the order remains in PendingNew;
     *    - the ExchangeOrderId is not assigned;
     *    - no additional StrategyEvent is published.
     *
     * This test ensures that a submission result cannot update an order
     * when the clientOrderId returned by Execution does not match the
     * expected order identifier.
     */
    void testSubmissionClientOrderIdMismatch()
    {
        constexpr OrderId responseOrderId { 999 };
        constexpr ExchangeOrderId exchangeOrderId { 12345 };

        tests::OmsFixture fixture {};

        fixture.sendStrategyCommand(makeRequest());
        fixture.sendExecutionResult(makeMismatchedSuccessEvent(OrderId { 1 }, responseOrderId, exchangeOrderId));
        fixture.stop();

        const StrategyOrderEvent pendingEvent = popOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingNew, pendingEvent.status);

        checkOrderStatus(fixture, pendingEvent.orderId, OrderStatus::PendingNew);

        const Order* order = fixture.findOrder(pendingEvent.orderId);

        AssertNotNull(order, "Expected Order to exist", testing::Action::Terminate);
        AssertEqual(ExchangeOrderId {}, order->exchangeOrderId);
        AssertTrue(!fixture.hasStrategyEvent(), "Mismatched clientOrderId must not publish StrategyEvent");
    }

    /**
     * Verifies that a duplicate submission result with a conflicting ExchangeOrderId does
     * not overwrite the ExchangeOrderId assigned by the first successful submission result.
     *
     * Test scenario:
     * 1. Send a new order request from Strategy to OMS.
     * 2. OMS creates the order with PendingNew status.
     * 3. Send the first successful submission result containing:
     *    - the order's clientOrderId;
     *    - the first ExchangeOrderId.
     * 4. OMS processes the result:
     *    - updates the order status to New;
     *    - stores the first ExchangeOrderId;
     *    - publishes a StrategyOrderEvent with New status.
     * 5. Send a duplicate submission result for the same order, but with a different ExchangeOrderId.
     * 6. Verify that OMS ignores the conflicting duplicate:
     *    - the original ExchangeOrderId remains unchanged;
     *    - the order status remains New;
     *    - no additional StrategyEvent is published.
     *
     * This test ensures that a duplicate submission result cannot overwrite
     * the ExchangeOrderId established by the first successful response.
     */
    void testDuplicateSubmissionConflictingExchangeOrderId()
    {
        constexpr ExchangeOrderId firstExchangeOrderId { 12345 };
        constexpr ExchangeOrderId secondExchangeOrderId { 67890 };

        tests::OmsFixture fixture {};

        fixture.sendStrategyCommand(makeRequest());
        fixture.sendExecutionResult(makeSuccessEvent(OrderId { 1 }, firstExchangeOrderId));
        fixture.sendExecutionResult(makeSuccessEvent(OrderId { 1 }, secondExchangeOrderId));

        fixture.stop();

        const StrategyOrderEvent pendingEvent = popOrderEvent(fixture);
        const StrategyOrderEvent newEvent = popOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingNew, pendingEvent.status);
        AssertEqual(OrderStatus::New, newEvent.status);

        const Order* order = fixture.findOrder(newEvent.orderId);

        AssertNotNull(order, "Expected Order to exist");

        AssertEqual(firstExchangeOrderId, order->exchangeOrderId);
        AssertEqual(OrderStatus::New, order->status);
        AssertTrue(!fixture.hasStrategyEvent(), "Conflicting duplicate must not publish another StrategyEvent");
    }

    /**
     * Verifies that processing a submission result for one order does not
     * modify the state of any other order.
     *
     * Test scenario:
     * 1. Send two new order requests from different instruments and strategies.
     * 2. OMS creates both orders with PendingNew status and publishes
     *    a StrategyOrderEvent for each order.
     * 3. Send a successful submission result for the first order only.
     * 4. Run OMS and verify that:
     *    - the first order transitions from PendingNew to New;
     *    - the first order receives the expected ExchangeOrderId;
     *    - the second order remains in PendingNew;
     *    - the second order's ExchangeOrderId remains unset;
     *    - no additional StrategyEvent is published.
     *
     * This test ensures that a submission result updates only the order
     * identified by its OrderId and does not affect other orders.
     */
    void testSubmissionResultDoesNotModifyOtherOrders()
    {
        constexpr ExchangeOrderId exchangeOrderId { 12345 };

        tests::OmsFixture fixture {};

        fixture.sendStrategyCommand(makeRequest({
            .instrument = InstrumentId { 1 },
            .strategyId = StrategyId { 1 }
        }));
        fixture.sendStrategyCommand(makeRequest({
            .instrument = InstrumentId { 2 },
            .strategyId = StrategyId { 2 }
        }));
        fixture.sendExecutionResult(makeSuccessEvent(
            OrderId { 1 },
            exchangeOrderId
        ));

        fixture.stop();

        const StrategyOrderEvent firstPendingEvent = popOrderEvent(fixture);
        const StrategyOrderEvent secondPendingEvent = popOrderEvent(fixture);
        const StrategyOrderEvent firstNewEvent = popOrderEvent(fixture);

        AssertEqual(OrderStatus::PendingNew, firstPendingEvent.status);
        AssertEqual(OrderStatus::PendingNew, secondPendingEvent.status);
        AssertEqual(OrderStatus::New, firstNewEvent.status);

        AssertEqual(firstPendingEvent.orderId, firstNewEvent.orderId);

        checkOrderStatus(fixture, firstPendingEvent.orderId, OrderStatus::New );
        checkOrderStatus(fixture, secondPendingEvent.orderId, OrderStatus::PendingNew);

        const Order* firstOrder = fixture.findOrder(firstPendingEvent.orderId);
        const Order* secondOrder = fixture.findOrder(secondPendingEvent.orderId);

        AssertNotNull(firstOrder, "Expected first Order to exist");
        AssertNotNull(secondOrder, "Expected second Order to exist");

        AssertEqual(exchangeOrderId, firstOrder->exchangeOrderId);
        AssertEqual(ExchangeOrderId {}, secondOrder->exchangeOrderId);
        AssertTrue(!fixture.hasStrategyEvent(),"Unexpected additional StrategyEvent");
    }
}