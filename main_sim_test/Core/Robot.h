#pragma once
#include "Room.h"
#include <string>

class Robot {
public:
    explicit Robot(std::string name);
    virtual ~Robot() = default;

    virtual int clean(Room& room, std::size_t patchIndex, int amount) = 0;
    virtual std::string status() const = 0;
    virtual void recharge() noexcept = 0;

    void moveTowards(double targetX, double targetY, double speed, double deltaSeconds) noexcept;
    double x() const noexcept;
    double y() const noexcept;
    double battery() const noexcept;
    const std::string& name() const noexcept;

protected:
    void consumeBattery(double amount) noexcept;
    void setBattery(double value) noexcept;

private:
    std::string name_;
    double battery_ = 100.0;
    double x_ = 6.0;
    double y_ = 0.7;
};
