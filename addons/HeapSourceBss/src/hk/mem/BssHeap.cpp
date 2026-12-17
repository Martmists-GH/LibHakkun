#include "hk/mem/BssHeap.h"

namespace hk::mem {

    constexpr size cHeapSize = HAKKUN_BSS_HEAP_SIZE;

    ExpHeap sMainHeap;

#ifndef HAKKUN_MAIN_HEAP_USER_ARENA
    __attribute__((aligned(cPageSize))) static u8 sMainHeapMem[cHeapSize] { 0 };

    void initializeMainHeap() {
        sMainHeap.initialize(sMainHeapMem, cHeapSize,
            (ExpHeapCreateOption_ThreadSafe * HAKKUN_BSS_HEAP_THREAD_SAFE) | (ExpHeapCreateOption_ZeroClear * HAKKUN_BSS_HEAP_ZEROCLEAR) | (ExpHeapCreateOption_DebugFill * HAKKUN_BSS_HEAP_DEBUGFILL));
    }
#endif

} // namespace hk::mem
