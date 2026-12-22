#include "MeshAssetLoader.h"

#include <QCoreApplication>
#include <QFile>
#include <QtEndian>
#include <cstring>
#include <limits>

bool MeshAssetLoader::loadRoomMesh(int roomIndex,
                                   std::vector<MeshVertex>& output,
                                   QString* errorMessage) const {
    output.clear();
    if (roomIndex < 0 || roomIndex >= RoomCount) {
        if (errorMessage) *errorMessage = "Room index is outside the supported range.";
        return false;
    }

    const QString path = QCoreApplication::applicationDirPath()
        + QString("/assets/rooms/room_%1.nvm").arg(roomIndex);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorMessage) *errorMessage = QStringLiteral("Cannot open room mesh: ") + path;
        return false;
    }

    const QByteArray bytes = file.readAll();
    if (bytes.size() < 12 || bytes.left(8) != QByteArray("NOVA3D1\0", 8)) {
        if (errorMessage) *errorMessage = QStringLiteral("Invalid NOVA mesh header: ") + path;
        return false;
    }

    quint32 vertexCount = 0;
    std::memcpy(&vertexCount, bytes.constData() + 8, sizeof(vertexCount));
    vertexCount = qFromLittleEndian(vertexCount);
    constexpr quint32 MaxVertices = 2000000;
    if (vertexCount == 0 || vertexCount > MaxVertices || vertexCount % 3 != 0) {
        if (errorMessage) *errorMessage = QStringLiteral("Invalid vertex count in room mesh: ") + path;
        return false;
    }

    const quint64 expectedSize = 12ULL + quint64(vertexCount) * sizeof(MeshVertex);
    if (expectedSize != static_cast<quint64>(bytes.size())) {
        if (errorMessage) *errorMessage = QStringLiteral("Room mesh size does not match its header: ") + path;
        return false;
    }

    output.resize(vertexCount);
    std::memcpy(output.data(), bytes.constData() + 12,
                static_cast<std::size_t>(vertexCount) * sizeof(MeshVertex));
    return true;
}
