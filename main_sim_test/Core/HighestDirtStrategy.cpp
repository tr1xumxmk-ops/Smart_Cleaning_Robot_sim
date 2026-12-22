#include "HighestDirtStrategy.h"
#include <limits>

std::size_t HighestDirtStrategy::selectPatch(const Room& room) const {
    std::size_t bestIndex = std::numeric_limits<std::size_t>::max();
    int highest = 0;
    const auto& patches = room.patches();
    for (std::size_t i = 0; i < patches.size(); ++i) {
        if (patches[i].level > highest) {
            highest = patches[i].level;
            bestIndex = i;
        }
    }
    return bestIndex;
}

const char* HighestDirtStrategy::name() const noexcept { return "Highest dirt first (Greedy)"; }
