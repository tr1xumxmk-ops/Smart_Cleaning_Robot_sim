#include "Robot.h"
#include <algorithm>
#include <cmath>
#include <utility>

Robot::Robot(std::string name) : name_(std::move(name)) {}

void Robot::moveTowards(double targetX, double targetY, double speed, double deltaSeconds) noexcept {
    const double dx = targetX - x_;
    const double dy = targetY - y_;
    const double distance = std::sqrt(dx * dx + dy * dy);
    if (distance <= 0.0001) return;
    const double travel = std::min(distance, std::max(0.0, speed * deltaSeconds));
    x_ += dx / distance * travel;
    y_ += dy / distance * travel;
    consumeBattery(travel * 0.055);
}

double Robot::x() const noexcept { return x_; }
double Robot::y() const noexcept { return y_; }
double Robot::battery() const noexcept { return battery_; }
const std::string& Robot::name() const noexcept { return name_; }
void Robot::consumeBattery(double amount) noexcept { battery_ = std::clamp(battery_ - std::max(0.0, amount), 0.0, 100.0); }
void Robot::setBattery(double value) noexcept { battery_ = std::clamp(value, 0.0, 100.0); }
