#pragma once

#include <string>
#include <vector>

// The room's geometry is rendered by the GUI; this model owns only cleaning data.
enum class RoomType { LivingRoom, Kitchen, Bedroom, Bathroom, DiningRoom, HomeOffice };

struct DirtPatch {
    double x = 0.0;
    double y = 0.0;
    int level = 0;       // Remaining dirt: 0..100
    int initialLevel = 0;
};

class Room {
public:
    Room(std::string name, RoomType type, std::vector<DirtPatch> patches);

    const std::string& name() const noexcept;
    RoomType type() const noexcept;
    const std::vector<DirtPatch>& patches() const noexcept;
    std::vector<DirtPatch>& patches() noexcept;
    int totalDirt() const noexcept;
    int initialDirt() const noexcept;
    int cleanedPercent() const noexcept;
    bool isClean() const noexcept;
    int cleanPatch(std::size_t index, int amount) noexcept;
    void reset() noexcept;

private:
    std::string name_;
    RoomType type_;
    std::vector<DirtPatch> patches_;
    std::vector<DirtPatch> initialPatches_;
    int initialDirt_ = 0;
};

std::vector<Room> makeDefaultRooms();
