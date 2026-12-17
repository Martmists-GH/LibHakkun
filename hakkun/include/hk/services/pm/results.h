#pragma once

#include "hk/Result.h"

namespace hk::sm {

    HK_RESULT_MODULE(15)
    HK_DEFINE_RESULT_RANGE(ProcessManager, 0, 5)

    HK_DEFINE_RESULT(ProcessNotFound, 1)
    HK_DEFINE_RESULT(NotTerminated, 3)
    HK_DEFINE_RESULT(ApplicationRunning, 5)

} // namespace hk::sm
