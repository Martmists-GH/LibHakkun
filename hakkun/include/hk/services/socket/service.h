#pragma once

#include "hk/Result.h"
#include "hk/ValueOrResult.h"
#include "hk/container/Span.h"
#include "hk/services/sm.h"
#include "hk/services/socket/address.h"
#include "hk/services/socket/config.h"
#include "hk/services/socket/poll.h"
#include "hk/sf/sf.h"
#include "hk/sf/utils.h"
#include "hk/svc/api.h"
#include "hk/svc/types.h"
#include "hk/types.h"
#include "hk/util/Singleton.h"
#include "hk/util/TemplateString.h"
#include "hk/util/Tuple.h"
#include <type_traits>
#include <utility>

namespace hk::socket {

    enum BsdPermission : u8 {
        BsdPermission_User,
        BsdPermission_System,
    };

    /* WIP easy. */

    Result initialize(const ServiceConfig& config, const Span<u8> socketBuffer, BsdPermission permission = BsdPermission_User);
    Result finalize();

    ValueOrResult<s32> socket(AddressFamily domain, Type type, Protocol protocol);
    ValueOrResult<s32> poll(Span<PollFd> fds, s32 timeout);
    ValueOrResult<s32> recv(s32 fd, Span<u8> buffer, s32 flags);
    ValueOrResult<s32> send(s32 fd, Span<const u8> data, s32 flags);
    ValueOrResult<Tuple<s32, SocketAddrIpv4>> accept(s32 fd);
    ValueOrResult<s32> bind(s32 fd, const SocketAddr& address);
    ValueOrResult<s32> connect(s32 fd, const SocketAddr& address);
    ValueOrResult<s32> bind(s32 fd, const SocketAddrIpv4& address);
    ValueOrResult<s32> connect(s32 fd, const SocketAddrIpv4& address);
    ValueOrResult<s32> getPeerName(s32 fd, SocketAddr* destAddress);
    ValueOrResult<s32> getSockName(s32 fd, SocketAddr* destAddress);
    ValueOrResult<s32> getSockOpt(s32 fd, s32 level, s32 optName, Span<u8> destOpt);
    ValueOrResult<s32> listen(s32 fd, s32 backlog);
    ValueOrResult<s32> fcntl(s32 fd, s32 cmd, s32 flags);
    ValueOrResult<s32> setSockOpt(s32 fd, s32 level, s32 optName, Span<const u8> opt);
    ValueOrResult<s32> shutdown(s32 fd, s32 how);
    ValueOrResult<s32> shutdownAllSockets(s32 how);
    ValueOrResult<s32> write(s32 fd, Span<const u8> data);
    ValueOrResult<s32> read(s32 fd, Span<u8> buffer);
    ValueOrResult<s32> close(s32 fd);
    ValueOrResult<s32> duplicateSocket(s32 fd);

    class Socket : sf::Service {
        sf::Service mMonitorService;
        HK_SINGLETON(Socket);

        Socket(sf::Service&& service, sf::Service&& monitor)
            : sf::Service(forward<sf::Service>(service))
            , mMonitorService(forward<sf::Service>(monitor)) { }

    public:
        static ValueOrResult<Socket*> initialize(const ServiceConfig& config, const Span<u8> socketBuffer, sf::ServiceName name = sf::ServiceName::fromString("bsd:u")) {
            sf::Service mainService = HK_TRY(sm::getService(name));
            sf::Service monitorService = HK_TRY(sm::getService(name));
            createInstance(move(mainService), move(monitorService));
            HK_TRY(instance()->registerClient(config, socketBuffer));
            HK_TRY(instance()->startMonitoring());
            return instance();
        }

        static Socket initializeForClone(Handle serviceSession, Socket& rootSession, Handle monitorSession) {
            return Socket(sf::Service::fromHandle(serviceSession, rootSession.queryPointerSize()), sf::Service::fromHandle(monitorSession));
        }

        Result startMonitoring() {
            auto input = u64(0);
            auto request = sf::Request(&mMonitorService, 1, &input);
            request.setSendPid();
            return mMonitorService.invokeRequest(move(request));
        }

