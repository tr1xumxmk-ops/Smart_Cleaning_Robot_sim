#include "Room.h"
#include <algorithm>
#include <utility>

Room::Room(std::string name, RoomType type, std::vector<DirtPatch> patches)
    : name_(std::move(name)), type_(type), patches_(std::move(patches)), initialPatches_(patches_) {
    for (auto& patch : patches_) {
        patch.level = std::clamp(patch.level, 0, 100);
        patch.initialLevel = patch.level;
        initialDirt_ += patch.level;
    }
    initialPatches_ = patches_;
}

const std::string& Room::name() const noexcept { return name_; }
RoomType Room::type() const noexcept { return type_; }
const std::vector<DirtPatch>& Room::patches() const noexcept { return patches_; }
std::vector<DirtPatch>& Room::patches() noexcept { return patches_; }

int Room::totalDirt() const noexcept {
    int total = 0;
    for (const auto& patch : patches_) total += patch.level;
    return total;
}

int Room::initialDirt() const noexcept { return initialDirt_; }
int Room::cleanedPercent() const noexcept {
    if (initialDirt_ <= 0) return 100;
    return std::clamp(100 - (totalDirt() * 100 / initialDirt_), 0, 100);
}
bool Room::isClean() const noexcept { return totalDirt() == 0; }

int Room::cleanPatch(std::size_t index, int amount) noexcept {
    if (index >= patches_.size() || amount <= 0) return -1;
    patches_[index].level = std::max(0, patches_[index].level - amount);
    return patches_[index].level;
}

void Room::reset() noexcept { patches_ = initialPatches_; }

std::vector<Room> makeDefaultRooms() {
    // Coordinates are metres in a 12 x 9 m virtual room. Spots are placed in walkable lanes.
    return {
        Room("Living Room", RoomType::LivingRoom, {
            {1.5,1.1,68},{3.8,1.2,42},{6.0,1.2,76},{8.7,1.4,31},
            {10.4,3.1,57},{2.0,4.6,45},{5.5,5.0,82},{9.8,6.6,54},{4.0,7.7,36}}),
        Room("Kitchen", RoomType::Kitchen, {
            {1.5,1.1,92},{3.5,1.0,74},{5.8,1.4,87},{8.8,1.3,63},
            {10.4,3.4,79},{2.1,4.8,56},{5.5,5.0,88},{9.8,6.6,71},{4.0,7.7,65}}),
        Room("Bedroom", RoomType::Bedroom, {
            {1.5,1.0,43},{3.6,1.2,55},{6.2,1.2,68},{9.0,1.4,34},
            {10.4,3.3,49},{1.7,4.8,62},{5.5,4.5,73},{9.6,6.7,45}}),
        Room("Bathroom", RoomType::Bathroom, {
            {1.5,1.1,83},{3.8,1.0,72},{6.2,1.4,65},{9.0,1.3,90},
            {10.4,3.3,77},{2.0,4.8,69},{5.5,5.0,88},{9.8,6.6,75}}),
        Room("Dining Room", RoomType::DiningRoom, {
            {1.4,1.1,55},{3.4,1.0,38},{6.3,1.1,64},{9.2,1.3,42},
            {10.4,3.3,58},{1.8,5.0,35},{5.6,5.4,73},{9.8,6.7,48}}),
        Room("Home Office", RoomType::HomeOffice, {
            {1.5,1.1,34},{3.8,1.0,58},{6.2,1.2,47},{9.0,1.4,25},
            {10.4,3.3,44},{2.0,4.8,39},{5.5,5.0,61},{9.8,6.6,31}})
    };
}
