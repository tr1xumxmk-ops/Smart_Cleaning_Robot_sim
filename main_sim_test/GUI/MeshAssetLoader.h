#pragma once

#include "MeshVertex.h"
#include <QString>
#include <vector>

// Loads prebuilt static room meshes from the project's compact NVM format.
// The runtime application does not need Python or trimesh to read these assets.
class MeshAssetLoader final {
public:
    static constexpr int RoomCount = 6;

    bool loadRoomMesh(int roomIndex, std::vector<MeshVertex>& output,
                      QString* errorMessage = nullptr) const;
};
