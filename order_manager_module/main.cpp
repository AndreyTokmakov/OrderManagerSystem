/**============================================================================
Name        : main.cpp
Created on  : 
Author      : Andrei Tokmakov
Description : C++ Experiments
============================================================================**/

#include <iostream>
#include <print>
#include <string_view>
#include <cassert>
#include <memory>
#include <chrono>

#include "common/common.hpp"
#include "exchanges/exchange_factory_registry.hpp"
#include "logging/logger_factory.hpp"
#include "order_management/order_management_system.hpp"
#include "network/network_runtime.hpp"
#include "recording/recording_event.hpp"
#include "execution/model/execution_event.hpp"

#include "tests/oms/tests.hpp"


namespace trading::exchanges
{
    struct IExchangeFactory;
}

namespace
{
    using namespace oms;

    void runTests()
    {
#if 0
        order_validation::testInvalidInstrument();
        order_validation::testInvalidQuantity();
        order_validation::testInvalidLimitPrice();
        order_validation::testNegativeQuantity();
        order_validation::testNegativeLimitPrice();
        order_validation::testValidMarketOrder();
        order_validation::testInvalidOrderType();
        order_validation::testInvalidTimeInForce();
        order_validation::testOrderIdNotConsumedOnValidationFailure();
#endif

#if 0
        order_creation::testValidOrderCreation();
        order_creation::testOrderIdIncrement();
        order_creation::testMultipleOrdersCreation();
        order_creation::testOrderCreationEventPublished();
        order_creation::testCreateOrderCommandPublished();
        order_creation::testCreatedOrderHasZeroFilledQuantity();
        order_creation::testCreatedOrderHasNoExchangeOrderId();
        order_creation::testCreatedOrderIsOpen();
        order_creation::testOrderCreationDoesNotModifyPosition();
#endif

#if 0
        risk_management::testMaxOrderQuantityExceeded();
        risk_management::testMaxOrderQuantityAccepted();
        risk_management::testMaxPositionQuantityExceeded();
        risk_management::testMaxPositionQuantityAccepted();
        risk_management::testMaxNotionalExceeded();
        risk_management::testMaxNotionalAccepted();
        risk_management::testRiskLimitsFromConfig();
        risk_management::testRiskRejectionEventPublished();
        risk_management::testRiskRejectionDoesNotCreateOrder();
        risk_management::testRiskRejectionDoesNotPublishExecutionCommand();
        risk_management::testOrderIdNotConsumedOnRiskRejection();
#endif

#if 0
        order_submission::testOrderSubmissionSuccess();
        order_submission::testOrderSubmissionRejected();
        order_submission::testOrderSubmissionExchangeOrderId();
        order_submission::testOrderSubmissionEventPublished();
        order_submission::testSubmissionErrorHandling();
        order_submission::testUnknownOrderSubmission();
        order_submission::testDuplicateSubmissionResult();
        order_submission::testSubmissionClientOrderIdMismatch();
        order_submission::testDuplicateSubmissionConflictingExchangeOrderId();
        order_submission::testSubmissionResultDoesNotModifyOtherOrders();
#endif

#if 0
        execution_reports::testExecutionReportNew();
        execution_reports::testPartialFill();
        execution_reports::testFullFill();
        execution_reports::testMultiplePartialFills();
        execution_reports::testPartialFillThenFullFill();
        execution_reports::testExecutionReportUnknownOrder();
        execution_reports::testDuplicateExecutionReport();
        /// execution_reports::testOutOfOrderExecutionReports();
        /// execution_reports::testTradeCorrection();
        /// execution_reports::testTradeCancel();
        execution_reports::testExecutionReportSetsExchangeOrderId();
        execution_reports::testExecutionReportStatusConsistency();
#endif

#if 0
        order_lifecycle::testCancelFilledOrder();
        order_lifecycle::testCancelPartiallyFilledOrder();
        order_lifecycle::testCancelStrategyOwnership();
        order_lifecycle::testCancelUnknownOrder();
        order_lifecycle::testCancelAlreadyCanceledOrder();
        order_lifecycle::testCancelPendingNewOrder();
        order_lifecycle::testPendingNewToNew();
        order_lifecycle::testPendingNewToRejected();
        order_lifecycle::testNewToPartiallyFilled();
        order_lifecycle::testPartiallyFilledToFilled();
        order_lifecycle::testNewToPendingCancel();
        order_lifecycle::testPendingCancelToCanceled();
        order_lifecycle::testPendingCancelToNew();
        order_lifecycle::testNewToPendingReplace();
        order_lifecycle::testPendingReplaceToNew();
        order_lifecycle::testPendingReplaceRejected();
        order_lifecycle::testTerminalStateImmutability();
        order_lifecycle::testLateExecutionReportAfterCancel();
#endif

        order_modification::TestReplaceOrderPrice();
        order_modification::TestReplaceOrderQuantity();
        order_modification::TestReplaceOrderPriceAndQuantity();
        order_modification::TestReplacePartiallyFilledOrder();
        order_modification::TestReplaceOrderRejected();
        order_modification::TestReplacePartiallyFilledOrderRejected();
        order_modification::TestReplaceOrderMultipleTimes();
        order_modification::TestReplaceUnknownOrder();
        order_modification::TestReplaceOrderWithoutChanges();
        order_modification::TestReplacePendingNewOrder();
        order_modification::TestReplacePendingCancelOrder();
        order_modification::TestReplaceCanceledOrder();
        order_modification::TestReplaceFilledOrder();
        order_modification::TestReplaceOrderStrategyOwnership();
        order_modification::TestReplaceOrderWithInvalidPrice();
        order_modification::TestReplaceOrderWithInvalidQuantity();
        order_modification::TestReplaceQuantityBelowFilledQuantity();
        order_modification::TestReplaceResponseWithMismatchedOrderId();
    }
}


