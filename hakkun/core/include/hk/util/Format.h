#pragma once

#include "hk/container/Span.h"
#include "hk/prim/iterator/WithIndex.h"
#include <cstdio>

namespace hk::util {

    template <size Max, bool UpperCase = false>
    Result formatBytesHex(char (&out)[Max * 2 + sizeof('\0')], Span<const u8> bytes) {
        constexpr const char* cLookup = UpperCase ? "0123456789ABCDEF" : "0123456789abcdef";

        HK_UNLESS(bytes.size() <= Max, ResultOutOfRange());

        for (auto [i, byte] : iterateWithIdx(bytes)) {
            out[i * 2] = cLookup[(byte >> 4) & bits(4)];
            out[i * 2 + 1] = cLookup[byte & bits(4)];
        }

        out[bytes.size() * 2] = '\0';

        return ResultSuccess();
    }

} // namespace hk::util
