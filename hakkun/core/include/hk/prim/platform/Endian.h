#pragma once

namespace hk {

    enum class Endian {
#if defined(_LIBCPP_STD_VER) and _LIBCPP_STD_VER >= 20
        Little = 0xDEAD,
        Big = 0xFACE,
        Native =
#if defined(_LIBCPP_LITTLE_ENDIAN)
            Little
#elif defined(_LIBCPP_BIG_ENDIAN)
            Big
#else
#error
#endif
#else
        Little = __ORDER_LITTLE_ENDIAN__,
        Big = __ORDER_BIG_ENDIAN__,
        Native = __BYTE_ORDER__
#endif
    };

} // namespace hk
