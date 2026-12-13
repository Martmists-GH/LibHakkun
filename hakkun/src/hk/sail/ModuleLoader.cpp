#ifndef HK_DISABLE_SAIL

#include "hk/ro/RoUtil.h"
#include "hk/sail/detail.h"

namespace hk::sail::detail {

    struct VersionEntry {
        u8 data[ro::cBuildIdMaxSize];
        char name[8];
    };

    static Tuple<ro::RoModule*, const VersionEntry*, int> findModuleMatchFromVersionList(Span<ro::RoModule> modules, const u32* versionList) {
        const u32 numVersions = versionList[0];

        const Span<const VersionEntry> versions(cast<const VersionEntry*>(versionList + 1), numVersions);

        int foundVersionIdx = -1;
        ro::RoModule* foundModule = modules.find([&](const ro::RoModule& module) -> bool {
            Span<const u8> buildId = module.getBuildId();
            if (buildId.data() == nullptr)
                return false;

            const VersionEntry* found = versions.find([&](const VersionEntry& version) -> bool {
                return __builtin_memcmp(version.data, buildId.data(), buildId.size()) == 0;
            });

            if (found != nullptr) {
                foundVersionIdx = found - versions.data();
                return true;
            }
            return false;
        });

        return { foundModule, foundVersionIdx == -1 ? nullptr : &versions.at(foundVersionIdx), foundVersionIdx };
    }

    void ModuleLoader::loadModules() {
        diag::logLine("hk::sail: identifying modules");

        for (int targetIndex = 0; targetIndex < gNumModules; targetIndex++) {
            const ptr versionListOffset = gVersions[targetIndex * 2];
            const ptr mod0NameOffsetOrVersionIndex = gVersions[targetIndex * 2 + 1];

            const bool findTargetByIndex = mod0NameOffsetOrVersionIndex & bit(16);
            const char* targetModuleNameQuery = not findTargetByIndex && mod0NameOffsetOrVersionIndex != 0
                ? cast<const char*>(ptr(gVersions) + mod0NameOffsetOrVersionIndex)
                : nullptr;

            Span<ro::RoModule> qualifiedModules = ro::getModuleList();

            if (findTargetByIndex) {
                const int targetModuleIndex = mod0NameOffsetOrVersionIndex & bits(4);
                gModules[targetIndex] = ro::getModuleByIndex(targetModuleIndex);
            } else if (targetModuleNameQuery != nullptr) {
                gModules[targetIndex] = qualifiedModules.find([targetModuleNameQuery](const ro::RoModule& module) -> bool {
                    const char* moduleName = module.getModuleName();
                    if (moduleName == nullptr)
                        return false;
                    return strstr(moduleName, targetModuleNameQuery) != 0;
                });
            }

            if (gModules[targetIndex] != nullptr)
                qualifiedModules = Span(gModules[targetIndex], 1);

            defer {
                if (gModules[targetIndex] == nullptr) {
                    if (targetModuleNameQuery != nullptr)
                        diag::logLine("hk::sail: Module[%s]: NotFound", targetModuleNameQuery);
                    else
                        diag::logLine("hk::sail: Module[%d]: NotFound", targetIndex);
                }
            };

            if (versionListOffset == 0) {
                if (targetModuleNameQuery != nullptr)
                    diag::logLine("hk::sail: Module[%s] Version: Skipped", targetModuleNameQuery);
                else
                    diag::logLine("hk::sail: Module[%d] Version: Skipped", targetIndex);
                continue;
            }

            const u32* versionList = cast<const u32*>(ptr(gVersions) + versionListOffset);
            auto [foundModuleByVersion, foundVersion, foundVersionIdx] = findModuleMatchFromVersionList(qualifiedModules, versionList);
            if (foundModuleByVersion != nullptr) {
                /* (foundVersion != nullptr) */

                constexpr size cNameSize = sizeof(VersionEntry::name);
                __builtin_memcpy(foundModuleByVersion->mVersionName, foundVersion->name, cNameSize);
                foundModuleByVersion->mVersionName[cNameSize] = '\0';

                foundModuleByVersion->mVersionIndex = foundVersionIdx;
                foundModuleByVersion->mVersionNameHash = util::hashMurmur(foundModuleByVersion->mVersionName);
                gModules[targetIndex] = foundModuleByVersion;
            }

            if (targetModuleNameQuery != nullptr) {
                if (foundModuleByVersion != nullptr)
                    diag::logLine("hk::sail: Module[%s] Version: %s (idx: %d)", targetModuleNameQuery, foundModuleByVersion->getVersionName(), foundModuleByVersion->getVersionIndex());
                else
                    diag::logLine("hk::sail: Module[%s] Version: NotFound", targetModuleNameQuery);
            } else {
                if (foundModuleByVersion != nullptr)
                    diag::logLine("hk::sail: Module[%d] Version: %s (idx: %d)", targetIndex, foundModuleByVersion->getVersionName(), foundModuleByVersion->getVersionIndex());
                else
                    diag::logLine("hk::sail: Module[%d] Version: NotFound", targetIndex);
            }
        }
    }

} // namespace hk::sail::detail

#endif
