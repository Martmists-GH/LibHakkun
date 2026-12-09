#pragma once

#include "hk/services/sm.h"
#include "hk/sf/sf.h"

namespace hk::chicken {

    class ChickenProcessMemory : public sf::Service {
    public:
        static ValueOrResult<ChickenProcessMemory> initialize(sm::ServiceManager& sm);

        ValueOrResult<Handle> getApplicationProcessHandle(u64 applicationPid);
        Result writeApplicationMemory(u64 applicationPid, Handle process, ptr address, Span<const u8> data);
    };

    class Chicken : public sf::Service {
        Chicken(sf::Service&& service)
            : sf::Service(forward<sf::Service>(service)) { }

    public:
        friend class ChickenRO;

        ValueOrResult<sm::ServiceManager> getFSServiceManager();
    };

    class ChickenRO : public sf::Service {
    public:
        static ValueOrResult<ChickenRO> initialize();

        ValueOrResult<Chicken> openChicken();
    };

} // namespace hk::chicken
