#include "hk/hook/detail/WriteRoUtil.h"
#include "hk/ValueOrResult.h"
#include "hk/services/chicken/ro.h"
#include "hk/services/pm.h"
#include "hk/util/Storage.h"

namespace hk::hook {

    namespace detail {

        static Handle sApplicationProcess;
        static u64 sApplicationProcessId = -1;
        static util::Storage<chicken::ChickenProcessMemory> sProcessMemoryService;

        static Result initializeProcessMemoryService() {
            chicken::ChickenRO ro = HK_TRY(chicken::ChickenRO::initialize());
            chicken::Chicken chicken = HK_TRY(ro.openChicken());
            sm::ServiceManager sm = HK_TRY(chicken.getFSServiceManager());
            chicken::ChickenProcessMemory chickenMemory = HK_TRY(chicken::ChickenProcessMemory::initialize(sm));
            pm::ProcessManagerForDebugMonitor pmDmnt = HK_TRY(pm::ProcessManagerForDebugMonitor::initialize(sm));
            u64 applicationPid = HK_TRY(pmDmnt.getApplicationProcessId());

            sApplicationProcess = HK_TRY(chickenMemory.getApplicationProcessHandle(applicationPid));
            sApplicationProcessId = applicationPid;
            sProcessMemoryService.create(move(chickenMemory));
            return ResultSuccess();
        }

        Result writeRoByChicken(ptr address, Span<const u8> data) {
            if (sApplicationProcess.value == 0)
                HK_TRY(initializeProcessMemoryService());

            return sProcessMemoryService.get()->writeApplicationMemory(sApplicationProcessId, sApplicationProcess, address, data);
        }

    } // namespace detail

} // namespace hk::hook
