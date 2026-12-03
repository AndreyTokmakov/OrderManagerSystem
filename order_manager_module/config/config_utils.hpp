/**============================================================================
Name        : config_utils.hpp
Created on  : 30.08.2026
Author      : Andrei Tokmakov
Description : config_utils.hpp
============================================================================**/

#pragma once

#include "config.hpp"
#include <string_view>

namespace trading::config
{
    [[nodiscard]]
    const ExchangeConfig& findExchange(const Config& config,
                                       std::string_view name);

    [[nodiscard]]
    Config loadConfig(const std::filesystem::path& configPath);
}
