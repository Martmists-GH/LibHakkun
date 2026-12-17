#pragma once

#include "hk/os/Mutex.h"
#include "hk/sf/sf.h"
#include "hk/util/PoolAllocator.h"

namespace hk::sf {

    /* Manages clones of CMIF session handles for multithreaded IPC.
       Clone handles are not owned by the caller.                    */
    template <size NumSessions = 16>
    class SessionMgr {
        util::BufferPoolAllocator<Handle, 1 + NumSessions> mSessionAllocator;
        hk::os::Mutex mMutex;
        bool mOwned = true;

        Result copyObjects(sf::Service& session) {
            mSessionAllocator.freeAll();
            *mSessionAllocator.allocate() = session.handle();

            while (Handle* cloneSession = mSessionAllocator.allocate())
                *cloneSession = HK_TRY(session.cloneCurrentObject()); /* ~ cleans up in case of failure. */

            mSessionAllocator.freeAll();
            return hk::ResultSuccess();
        }

        bool isRootSession(Handle* handle) const { return handle == mSessionAllocator.data(); }

        SessionMgr() = default;
        NON_COPYABLE(SessionMgr);

    public:
        SessionMgr(SessionMgr&& old)
            : mSessionAllocator(old.mSessionAllocator) { old.mOwned = false; }
        ~SessionMgr() {
            if (!mOwned)
                return;

            mSessionAllocator.freeAll();
            *mSessionAllocator.allocate() = 0; /* Don't close root handle. */
            while (Handle* session = mSessionAllocator.allocate()) {
                if (*session == 0)
                    continue;
                sf::Service service(*session);

                /* ~Service frees resources. */
            }
        }

        static ValueOrResult<SessionMgr> create(sf::Service& session) {
            SessionMgr sessionMgr;
            HK_TRY(sessionMgr.copyObjects(session));

            return move(sessionMgr);
        }

        ValueOrResult<Tuple<int /* idx */, Handle>> allocateSession() {
            auto lock = mMutex.lockScoped();

            int idx = mSessionAllocator.allocateIdx();
            HK_UNLESS(idx != -1, ResultOutOfResource());
            Handle session = mSessionAllocator.data()[idx];

            return Tuple<int, Handle>(idx, session);
        }

        void freeSession(int idx) {
            auto lock = mMutex.lockScoped();

            mSessionAllocator.freeIdx(idx);
        }

        template <LambdaType L>
        ValueOrResult<typename util::FunctionTraits<L>::ReturnType> withHandle(L func) {
            auto [idx, handle] = HK_TRY(allocateSession());
            defer { freeSession(idx); };

            return func(handle);
        }
    };

} // namespace hk::sf
