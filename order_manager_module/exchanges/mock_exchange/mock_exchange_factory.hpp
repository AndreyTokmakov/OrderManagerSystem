/**============================================================================
Name        : mock_exchange_factory.hpp
Created on  : 30.11.2026
Author      : Andrei Tokmakov
Description : mock_exchange_factory.hpp
============================================================================**/

#pragma once

#include <memory>
#include "config/config.hpp"
#include "exchanges/exchange_factory.hpp"
#include "network/network_runtime.hpp"
#include "order_management/interfaces/order_gateway.hpp"

namespace trading::exchanges::mock_exchange
{
    struct MockExchangeFactory final : IExchangeFactory
    {
        explicit MockExchangeFactory(networking::NetworkRuntime &network_runtime):
            networkRuntime { network_runtime }
        {
        }

        [[nodiscard]]
        std::unique_ptr<order_management::IOrderGateway>
        createOrderGateway(const config::Config& config) const noexcept override;

        [[nodiscard]]
        std::unique_ptr<execution::IExecutionReportSource>
        createExecutionReportSource(const config::Config& config) const noexcept override;

    private:

        networking::NetworkRuntime& networkRuntime;
    };
}
