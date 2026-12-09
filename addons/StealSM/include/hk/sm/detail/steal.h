#pragma once

#include "hk/types.h"

namespace hk::sm {

    namespace detail {

        ValueOrResult<Handle> stealServiceManagerFromNnSdk();

    } // namespace detail

} // namespace hk::sm