        Result registerClient(const ServiceConfig& config, const Span<u8> socketBuffer) {
            Handle handle;
            HK_TRY(svc::CreateTransferMemory(&handle, ptr(socketBuffer.data()), socketBuffer.size_bytes(), svc::MemoryPermission_None));
            auto input = sf::packInput(config, u64(0), u64(socketBuffer.size_bytes()));
            auto request = sf::Request(this, 0, &input);
            request.addCopyHandle(handle);
            request.setSendPid();
            return invokeRequest(move(request));
        }

        Handle getMonitorSession() const { return mMonitorService.handle(); }
        using Service::queryPointerSize;

        // A tuple of return value and errno.
        using Ret = Tuple<s32, s32>;

    private:
        template <s32 Id, typename A>
            requires(std::is_convertible<A*, SocketAddr*>::value)
        ValueOrResult<Ret> inFdInAddress(s32 fd, const A& address) {
            auto request = sf::Request(this, Id, &fd);

            request.addInAutoselect(&address, sizeof(A));
            return invokeRequest(move(request), sf::inlineDataExtractor<Ret>());
        }

        template <s32 Id, typename A>
            requires(std::is_convertible<A*, SocketAddr*>::value)
        ValueOrResult<Ret> inFdOutAddress(s32 fd, A* address) {
            auto input = sf::packInput(fd, sizeof(A));
            auto request = sf::Request(this, Id, &input);

            request.addOutAutoselect(address, sizeof(A));
            return invokeRequest(move(request), sf::inlineDataExtractor<Ret>());
        }

    public:
        ValueOrResult<Ret> socket(AddressFamily domain, Type type, Protocol protocol) {
            auto input = sf::packInput(u32(domain), u32(type), u32(protocol));
            return invokeRequest(sf::Request(this, 2, &input), sf::inlineDataExtractor<Ret>());
        }

        ValueOrResult<Ret> poll(Span<PollFd> fds, s32 timeout) {
            auto input = sf::packInput(u32(fds.size()), timeout);
            static_assert(sizeof(input) == 8);

            auto request = sf::Request(this, 6, &input);
            request.addInAutoselect<PollFd>(fds);
            request.addOutAutoselect<PollFd>(fds);
            return invokeRequest(move(request), sf::inlineDataExtractor<Ret>());
        }

        ValueOrResult<Ret> recv(s32 fd, Span<u8> buffer, s32 flags) {
            auto input = sf::packInput(fd, flags);
            auto request = sf::Request(this, 8, &input);

            request.addOutAutoselect(buffer);
            return invokeRequest(move(request), sf::inlineDataExtractor<Ret>());
        }

        template <typename A, typename T>
            requires(std::is_convertible<A*, SocketAddr*>::value)
        ValueOrResult<Ret> recvFrom(s32 fd, Span<u8> buffer, s32 flags, const A& address) {
            auto input = sf::packInput(fd, flags);
            auto request = sf::Request(this, 9, &input);

            request.addOutAutoselect(buffer);
            request.addOutAutoselect(&address, sizeof(A));
            return invokeRequest(move(request), sf::inlineDataExtractor<Ret>());
        }

        template <typename T>
        ValueOrResult<Ret> send(s32 fd, Span<const T> data, s32 flags) {
            auto input = sf::packInput(fd, flags);
            auto request = sf::Request(this, 10, &input);

            request.addInAutoselect(data);

            return invokeRequest(move(request), sf::inlineDataExtractor<Ret>());
        }

        template <typename A, typename T>
            requires(std::is_convertible<A*, SocketAddr*>::value)
        ValueOrResult<Ret> sendTo(s32 fd, Span<const T> data, s32 flags, const A& address) {
            auto input = sf::packInput(fd, flags);
            auto request = sf::Request(this, 11, &input);
            request.addInAutoselect(data);
            request.addInAutoselect(&address, sizeof(SocketAddrIpv4));
            return invokeRequest(move(request), sf::inlineDataExtractor<Ret>());
        }

