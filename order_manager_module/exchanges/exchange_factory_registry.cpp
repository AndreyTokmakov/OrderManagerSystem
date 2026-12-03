/**============================================================================
Name        : exchange_factory_registry.cpp
Created on  : 31.08.2026
Author      : Andrei Tokmakov
Description : exchange_factory_registry.cpp
============================================================================**/

#include "exchange_type.hpp"
#include "exchange_factory_registry.hpp"

#include "mock_exchange/mock_exchange_factory.hpp"
#include <stdexcept>

namespace trading::exchanges
{
    [[nodiscard]]
    static constexpr std::string_view toString(const ExchangeType exchangeType) noexcept
    {
        switch (exchangeType)
        {
            case ExchangeType::Binance:
                return "Binance";
            case ExchangeType::Mock:
                return "MockExchange";
        }
        return "Unknown";
    }

    std::unique_ptr<IExchangeFactory>
    ExchangeFactoryRegistry::createFactory(const ExchangeType exchangeType, networking::NetworkRuntime& networkRuntime)
    {
        if (ExchangeType::Mock == exchangeType)
            return std::make_unique<mock_exchange::MockExchangeFactory>(networkRuntime);

        throw std::invalid_argument {
            "Unsupported exchange: " + std::string { toString(exchangeType) }
        };
    }
}