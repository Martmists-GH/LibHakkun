#pragma once

#include "hk/Result.h"
#include "hk/container/Span.h"

namespace hk::hook {

    namespace detail {

        Result writeRoByChicken(ptr address, Span<const u8> data);

    } // namespace detail

} // namespace hk::hook
