/**============================================================================
Name        : error_code.hpp
Created on  : 25.10.2026
Author      : Andrei Tokmakov
Description : Defines common error codes shared across Trading Core modules.
============================================================================**/

#pragma once

namespace trading::common
{
    enum class ErrorCode
    {
        InvalidArgument,
        InvalidState,
        NotFound,
        Timeout,
        NetworkError,
        ParseError,
        ProtocolError,
        ResourceUnavailable,
        InternalError
    };
}
