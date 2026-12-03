/**============================================================================
Name        : network_runtime.hpp
Created on  : 17.11.2026
Author      : Andrei Tokmakov
Description : network_runtime.hpp
============================================================================**/

#pragma once

#include <thread>
#include <vector>

namespace trading::networking
{
    class NetworkRuntime
    {
    public:
        explicit NetworkRuntime(std::size_t threadCount = 1);

        ~NetworkRuntime();

        NetworkRuntime(const NetworkRuntime&) = delete;
        NetworkRuntime& operator=(const NetworkRuntime&) = delete;

        NetworkRuntime(NetworkRuntime&&) = delete;
        NetworkRuntime& operator=(NetworkRuntime&&) = delete;

    };
}
