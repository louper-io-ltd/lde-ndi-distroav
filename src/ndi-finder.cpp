#include "ndi-finder.h"

#include <Processing.NDI.Lib.h>
#include "plugin-main.h"

#include <chrono>
#include <mutex>
#include <string>
#include <thread>

namespace Lde {

namespace {

// -------------------------------------------------------------------------------------------------
// MARK: - Private types

struct CallbackItem final {
    std::string obsSourceUuid{};
    NdiCallback callback{};
};

// -------------------------------------------------------------------------------------------------
// MARK: - Static vars

NdiSourceList sSourceList{};
std::chrono::time_point<std::chrono::steady_clock> sLastRefreshTime{};
int sInProgressRefreshCount{};
std::vector<CallbackItem> sPendingCallbackItems{};
std::string sLastObsSourceUuidQe{};
bool sLastObsSourceCallbackUsed{};
std::mutex sMutex{};

// -------------------------------------------------------------------------------------------------
// MARK: - Private functions

auto BuildSourceList() -> NdiSourceList
{
    NDIlib_find_create_t find_desc = {0};
    find_desc.show_local_sources = true;
    find_desc.p_groups = NULL;
    NDIlib_find_instance_t ndi_find = ndiLib->find_create_v2(&find_desc);

    if (!ndi_find) {
        return {};
    }

    uint32_t n_sources = 0;
    uint32_t last_n_sources = 0;
    const NDIlib_source_t* sources = NULL;
    do {
        ndiLib->find_wait_for_sources(ndi_find, 1000);
        last_n_sources = n_sources;
        sources = ndiLib->find_get_current_sources(ndi_find, &n_sources);
    } while (n_sources > last_n_sources);

    NdiSourceList newList;
    for (uint32_t i = 0; i < n_sources; ++i) {
        newList.push_back(sources[i].p_ndi_name);
    }

    ndiLib->find_destroy(ndi_find);

    return newList;
}

auto Update_LastObsSourceCallbackUsed_Flag(const std::vector<CallbackItem>& callbackItems, const std::string& lastObsSourceUuidQe, bool oldFlag) -> bool /*newFlag*/
{
    if (oldFlag) {
        return /*newFlag*/ oldFlag;
    }
    for (auto& callbackItem : callbackItems) {
        if (callbackItem.obsSourceUuid == lastObsSourceUuidQe) {
            return /*newFlag*/ true;
        }
    }
    return /*newFlag*/ false;
}

auto IssueCallbacks(
    const std::vector<CallbackItem>& callbackItems,
    const std::string& lastObsSourceUuidQe,
    bool /*lastObsSourceCallbackUsed*/ orig_LastObsSourceCallbackUsed,
    const NdiSourceList& ndiSourceList) -> void
{
    auto working_LastObsSourceCallbackUsed = orig_LastObsSourceCallbackUsed;

    for (auto& callbackItem : callbackItems) {
        if (callbackItem.obsSourceUuid != lastObsSourceUuidQe) {
            continue;
        }

        if (working_LastObsSourceCallbackUsed) {
            break;
        }
        working_LastObsSourceCallbackUsed = true;

        callbackItem.callback(ndiSourceList);
        break;
    }
}

auto RefreshAndReportSourceList() -> void
{
    auto newList = BuildSourceList();
    //
    std::vector<CallbackItem> callbackItems{};
    std::string lastObsSourceUuidQe{};
    bool lastObsSourceCallbackUsed{};

    {
        std::lock_guard<std::mutex> lock{sMutex};

        // NOTE: This is a copy, not a move, since we use `newList` further down below.
        sSourceList = newList;

        sLastRefreshTime = std::chrono::steady_clock::now();
        sInProgressRefreshCount -= 1;

        callbackItems = std::move(sPendingCallbackItems);
        sPendingCallbackItems.clear();

        lastObsSourceUuidQe = sLastObsSourceUuidQe;
        //
        lastObsSourceCallbackUsed = sLastObsSourceCallbackUsed;
        sLastObsSourceCallbackUsed = Update_LastObsSourceCallbackUsed_Flag(callbackItems, sLastObsSourceUuidQe, sLastObsSourceCallbackUsed);
    }

    IssueCallbacks(callbackItems, lastObsSourceUuidQe, lastObsSourceCallbackUsed, newList);
}

auto ReportCurrentSourceList() -> void
{
    NdiSourceList list{};
    std::vector<CallbackItem> callbackItems{};
    std::string lastObsSourceUuidQe{};
    bool lastObsSourceCallbackUsed{};

    {
        std::lock_guard<std::mutex> lock{sMutex};
        list = sSourceList;

        callbackItems = std::move(sPendingCallbackItems);
        sPendingCallbackItems.clear();

        lastObsSourceUuidQe = sLastObsSourceUuidQe;
        //
        lastObsSourceCallbackUsed = sLastObsSourceCallbackUsed;
        sLastObsSourceCallbackUsed = Update_LastObsSourceCallbackUsed_Flag(callbackItems, sLastObsSourceUuidQe, sLastObsSourceCallbackUsed);
    }

    IssueCallbacks(callbackItems, lastObsSourceUuidQe, lastObsSourceCallbackUsed, list);
}

} // namespace

// -------------------------------------------------------------------------------------------------
// MARK: - Interface functions

auto FetchNdiSourceList(const char* /*obsSourceUuid*/ obsSourceUuidCString, NdiCallback callback) -> void
{
    std::lock_guard<std::mutex> lock{sMutex};

    std::string obsSourceUuidStdString{obsSourceUuidCString};

    sPendingCallbackItems.push_back(CallbackItem{
        /*obsSourceUuid*/ obsSourceUuidStdString,
        /*callback*/ std::move(callback)});

    if (sLastObsSourceUuidQe != obsSourceUuidStdString) {
        sLastObsSourceUuidQe = obsSourceUuidStdString;
        sLastObsSourceCallbackUsed = false;
    }

    if (sInProgressRefreshCount > 0) {
        return;
    }

    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(now - sLastRefreshTime).count();

    if (duration > 5) {
        sInProgressRefreshCount += 1;
        std::thread(RefreshAndReportSourceList).detach();
    } else {
        std::thread(ReportCurrentSourceList).detach();
    }
}

} // namespace Lde
