#include "hk/prim/traits/Function.h"
#include "hk/services/socket/result.h"
#include "hk/services/socket/service.h"
#include "hk/sf/SessionMgr.h"
#include "hk/util/Storage.h"

namespace hk::socket {

    HK_SINGLETON_IMPL(Socket);

    static util::Storage<sf::SessionMgr<>> sSessionMgr;

    Result initialize(const ServiceConfig& config, const Span<u8> socketBuffer, BsdPermission permission) {
        HK_ON_RESULT_FAIL_SETUP();

        HK_UNLESS(Socket::instance() == nullptr && !sSessionMgr.isAlive(), ResultAlreadyInitialized());

        const sf::ServiceName name = permission == BsdPermission_User ? sf::ServiceName::fromString("bsd:u") : sf::ServiceName::fromString("bsd:s");
        Socket* instance = HK_TRY(Socket::initialize(config, socketBuffer, name));
        HK_ON_RESULT_FAIL { Socket::deleteInstance(); };
        sSessionMgr.create(HK_TRY(sf::SessionMgr<>::create(*instance)));

        return ResultSuccess();
    }

    Result finalize() {
        HK_UNLESS(Socket::instance() != nullptr && sSessionMgr.isAlive(), ResultNotInitialized());

        sSessionMgr.destroy();
        Socket::deleteInstance();

        return ResultSuccess();
    }

    template <LambdaType L>
    static ValueOrResult<typename util::FunctionTraits<L>::ReturnType> withService(L func) {
        HK_UNLESS(sSessionMgr.isAlive(), ResultNotInitialized());
        Socket& rootSocket = *HK_TRY(Socket::instance());

        auto& mgr = *sSessionMgr.get();
        return mgr.withHandle([&](Handle cloneSession) {
            Socket socket = Socket::initializeForClone(cloneSession, rootSocket, rootSocket.getMonitorSession());

            return func(socket);
        });
    }

#define HK_SOCKET_CALL_CHECK_ERRNO(CALL, ...)                         \
    return withService([&](Socket& socket) -> ValueOrResult<s32> {    \
        Socket::Ret result = HK_TRY(CALL __VA_OPT__(, ) __VA_ARGS__); \
        if (result.a < 0)                                             \
            HK_TRY(ResultMapBsdErrno(result.b));                      \
        return result.a;                                              \
    })

    // clang-format off
    ValueOrResult<s32> socket(AddressFamily domain, Type type, Protocol protocol)     { HK_SOCKET_CALL_CHECK_ERRNO(socket.socket(domain, type, protocol)); }
    ValueOrResult<s32> poll(Span<PollFd> fds, s32 timeout)                            { HK_SOCKET_CALL_CHECK_ERRNO(socket.poll(fds, timeout)); }
    ValueOrResult<s32> recv(s32 fd, Span<u8> buffer, s32 flags)                       { HK_SOCKET_CALL_CHECK_ERRNO(socket.recv(fd, buffer, flags)); }
    ValueOrResult<s32> send(s32 fd, Span<const u8> data, s32 flags)                   { HK_SOCKET_CALL_CHECK_ERRNO(socket.send(fd, data, flags)); }
    // clang-format on

    ValueOrResult<Tuple<s32, SocketAddrIpv4>> accept(s32 fd) {
        return withService([&](Socket& socket) -> ValueOrResult<Tuple<s32, SocketAddrIpv4>> {
            Tuple<s32, s32, SocketAddrIpv4> result = HK_TRY(socket.accept(fd));
            if (result.a < 0)
                HK_TRY(ResultMapBsdErrno(result.b));
            return Tuple<s32, SocketAddrIpv4>(result.a, result.c);
        });
    }

    // clang-format off
    ValueOrResult<s32> bind(s32 fd, const SocketAddr& address)                        { HK_SOCKET_CALL_CHECK_ERRNO(socket.bind(fd, address)); }
    ValueOrResult<s32> connect(s32 fd, const SocketAddr& address)                     { HK_SOCKET_CALL_CHECK_ERRNO(socket.connect(fd, address)); }
    ValueOrResult<s32> bind(s32 fd, const SocketAddrIpv4& address)                    { HK_SOCKET_CALL_CHECK_ERRNO(socket.bind(fd, address)); }
    ValueOrResult<s32> connect(s32 fd, const SocketAddrIpv4& address)                 { HK_SOCKET_CALL_CHECK_ERRNO(socket.connect(fd, address)); }
    ValueOrResult<s32> getPeerName(s32 fd, SocketAddr* destAddress)                   { HK_SOCKET_CALL_CHECK_ERRNO(socket.getPeerName(fd, destAddress)); }
    ValueOrResult<s32> getSockName(s32 fd, SocketAddr* destAddress)                   { HK_SOCKET_CALL_CHECK_ERRNO(socket.getSockName(fd, destAddress)); }
    ValueOrResult<s32> getSockOpt(s32 fd, s32 level, s32 optName, Span<u8> destOpt)   { HK_SOCKET_CALL_CHECK_ERRNO(socket.getSockOpt(fd, level, optName, destOpt)); }
    ValueOrResult<s32> listen(s32 fd, s32 backlog)                                    { HK_SOCKET_CALL_CHECK_ERRNO(socket.listen(fd, backlog)); }
    ValueOrResult<s32> fcntl(s32 fd, s32 cmd, s32 flags)                              { HK_SOCKET_CALL_CHECK_ERRNO(socket.fcntl(fd, cmd, flags)); }
    ValueOrResult<s32> setSockOpt(s32 fd, s32 level, s32 optName, Span<const u8> opt) { HK_SOCKET_CALL_CHECK_ERRNO(socket.setSockOpt(fd, level, optName, opt)); }
    ValueOrResult<s32> shutdown(s32 fd, s32 how)                                      { HK_SOCKET_CALL_CHECK_ERRNO(socket.shutdown(fd, how)); }
    ValueOrResult<s32> shutdownAllSockets(s32 how)                                    { HK_SOCKET_CALL_CHECK_ERRNO(socket.shutdownAllSockets(how)); }
    ValueOrResult<s32> write(s32 fd, Span<const u8> data)                             { HK_SOCKET_CALL_CHECK_ERRNO(socket.write(fd, data)); }
    ValueOrResult<s32> read(s32 fd, Span<u8> buffer)                                  { HK_SOCKET_CALL_CHECK_ERRNO(socket.read(fd, buffer)); }
    ValueOrResult<s32> close(s32 fd)                                                  { HK_SOCKET_CALL_CHECK_ERRNO(socket.close(fd)); }
    ValueOrResult<s32> duplicateSocket(s32 fd)                                        { HK_SOCKET_CALL_CHECK_ERRNO(socket.duplicateSocket(fd)); }
    // clang-format on

} // namespace hk::socket
