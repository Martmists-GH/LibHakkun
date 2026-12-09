#include "hk/services/chicken/ro.h"
#include "hk/services/sm.h"
#include "hk/sf/types.h"
#include "hk/sf/utils.h"

namespace hk::chicken {

    ValueOrResult<ChickenRO> ChickenRO::initialize() {
        constexpr sf::ServiceName name = sf::ServiceName::fromString("ldr:ro");

        ChickenRO service(HK_TRY(sm::getService(name)));
        service.setInvokeVersionNew();

        sf::Request req(&service, 4);
        req.setSendPid();
        req.addCopyHandle(svc::PseudoHandle::CurrentProcess);
        HK_TRY(service.invokeRequest(move(req)));

        return move(service);
    }

    ValueOrResult<Chicken> ChickenRO::openChicken() {
        auto input = sf::packInput(u64(0)); // what?
        sf::Request req(this, 65004, &input);
        req.setSendPid();

        Handle serviceHandle = HK_TRY(invokeRequest(move(req), sf::handleExtractor()));
        sf::Service service(serviceHandle);
        service.setInvokeVersionNew();
        return Chicken(move(service));
    }

    ValueOrResult<sm::ServiceManager> Chicken::getFSServiceManager() {
        Handle serviceHandle = HK_TRY(sf::invokeSimple<Handle>(this, 19));
        return sm::ServiceManager(serviceHandle);
    }

    ValueOrResult<ChickenProcessMemory> ChickenProcessMemory::initialize(sm::ServiceManager& sm) {
        constexpr sf::ServiceName name = sf::ServiceName::fromString("ro:dmnt");

        ChickenProcessMemory service(move(HK_TRY(sm.getServiceHandle(name))));
        service.setNoPointerSize();
        return move(service);
    }

    ValueOrResult<Handle> ChickenProcessMemory::getApplicationProcessHandle(u64 applicationPid) {
        return sf::invokeSimple<Handle>(this, 0x524f0030, applicationPid);
    }

    Result ChickenProcessMemory::writeApplicationMemory(u64 applicationPid, Handle process, ptr address, Span<const u8> data) {
        auto input = sf::packInput(applicationPid, u64(address), u64(data.size()));
        sf::Request req(this, 0x524f0033, &input);
        req.addInMapAlias(data);
        req.addCopyHandle(process);

        return invokeRequest(move(req));
    }

} // namespace hk::chicken
