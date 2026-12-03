/**============================================================================
Name        : mock_order_gateway.cpp
Created on  : 30.11.2026
Author      : Andrei Tokmakov
Description : mock_order_gateway.cpp
============================================================================**/

#include "mock_order_gateway.hpp"


namespace trading::exchanges::mock_order_gateway
{
    MockOrderGateway::MockOrderGateway() : worker { &MockOrderGateway::run, this }
    {
    }

    MockOrderGateway::~MockOrderGateway()
    {
        {
            std::lock_guard lock { mutex };
            stopping = true;
        }

        condition.notify_one();

        if (worker.joinable())
        {
            worker.join();
        }
    }

    OrderResponse MockOrderGateway::submit(const Order& order)
    {
        std::lock_guard lock { mutex };

        if (order.instrument == 0)
        {
            return std::unexpected(OrderGatewayError {
                .code = ErrorCode::InvalidRequest,
                .message = "Invalid instrument ID"
            });
        }

        const ExchangeOrderId exchangeOrderId = nextExchangeOrderId++;

        Order storedOrder = order;
        storedOrder.exchangeOrderId = exchangeOrderId;
        storedOrder.status = OrderStatus::New;

        orders.emplace(exchangeOrderId, storedOrder);

        return OrderSubmissionResult {
            .clientOrderId = order.clientOrderId,
            .exchangeOrderId = exchangeOrderId,
            .status = OrderStatus::New
        };
    }

    CancelResponse MockOrderGateway::cancelOrder(const ExchangeOrderId exchangeOrderId)
    {
        std::lock_guard lock { mutex };

        const auto iter = orders.find(exchangeOrderId);
        if (iter == orders.end()) {
            return std::unexpected(OrderGatewayError {
                .code = ErrorCode::InvalidRequest,
                .message = "Order not found"
            });
        }

        Order& order = iter->second;
        if (order.status == OrderStatus::Canceled || order.status == OrderStatus::Filled)
        {
            return std::unexpected(OrderGatewayError {
                .code = ErrorCode::InvalidRequest,
                .message = "Order cannot be canceled"
            });
        }

        order.status = OrderStatus::Canceled;

        return OrderCancellationResult {
            .exchangeOrderId = exchangeOrderId,
            .status = OrderStatus::Canceled
        };
    }

    ReplaceResponse MockOrderGateway::replaceOrder(const Order& replacement)
    {
        std::lock_guard lock { mutex };

        const auto iter = orders.find(replacement.exchangeOrderId);

        if (iter == orders.end()) {
            return std::unexpected(OrderGatewayError {
                .code = ErrorCode::InvalidRequest,
                .message = "Order not found"
            });
        }

        Order& order = iter->second;

        if (order.status != OrderStatus::New && order.status != OrderStatus::PartiallyFilled) {
            return std::unexpected(OrderGatewayError {
                .code = ErrorCode::InvalidRequest,
                .message = "Order cannot be replaced"
            });
        }

        if (!replacement.quantity.isPositive() || replacement.quantity < order.filledQuantity) {
            return std::unexpected(OrderGatewayError {
                .code = ErrorCode::InvalidRequest,
                .message = "Invalid replacement quantity"
            });
        }

        if (replacement.type == OrderType::Limit && !replacement.price.isPositive()) {
            return std::unexpected(OrderGatewayError {
                .code = ErrorCode::InvalidRequest,
                .message = "Invalid replacement price"
            });
        }

        order.price = replacement.price;
        order.quantity = replacement.quantity;

        return OrderReplacementResult {
            .clientOrderId = order.clientOrderId,
            .exchangeOrderId = order.exchangeOrderId,
            .price = order.price,
            .quantity = order.quantity,
            .status = order.status
        };
    }

    void MockOrderGateway::send(const Order& order)
    {
        (void)submit(order);
    }

    void MockOrderGateway::cancel(const ExchangeOrderId exchangeOrderId)
    {
        (void)cancelOrder(exchangeOrderId);
    }

    void MockOrderGateway::sendAsync(const Order& order, OrderHandler handler)
    {
        enqueue([this, order, handler = std::move(handler)]() mutable {
            OrderResponse response = submit(order);
            if (handler) {
                handler(std::move(response));
            }
        });
    }

    void MockOrderGateway::cancelAsync(const ExchangeOrderId exchangeOrderId, CancelHandler handler)
    {
        enqueue([this, exchangeOrderId, handler = std::move(handler)]() mutable {
            CancelResponse response = cancelOrder(exchangeOrderId);
            if (handler) {
                handler(std::move(response));
            }
        });
    }

    void MockOrderGateway::replaceAsync(const Order& order, ReplaceHandler handler)
    {
        enqueue([this, order, handler = std::move(handler)]() mutable
        {
            ReplaceResponse response = replaceOrder(order);
            if (handler) {
                handler(std::move(response));
            }
        });
    }

    std::optional<Order> MockOrderGateway::getOrder(const ExchangeOrderId exchangeOrderId) const
    {
        std::lock_guard lock { mutex };

        const auto iter = orders.find(exchangeOrderId);
        if (iter == orders.end()) {
            return std::nullopt;
        }

        return iter->second;
    }

    std::size_t MockOrderGateway::getOrderCount() const
    {
        std::lock_guard lock { mutex };
        return orders.size();
    }

    void MockOrderGateway::enqueue(Task task)
    {
        {
            std::lock_guard lock { mutex };
            if (stopping) {
                return;
            }
            tasks.push(std::move(task));
        }

        condition.notify_one();
    }

    void MockOrderGateway::run()
    {
        while (true)
        {
            Task task;
            {
                std::unique_lock lock { mutex };
                condition.wait(lock, [this] {
                    return stopping || !tasks.empty();
                });
                if (stopping && tasks.empty()) {
                    return;
                }

                task = std::move(tasks.front());
                tasks.pop();
            }

            std::this_thread::sleep_for(ExecutionDelay);

            try {
                task();
            } catch (...) {
                // Prevent an exception from terminating the worker thread.
            }
        }
    }
}

