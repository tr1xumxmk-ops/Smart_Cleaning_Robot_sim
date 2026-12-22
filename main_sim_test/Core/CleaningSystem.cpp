#include "CleaningSystem.h"
#include "HighestDirtStrategy.h"
#include <algorithm>
#include <cmath>
#include <limits>

CleaningSystem::CleaningSystem()
    : rooms_(makeDefaultRooms()), strategy_(std::make_unique<HighestDirtStrategy>()) {}

void CleaningSystem::selectRoom(int index) {
    if (index < 0 || index >= static_cast<int>(rooms_.size())) return;
    currentRoomIndex_ = index;
    targetPatchIndex_ = -1;
    cleanAccumulator_ = 0.0;
    cleaningSteps_ = 0;
    robot_.moveTowards(6.0, 0.7, 100.0, 10.0);
    state_ = rooms_[static_cast<std::size_t>(index)].isClean() ? State::Complete : State::Standby;
}

void CleaningSystem::start() {
    if (robot_.battery() <= 0.5) { state_ = State::LowBattery; return; }
    if (currentRoom().isClean()) { state_ = State::Complete; return; }
    if (state_ == State::Paused) state_ = targetPatchIndex_ >= 0 ? State::Moving : State::Standby;
    else state_ = State::Moving;
}

void CleaningSystem::pauseResume() {
    if (state_ == State::Paused) start();
    else if (state_ == State::Moving || state_ == State::Cleaning) state_ = State::Paused;
}

void CleaningSystem::stop() { state_ = State::Standby; targetPatchIndex_ = -1; }

void CleaningSystem::resetCurrentRoom() {
    rooms_[static_cast<std::size_t>(currentRoomIndex_)].reset();
    targetPatchIndex_ = -1;
    cleaningSteps_ = 0;
    cleanAccumulator_ = 0.0;
    robot_.recharge();
    robot_.moveTowards(6.0, 0.7, 100.0, 10.0);
    state_ = State::Standby;
}

void CleaningSystem::recharge() {
    robot_.recharge();
    if (state_ == State::LowBattery) state_ = State::Standby;
}

void CleaningSystem::tick(double deltaSeconds) {
    if (state_ != State::Moving && state_ != State::Cleaning) return;
    deltaSeconds = std::clamp(deltaSeconds, 0.0, 0.1);
    if (robot_.battery() <= 0.0) { state_ = State::LowBattery; return; }

    Room& room = rooms_[static_cast<std::size_t>(currentRoomIndex_)];
    if (targetPatchIndex_ < 0 || room.patches()[static_cast<std::size_t>(targetPatchIndex_)].level <= 0) {
        const std::size_t next = strategy_->selectPatch(room);
        if (next == std::numeric_limits<std::size_t>::max()) {
            state_ = State::Complete;
            targetPatchIndex_ = -1;
            ++completedRooms_;
            return;
        }
        targetPatchIndex_ = static_cast<int>(next);
        state_ = State::Moving;
    }

    const DirtPatch& target = room.patches()[static_cast<std::size_t>(targetPatchIndex_)];
    const double beforeX = robot_.x();
    const double beforeY = robot_.y();
    robot_.moveTowards(target.x, target.y, 2.9, deltaSeconds);
    const double dx = target.x - robot_.x();
    const double dy = target.y - robot_.y();
    const double distance = std::sqrt(dx * dx + dy * dy);
    if (distance <= 0.24) {
        state_ = State::Cleaning;
        cleanAccumulator_ += deltaSeconds;
        if (cleanAccumulator_ >= 0.32) {
            cleanAccumulator_ = 0.0;
            robot_.clean(room, static_cast<std::size_t>(targetPatchIndex_), 12);
            ++cleaningSteps_;
            if (room.patches()[static_cast<std::size_t>(targetPatchIndex_)].level <= 0)
                targetPatchIndex_ = -1;
        }
    } else {
        state_ = State::Moving;
    }

    (void)beforeX;
    (void)beforeY;
    if (robot_.battery() <= 0.5) state_ = State::LowBattery;
}

const std::vector<Room>& CleaningSystem::rooms() const noexcept { return rooms_; }
const Room& CleaningSystem::currentRoom() const noexcept { return rooms_[static_cast<std::size_t>(currentRoomIndex_)]; }
int CleaningSystem::currentRoomIndex() const noexcept { return currentRoomIndex_; }
const CleaningRobot& CleaningSystem::robot() const noexcept { return robot_; }
double CleaningSystem::battery() const noexcept { return robot_.battery(); }
int CleaningSystem::cleanedPercent() const noexcept { return currentRoom().cleanedPercent(); }
int CleaningSystem::cleaningSteps() const noexcept { return cleaningSteps_; }
int CleaningSystem::completedRooms() const noexcept {
    int count = 0; for (const auto& room : rooms_) if (room.isClean()) ++count; return count;
}
int CleaningSystem::remainingDirt() const noexcept { return currentRoom().totalDirt(); }
CleaningSystem::State CleaningSystem::state() const noexcept { return state_; }
const char* CleaningSystem::strategyName() const noexcept { return strategy_->name(); }
int CleaningSystem::targetPatchIndex() const noexcept { return targetPatchIndex_; }

const char* CleaningSystem::stateText() const noexcept {
    switch (state_) {
        case State::Standby: return "STANDBY";
        case State::Moving: return "NAVIGATING";
        case State::Cleaning: return "CLEANING";
        case State::Paused: return "PAUSED";
        case State::Complete: return "ROOM COMPLETE";
        case State::LowBattery: return "LOW BATTERY";
    }
    return "UNKNOWN";
}
