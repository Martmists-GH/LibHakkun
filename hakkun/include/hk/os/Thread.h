#pragma once

#include "hk/hook/MapUtil.h"
#include "hk/svc/api.h"
#include "hk/svc/types.h"
#include "hk/types.h"
#include "hk/util/Allocator.h"
#include <cstdlib>

namespace hk::os {

    namespace detail {

        class ThreadImpl : protected svc::ThreadType {
        protected:
            ptr mStack = 0;
            ptr mStackMap = 0;
            size mStackSize = 0;
            svc::ThreadFunc mThreadEntry = nullptr;
            svc::ThreadFunc mThreadDestructor = nullptr;
            ptr mThreadFuncArg = 0;

            template <typename Arg>
            using ThreadFunc = void (*)(Arg*);

            static hk_noreturn void threadEntry(ptr thread) { cast<ThreadImpl*>(thread)->threadEntry(); }
            hk_noreturn void threadEntry();
            static constexpr size cDefaultStackSize = cPageSize;

            NON_COPYABLE(ThreadImpl);
            NON_MOVABLE(ThreadImpl);

            ThreadImpl(svc::ThreadFunc entry, svc::ThreadFunc dtor, ptr arg, ptr stack = 0, size stackSize = cDefaultStackSize, s32 priority = 44, s32 coreId = -2);
            ~ThreadImpl();

        public:
            Result start() {
                return svc::StartThread(this->handle);
            }

            void setName(const char* name) {
                strncpy(this->threadName, name, util::min(sizeof(this->threadName), strlen(name)));
            }

            Result join(s64 timeout = -1) const {
                return svc::WaitSynchronization(&this->handle, 1, timeout);
            }
        };

    } // namespace detail

    template <util::AllocatorType Allocator = util::DefaultAllocator>
    class ThreadWithAllocator : public detail::ThreadImpl {
        ptr mOwnedStack;

    public:
        template <typename Arg>
        ThreadWithAllocator(ThreadFunc<Arg> entry, ThreadFunc<Arg> dtor, Arg* arg, ptr stack = 0, size stackSize = cDefaultStackSize, s32 priority = 44, s32 coreId = -2)
            : ThreadImpl(
                  cast<svc::ThreadFunc>(entry),
                  cast<svc::ThreadFunc>(dtor),
                  ptr(arg),
                  stack == 0 ? mOwnedStack = ptr(Allocator::allocate(stackSize, cPageSize)) : stack,
                  stackSize) { }

        ~ThreadWithAllocator() {
            if (mOwnedStack != 0)
                Allocator::free(cast<void*>(mOwnedStack));
        }
    };

    using Thread = ThreadWithAllocator<>;

} // namespace hk::os