namespace
{
    using namespace std::chrono;
    using namespace std::chrono_literals;

    using trading::order_management::OrderRequest;
    using trading::execution::ExecutionReport;

    constexpr std::string_view formatMSeconds { "%d-%02d-%02d %02d:%02d:%02d.%06ld" };

    [[maybe_unused]]
    [[nodiscard]]
    std::string getCurrentTime(const time_point<system_clock>& timestamp = system_clock::now())
    {
        const time_t time { system_clock::to_time_t(timestamp) };
        std::tm tm {};
        ::localtime_r(&time, &tm);

        std::string buffer(64, '\0');
        const int32_t size = std::sprintf(buffer.data(), formatMSeconds.data(),
                                          tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec,
                                          duration_cast<microseconds>(timestamp - time_point_cast<seconds>(timestamp)).count()
        );
        buffer.resize(size);
        buffer.shrink_to_fit();
        return buffer;
    }

    trading::config::Config getTestConfig()
    {
        return trading::config::Config {};
    }


    #define LOG  std::osyncstream { std::cout } << getCurrentTime() << " "
    #define ERR  std::osyncstream { std::cerr } << getCurrentTime() << " "


    constexpr trading::InstrumentId Instrument { 42 };

    constexpr trading::Price OrderPrice { 6'500'000'000'000 };
    constexpr trading::Quantity OrderQuantity { 100'000'000 };

    constexpr trading::OrderId ClientOrderId { 1 };
    constexpr trading::ExchangeOrderId ExchangeOrderId { 12345 };

    [[maybe_unused]] [[nodiscard]]
    OrderRequest createBuyOrderRequest()
    {
        return OrderRequest {
            .instrument = Instrument,
            .side = trading::Side::Buy,
            .type = trading::OrderType::Limit,
            .price = OrderPrice,
            .quantity = OrderQuantity
        };
    }

    [[maybe_unused]] [[nodiscard]]
    ExecutionReport createTradeReport()
    {
        return ExecutionReport {
            .clientOrderId = ClientOrderId,
            .exchangeOrderId = ExchangeOrderId,
            .instrument = Instrument,
            .side = trading::Side::Buy,
            .execType = trading::ExecType::Trade,
            .status = trading::OrderStatus::Filled,
            .lastPrice = OrderPrice,
            .lastQuantity = OrderQuantity,
            .cumulativeQuantity = OrderQuantity
        };
    }
}



int main([[maybe_unused]] const int argc,
         [[maybe_unused]] char** argv)
{

#if 0

    using namespace trading::logging;
    using namespace trading::exchanges;
    using namespace trading::recording;
    using namespace trading::config;
    using namespace trading::order_management;
    using trading::order_management::StrategyOrderCommand;
    using trading::execution::ExecutionResult;
    using trading::execution::ExecutionCommand;
    using trading::strategy::StrategyEvent;
    using trading::common::CVQueue;

    const std::vector<std::string_view> parameters(argv + 1, argv + argc);
    using ExchangeFactoryRegistry = ExchangeFactoryRegistry;

    trading::networking::NetworkRuntime networkRuntime;
    const std::shared_ptr<ILogger> logger  = LoggerFactory::createLogger(LoggingConfiguration{});

    const Config config { getTestConfig() };
    const std::unique_ptr<IExchangeFactory> exchangeFactory {
        ExchangeFactoryRegistry::createFactory(ExchangeType::Mock, networkRuntime)
    };

    CVQueue<StrategyOrderCommand> strategyOrderCmdQueue;
    CVQueue<ExecutionResult> executionResultQueue;
    CVQueue<ExecutionCommand> executionCommandQueue;
    CVQueue<StrategyEvent> strategyEventsQueue;

    trading::order_management::OrderManagementSystem orderManagementSystem {
        config,
        strategyOrderCmdQueue,
        executionResultQueue,
        executionCommandQueue,
        strategyEventsQueue
    };


    orderManagementSystem.start();


    // Завершение
    orderManagementSystem.stop();

    /*
    executionQueue.push(createBuyOrderRequest());
    executionQueue.push(createBuyOrderRequest());
    executionQueue.push(createBuyOrderRequest());
    */

    while (true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
#endif


    runTests();

    return EXIT_SUCCESS;
}





