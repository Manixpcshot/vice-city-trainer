#pragma once

#include <string>
#include <vector>

namespace storySaves {
struct Entry {
    std::wstring id;
    std::string slot;
    std::string progress;
    std::string title;
};

const std::vector<Entry>& entries();
bool browse(bool persian);
bool queue(const Entry& entry);
const char* poll();
const char* lastResult();
}
