#include "hk/sm/detail/steal.h"
#include "hk/util/Context.h"

namespace hk::sm::detail {

    ValueOrResult<Handle> stealServiceManagerFromNnSdk() {
        struct SdkServiceObject {
            u8 _0[0xC];
            Handle handle;
        };

        const ptr serviceObjectGlobal = util::lookupSymbol<"$nn_sm_SmServiceObject">(false);
        const ptr serviceHandleGlobal = util::lookupSymbol<"$nn_sm_SmServiceHandle">(false);

        if (serviceObjectGlobal) {
            HK_UNLESS(HK_TRY(svc::QueryMemory(serviceObjectGlobal)).a.permission & svc::MemoryPermission_Read, ResultInvalidAddress());

            const SdkServiceObject* object = *cast<const SdkServiceObject**>(serviceObjectGlobal);

            return HK_TRY(object)->handle;
        }

        if (serviceHandleGlobal) {
            HK_UNLESS(HK_TRY(svc::QueryMemory(serviceHandleGlobal)).a.permission & svc::MemoryPermission_Read, ResultInvalidAddress());

            return *cast<const Handle*>(serviceHandleGlobal);
        }

        HK_THROW(ResultNotFound());
    }

} // namespace hk::sm::detail
