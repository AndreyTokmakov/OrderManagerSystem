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

#include "tests/tests.hpp"


namespace trading::exchanges
{
    struct IExchangeFactory;
}

namespace
{
    void runTests()
    {
        testInvalidInstrument();
        testInvalidQuantity();
        testInvalidLimitPrice();
        testNegativeQuantity();
        testNegativeLimitPrice();
        testValidMarketOrder();
        testInvalidOrderType();
        testInvalidTimeInForce();
        testOrderIdNotConsumedOnValidationFailure();

        testValidOrderCreation();
        testOrderIdIncrement();
        testMultipleOrdersCreation();
        testOrderCreationEventPublished();
        testCreateOrderCommandPublished();
        testCreatedOrderHasZeroFilledQuantity();
        testCreatedOrderHasNoExchangeOrderId();
        testCreatedOrderIsOpen();
        testOrderCreationDoesNotModifyPosition();

        /*
        testMaxOrderQuantityExceeded();
        testMaxOrderQuantityAccepted();
        testMaxPositionQuantityExceeded();
        testMaxPositionQuantityAccepted();
        */

        testMaxNotionalExceeded();
        // testMaxNotionalAccepted();
        //testRiskLimitsFromConfig();
        //testRiskRejectionEventPublished();
        //testRiskRejectionDoesNotCreateOrder();
        //testRiskRejectionDoesNotPublishExecutionCommand();
        //testOrderIdNotConsumedOnRiskRejection();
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





