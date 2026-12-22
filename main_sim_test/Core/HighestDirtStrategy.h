#pragma once
#include "CleaningStrategy.h"

class HighestDirtStrategy final : public CleaningStrategy {
public:
    std::size_t selectPatch(const Room& room) const override;
    const char* name() const noexcept override;
};
