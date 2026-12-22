#pragma once
#include "CleaningRobot.h"
#include "CleaningStrategy.h"
#include <memory>
#include <vector>

class CleaningSystem {
public:
    enum class State { Standby, Moving, Cleaning, Paused, Complete, LowBattery };

    CleaningSystem();
    void selectRoom(int index);
    void start();
    void pauseResume();
    void stop();
    void resetCurrentRoom();
    void recharge();
    void tick(double deltaSeconds);

    const std::vector<Room>& rooms() const noexcept;
    const Room& currentRoom() const noexcept;
    int currentRoomIndex() const noexcept;
    const CleaningRobot& robot() const noexcept;
    double battery() const noexcept;
    int cleanedPercent() const noexcept;
    int cleaningSteps() const noexcept;
    int completedRooms() const noexcept;
    int remainingDirt() const noexcept;
    State state() const noexcept;
    const char* stateText() const noexcept;
    const char* strategyName() const noexcept;
    int targetPatchIndex() const noexcept;

private:
    std::vector<Room> rooms_;
    CleaningRobot robot_;
    std::unique_ptr<CleaningStrategy> strategy_;
    int currentRoomIndex_ = 0;
    int targetPatchIndex_ = -1;
    int cleaningSteps_ = 0;
    int completedRooms_ = 0;
    double cleanAccumulator_ = 0.0;
    State state_ = State::Standby;
};