        ValueOrResult<Tuple<s32, s32, SocketAddrIpv4>> accept(s32 fd) {
            SocketAddrIpv4 outAddr;
            auto request = sf::Request(this, 12, &fd);

            request.addOutAutoselect(&outAddr, sizeof(outAddr));

            auto [outFd, errno, _addrlen] = HK_TRY(invokeRequest(move(request), sf::inlineDataExtractor<Tuple<s32, s32, u32>>()));
            return Tuple<s32, s32, SocketAddrIpv4>(outFd, errno, outAddr);
        }

        template <typename A>
            requires(std::is_convertible<A*, SocketAddr*>::value)
        ValueOrResult<Ret> bind(s32 fd, const A& address) {
            return inFdInAddress<13>(fd, address);
        }

        template <typename A>
            requires(std::is_convertible<A*, SocketAddr*>::value)
        ValueOrResult<Ret> connect(s32 fd, const A& address) {
            return inFdInAddress<14>(fd, address);
        }

        template <typename A>
            requires(std::is_convertible<A*, SocketAddr*>::value)
        ValueOrResult<Ret> getPeerName(s32 fd, A* address) {
            return inFdOutAddress<15>(fd, address);
        }

        template <typename A>
            requires(std::is_convertible<A*, SocketAddr*>::value)
        ValueOrResult<Ret> getSockName(s32 fd, A* address) {
            return inFdOutAddress<16>(fd, address);
        }

        ValueOrResult<Ret> getSockOpt(s32 fd, s32 level, s32 optName, Span<u8> opt) {
            auto input = sf::packInput(fd, level, optName);
            auto request = sf::Request(this, 17, &input);

            request.addOutAutoselect(opt);
            return invokeRequest(move(request), sf::inlineDataExtractor<Ret>());
        }

        ValueOrResult<Ret> listen(s32 fd, s32 backlog) {
            auto input = sf::packInput(fd, backlog);

            return invokeRequest(sf::Request(this, 18, &input), sf::inlineDataExtractor<Ret>());
        }

        ValueOrResult<Ret> fcntl(s32 fd, s32 cmd, s32 flags) {
            auto input = sf::packInput(fd, cmd, flags);

            return sf::invokeSimple<Ret>(this, 20, fd, cmd, flags);
        }

        ValueOrResult<Ret> setSockOpt(s32 fd, s32 level, s32 optName, Span<const u8> opt) {
            auto input = sf::packInput(fd, level, optName);
            auto request = sf::Request(this, 21, &input);

            request.addInAutoselect(opt);

            return invokeRequest(move(request), sf::inlineDataExtractor<Ret>());
        }

        template <typename T>
        hk_alwaysinline inline ValueOrResult<Ret> setSockOpt(s32 fd, s32 level, s32 optName, const T& opt) {
            return setSockOpt(fd, level, optName, Span<const u8>(&opt, sizeof(T)));
        }

        ValueOrResult<Ret> shutdown(s32 fd, s32 how) {
            return sf::invokeSimple<Ret>(this, 22, fd, how);
        }

        ValueOrResult<Ret> shutdownAllSockets(s32 how) {
            return sf::invokeSimple<Ret>(this, 23, how);
        }

        ValueOrResult<Ret> write(s32 fd, Span<const u8> data) {
            auto request = sf::Request(this, 24, &fd);

            request.addInAutoselect(data);

            return invokeRequest(move(request), sf::inlineDataExtractor<Ret>());
        }

        ValueOrResult<Ret> read(s32 fd, Span<u8> buffer) {
            auto request = sf::Request(this, 25, &fd);

            request.addOutAutoselect(buffer);

            return invokeRequest(move(request), sf::inlineDataExtractor<Ret>());
        }

        ValueOrResult<Ret> close(s32 fd) {
            return sf::invokeSimple<Ret>(this, 26, fd);
        }

        ValueOrResult<Ret> duplicateSocket(s32 fd) {
            return sf::invokeSimple<Ret>(this, 27, fd);
        }

        // Ret recvMMsg(s32 fd, Span<u8> buffer, u32 n, s32 flags, /* timespec */);

        friend Result socket::initialize(const ServiceConfig& config, const Span<u8> socketBuffer, BsdPermission permission);
    };

} // namespace hk::socket
