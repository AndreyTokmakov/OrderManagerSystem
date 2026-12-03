/**============================================================================
Name        : Base64.h
Created on  : 24.03.2024
Author      : Andrei Tokmakov
Description : Base64.h
============================================================================**/

#pragma once

#include <string>

namespace Base64
{
    std::string base64Encode(const std::string &str);
    std::string base64Encode2(const std::string &str);
};

