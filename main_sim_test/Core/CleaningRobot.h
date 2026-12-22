#pragma once
#include "Robot.h"

class CleaningRobot final : public Robot {
public:
    CleaningRobot();
    int clean(Room& room, std::size_t patchIndex, int amount) override;
    std::string status() const override;
    void recharge() noexcept override;
};
