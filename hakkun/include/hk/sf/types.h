#pragma once

#include "hk/ValueOrResult.h"
#include "hk/container/Span.h"

namespace hk::sf {

    struct ServiceName {
        char name[8] { '\0' };

        constexpr operator Span<const char>() const { return Span(name, 8); }
        static constexpr ValueOrResult<ServiceName> fromString(const char* name) {
            const size nameLen = __builtin_strlen(name);
            HK_UNLESS(nameLen <= 8, ResultInvalidArgument());

            ServiceName out;
            util::copy(out.name, name, nameLen);

            return out;
        }
    };

} // namespace hk::sf
