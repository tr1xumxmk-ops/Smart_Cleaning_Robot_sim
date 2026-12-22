#include "CleaningRobot.h"

CleaningRobot::CleaningRobot() : Robot("NOVA R1") {}

int CleaningRobot::clean(Room& room, std::size_t patchIndex, int amount) {
    if (battery() <= 0.0) return -1;
    const int left = room.cleanPatch(patchIndex, amount);
    if (left >= 0) consumeBattery(0.22);
    return left;
}

std::string CleaningRobot::status() const {
    if (battery() <= 0.0) return "BATTERY EMPTY";
    if (battery() < 15.0) return "LOW BATTERY";
    return "OPERATIONAL";
}

void CleaningRobot::recharge() noexcept { setBattery(100.0); }
