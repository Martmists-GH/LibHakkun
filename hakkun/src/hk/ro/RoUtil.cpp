#include "hk/ro/RoUtil.h"
#include "hk/Result.h"
#include "hk/diag/diag.h"
#include "hk/init/module.h"
#include "hk/util/Format.h"
#include "rtld/RoModuleList.h"

namespace nn::ro::detail {

    RoModuleList* g_pAutoLoadList = nullptr;

} // namespace nn::ro::detail

using namespace nn::ro::detail;

namespace hk::ro {

    static RoModule sModules[cMaxModuleNum] { };
    static size sNumModules = 0;
    static int sSelfModuleIdx = -1;

    void RoUtil::initModuleList() {
        sNumModules = 0;

        for (nn::ro::detail::RoModule* rtldModule : *nn::ro::detail::g_pAutoLoadList) {
            sModules[sNumModules++].mModule = rtldModule;
        }

        diag::logLine("hk::ro: %zu modules collected from g_pAutoLoadList:", sNumModules);

        util::insertionSort(sModules, sNumModules, [](const RoModule& a, const RoModule& b) {
            if (a.getNnModule() == nullptr || a.getNnModule()->m_Base == 0 || b.getNnModule() == nullptr || b.getNnModule()->m_Base == 0)
                HK_ABORT_UNLESS_R(ResultRtldModuleInvalid());
            return a.getNnModule()->m_Base < b.getNnModule()->m_Base;
        });

        for (int i = 0; i < sNumModules; i++) {
            auto& module = sModules[i];
            auto* nnModule = module.getNnModule();

            if (nnModule == &init::hkRtldModule)
                sSelfModuleIdx = i;

            Result rc = ResultSuccess();
            if (nnModule == nullptr || nnModule->m_Base == 0)
                rc = MAKE_RESULT(ResultRtldModuleInvalid());
            HK_ABORT_UNLESS_R(rc);

            HK_ABORT_UNLESS_R(module.findRanges());
            module.findBuildId();

            {
                const auto& range = module.range();
                const auto& text = module.text();
                const auto& rodata = module.rodata();
                const auto& data = module.data();

                diag::logLine("Module[%d]:", i);
                diag::logLine("\tName:     %s", module.getModuleName());
                if (module.getBuildId().data() != nullptr) {
                    char buildIdBuffer[ro::cBuildIdMaxSize * 2 + sizeof('\0')];
                    if (util::formatBytesHex<ro::cBuildIdMaxSize>(buildIdBuffer, module.getBuildId()).succeeded())
                        diag::logLine("\tBuildId:  %s", buildIdBuffer);
                } else {
                    diag::logLine("\tBuildId:  NotFound");
                }
                diag::logLine("\tRange:    0x%zx-0x%zx", range.start(), range.end() - 1);
                diag::logLine("\tText:     0x%zx-0x%zx", text.start(), text.end() - 1);
                diag::logLine("\tRodata:   0x%zx-0x%zx", rodata.start(), rodata.end() - 1);
                diag::logLine("\tData/Bss: 0x%zx-0x%zx", data.start(), data.end() - 1);
                diag::logLine("\tnn::ro::detail::RoModule*: %p", nnModule);
            }
        }

        HK_ASSERT(sSelfModuleIdx != -1);

        /* Try mapping with handle from Mesosphère at first. */
        HK_DUMP(svc::getProcessHandleMesosphere().map([](Handle curProcess) {
            return mapModulesRw(curProcess);
        }));
    }

    Result RoUtil::mapModulesRw(Handle curProcess) {
        for (int i = 0; i < sNumModules; i++) {
            auto& module = sModules[i];
            HK_TRY(module.mapRw(curProcess));
        }

        return ResultSuccess();
    }

    hk_alwaysinline size getNumModules() { return sNumModules; }

    hk_alwaysinline RoModule* getModuleByIndex(int idx) {
        if (idx >= sNumModules)
            return nullptr;
        return &sModules[idx];
    }

    hk_alwaysinline Span<RoModule> getModuleList() { return Span(sModules, sNumModules); }

    hk_alwaysinline RoModule* getSelfModule() { return getModuleByIndex(sSelfModuleIdx); }
    hk_alwaysinline RoModule* getMainModule() { return getModuleByIndex(HK_HOMEBREW_TYPE == HK_HOMEBREW_HBLOADER ? 0 : 1); }
#if HK_HOMEBREW_TYPE != HK_HOMEBREW_HBLOADER
    hk_alwaysinline RoModule* getRtldModule() { return getModuleByIndex(0); }
#if !defined(TARGET_IS_STATIC)
    hk_alwaysinline RoModule* getSdkModule() { return getModuleByIndex(sNumModules - 1); }
#endif
#endif

    RoModule* getModuleContaining(ptr addr) {
        for (int i = 0; i < sNumModules; i++) {
            auto* module = &sModules[i];
            if (addr >= module->range().start() && addr <= module->range().end())
                return module;
        }
        return nullptr;
    }

    ptr lookupSymbol(const char* symbol) {
        for (int i = 0; i < sNumModules; i++) {
            auto* module = sModules[i].getNnModule();
            const Elf_Sym* sym = module->GetSymbolByName(symbol);
            if (sym) {
                ptr value = module->m_Base + sym->st_value;
                return value;
            }
        }
        return 0;
    }

    ptr lookupSymbol(uint64_t bucketHash, uint32_t djb2Hash, uint32_t murmurHash) {
        for (int i = 0; i < sNumModules; i++) {
            auto* module = sModules[i].getNnModule();
            const Elf_Sym* sym = module->GetSymbolByHashes(bucketHash, djb2Hash, murmurHash);
            if (sym) {
                ptr value = module->m_Base + sym->st_value;
                return value;
            }
        }
        return 0;
    }

} // namespace hk::ro
