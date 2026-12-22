#include "Core/CleaningSystem.h"
#include <iostream>
int main() {
    CleaningSystem system;
    for (int room = 0; room < 6; ++room) {
        system.selectRoom(room);
        system.start();
        int ticks = 0;
        while (ticks < 30000 && (system.state()==CleaningSystem::State::Moving || system.state()==CleaningSystem::State::Cleaning)) {
            system.tick(0.033);
            ++ticks;
        }
        std::cout << system.currentRoom().name()
                  << " | clean=" << system.cleanedPercent() << "%"
                  << " | steps=" << system.cleaningSteps()
                  << " | battery=" << system.battery()
                  << " | status=" << system.stateText()
                  << " | ticks=" << ticks << '\n';
        if (system.state()!=CleaningSystem::State::Complete) return 2;
        system.recharge();
    }
    return 0;
}
