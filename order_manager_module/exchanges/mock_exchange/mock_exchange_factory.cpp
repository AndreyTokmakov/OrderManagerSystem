/**============================================================================
Name        : mock_exchange_factory.cpp
Created on  : 30.11.2026
Author      : Andrei Tokmakov
Description : mock_exchange_factory.cpp
============================================================================**/

#include "mock_exchange_factory.hpp"
#include "mock_order_gateway.hpp"

#include "config/config_utils.hpp"

namespace trading::exchanges::mock_exchange
{
    constexpr std::string_view ExchangeName = "mock_exchange";

    [[nodiscard]]
    std::unique_ptr<order_management::IOrderGateway>
    MockExchangeFactory::createOrderGateway(const config::Config& config) const noexcept
    {
       return std::make_unique<mock_order_gateway::MockOrderGateway>();
    }

    [[nodiscard]]
    std::unique_ptr<execution::IExecutionReportSource>
    MockExchangeFactory::createExecutionReportSource(const config::Config& config) const noexcept
    {
        return nullptr;
        /*
        const config::ExchangeConfig& exchangeConfig = findExchange(config, ExchangeName);
        return std::make_unique<BinanceExecutionReportSource>(
            cfgBinance.wsUserDataStreamEndpoint,
            cfgBinance.apiKey,
            cfgBinance.apiSecret,
            networkRuntime
        );
        */
    }
}