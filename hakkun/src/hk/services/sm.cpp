#include "hk/services/sm.h"
#include "hk/sf/types.h"

namespace hk::sm {

    HK_SINGLETON_IMPL(ServiceManager);

    ValueOrResult<sf::Service> getService(const char* inName) {
        sf::ServiceName name = HK_TRY(sf::ServiceName::fromString(inName));
        return getService(name);
    }

    ValueOrResult<sf::Service> getService(sf::ServiceName name) {
        auto* sm = ServiceManager::instance();
        if (sm == nullptr)
            sm = HK_TRY(ServiceManager::initialize());

        return sm->getServiceHandle(name);
    }

} // namespace hk::sm
