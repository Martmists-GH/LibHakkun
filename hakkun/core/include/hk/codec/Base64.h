#pragma once

#include "hk/Result.h"
#include "hk/container/StringView.h"

namespace hk {

    struct Base64 {
        static constexpr size calcMaxStringSize(size dataSize) { return (dataSize * 4) / 3 + 4; }

        static constexpr Result encode(MutableStringView out, Span<const u8> data) {
            HK_UNLESS(calcMaxStringSize(data.size()) + sizeof('\0') <= out.capacity(), ResultOutOfRange());

            size left = data.size();

            while (left >= 3) {
                const size at = data.size() - left;

                out.append(cTable[data[at + 0] >> 2]);
                out.append(cTable[((data[at + 0] << 4) & 0b111100) | (data[at + 1] >> 4)]);
                out.append(cTable[((data[at + 1] << 2) & 0b111100) | (data[at + 2] >> 6)]);
                out.append(cTable[data[at + 2] & 0b111111]);

                left -= 3;
            }

            if (left > 0) {
                const size at = data.size() - left;

                out.append(cTable[data[at + 0] >> 2]);

                u8 oval = (data[at + 0] << 4) & 0b110000;
                if (left > 1)
                    oval |= data[at + 1] >> 4;

                out.append(cTable[oval]);
                out.append(left < 2 ? '=' : cTable[(data[at + 1] << 2) & 0b111100]);
                out.append('=');
            }

            return ResultSuccess();
        }

        static constexpr char cTable[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    };

} // namespace hk
