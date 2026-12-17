#include "hk/sf/sf.h"
#include "hk/Result.h"
#include "hk/sf/utils.h"
#include <limits>

namespace hk::sf {

    Result Service::convertToDomain() {
        mObject = HK_TRY(invokeControl(Request(this, 0), inlineDataExtractor<u32>()));

        return ResultSuccess();
    }

    ValueOrResult<Handle> Service::cloneCurrentObject() {
        Request req = Request(nullptr, this, 2);
        return invokeControl(forward<Request>(req), moveHandleExtractor());
    }

    u16 Service::queryPointerSize() {
        if (mInvokeVersion == true or mNoPointerSize)
            return 0;

        if (mPointerBufferSize != std::numeric_limits<u16>::max())
            return mPointerBufferSize;
        Request req = Request(nullptr, this, 3);
        return mPointerBufferSize = HK_UNWRAP(invokeControl(forward<Request>(req), inlineDataExtractor<u16>()));
    }

    Result Service::release() {
        if (mObject.has_value()) {
            auto request = sf::Request(this, 0);
            request.setDomainClose();
            return invokeRequest(move(request));
        }

        auto request = sf::Request(this, 0);
        return invoke(cmif::MessageTag::Release, move(request));
    }

} // namespace hk::sf
