#pragma once

#include <functional>
#include <string>
#include <vector>

namespace Lde {

using NdiSourceList = std::vector<std::string>;
using NdiCallback = std::function<void(std::vector<std::string> sourceList)>;

auto FetchNdiSourceList(const char* obsSourceUuid, NdiCallback callback) -> void;

} // namespace Lde
