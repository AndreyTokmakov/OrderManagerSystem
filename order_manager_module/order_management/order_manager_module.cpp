/**============================================================================
Name        : order_manager_module.cpp
Created on  : 25.08.2026
Author      : Andrei Tokmakov
Description : Sends orders to the exchange on the execution thread.
============================================================================**/


#include <iostream>
#include "order_manager_module.hpp"
#include "logging/logger_factory.hpp"

namespace trading::order_management
{
    using LoggerFactory = logging::LoggerFactory;

    OrderManagerModule::OrderManagerModule(const config::Config& config,
                                           common::Queue<execution::ExecutionWorkItem>& executionQueue,
                                           common::Queue<recording::RecordingEvent>& recordingQueue,
                                           const exchanges::IExchangeFactory& exchangeFactory) noexcept:
        positionManager{},
        riskManager {},
        executionQueue {
            executionQueue
        },
        recordingQueue {
            recordingQueue
        },
        orderGateway {
            exchangeFactory.createOrderGateway(config)
        },
        orderManager {
            riskManager, positionManager, *orderGateway
        },
        logger { LoggerFactory::getLogger() }
    {
        /** **/
    }

    void OrderManagerModule::run()
    {
        execution::ExecutionWorkItem workItem;
        while (executionQueue.waitPop(workItem))
        {
            std::visit([this](const auto& item) {
                process(item);
            },workItem);
        }
    }

    void OrderManagerModule::process(const OrderRequest& request)
    {
        metrics.increment<metrics::MetricType::OrderRequests>();
        recordingQueue.push(request);

        const OrderCreationResult result = orderManager.createOrder(request);
        if (!result.has_value()) {
            // TODO: Handle order creation errors: logging / metrics / risk event.
        }

        metrics.increment<metrics::MetricType::OrdersSubmitted>();
    }

    void OrderManagerModule::process(const OrderCancelRequest& cancelRequest)
    {
        metrics.increment<metrics::MetricType::OrdersCancelled>();
        // recordingQueue.push(cancelRequest);

        const OrderCancelResult result = orderManager.cancelOrder(cancelRequest);
        if (!result.has_value()) {
            // TODO: Handle order creation errors: logging / metrics / risk event.
        }

        // INFO: Use right metric
        // metrics.increment<metrics::MetricType::OrdersSubmitted>();
    }

    void OrderManagerModule::process(const execution::ExecutionReport& report)
    {
        metrics.increment<metrics::MetricType::ExecutionReports>();
        recordingQueue.push(report);

        [[maybe_unused]]
        const bool processed = orderManager.applyExecution(report);
        if (!processed) {
            metrics.increment<metrics::MetricType::ExecutionErrors>();
            // TODO: Handle unknown orders or invalid execution reports.
        }
    }
}