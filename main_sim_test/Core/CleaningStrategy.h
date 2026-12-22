#pragma once
#include "Room.h"
#include <cstddef>

class CleaningStrategy {
public:
    virtual ~CleaningStrategy() = default;
    virtual std::size_t selectPatch(const Room& room) const = 0;
    virtual const char* name() const noexcept = 0;
};
