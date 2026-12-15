#include "hk/os/Thread.h"

namespace hk::os::detail {

    hk_noreturn void ThreadImpl::threadEntry() {
        auto* tls = svc::getTLS();
        new (tls) svc::ThreadLocalRegion;

        tls->nnsdkThread = this;

        mThreadEntry(mThreadFuncArg);

        /* Copy stuff from this in case the thread dies in the destructor. */
        const Handle threadHandle = this->handle;
        const ptr stackMap = mStackMap, stack = mStack;
        const size stackSize = mStackSize;
        const ptr threadFuncArg = mThreadFuncArg;

        const svc::ThreadFunc threadDtor = mThreadDestructor;
        if (threadDtor != nullptr)
            threadDtor(threadFuncArg);

        if (threadHandle != 0)
            svc::CloseHandle(threadHandle);
        if (stackMap != 0)
            svc::UnmapMemory(stackMap, stack, stackSize);
        /* Hopefully we don't touch the stack anymore! */
        svc::ExitThread();
    }

    ThreadImpl::ThreadImpl(svc::ThreadFunc entry, svc::ThreadFunc dtor, ptr arg, ptr stack, size stackSize, s32 priority, s32 coreId)
        : mStack(stack)
        , mStackSize(stackSize)
        , mThreadEntry(entry)
        , mThreadDestructor(dtor)
        , mThreadFuncArg(ptr(arg)) {
        HK_ABORT_UNLESS(isAlignedPage(stack), "Stack must be aligned to page size (0x%zx)", cPageSize);
        HK_ABORT_UNLESS(isAlignedPage(stackSize), "Stack size must be aligned to page size (0x%zx)", cPageSize);

        mStackMap = hook::findStack(mStackSize);
        HK_ABORT_UNLESS_R(svc::MapMemory(mStackMap, stack, mStackSize));

        this->handle = HK_UNWRAP(svc::CreateThread(threadEntry, ptr(this), mStackMap + mStackSize, priority, coreId));
    }

    ThreadImpl::~ThreadImpl() { }

} // namespace hk::os::detail
