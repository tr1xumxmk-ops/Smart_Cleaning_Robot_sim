#pragma once

// Interleaved data expected by the NOVA OpenGL 3.3 shader.
struct MeshVertex {
    float px, py, pz;
    float nx, ny, nz;
    float r, g, b;
};
static_assert(sizeof(MeshVertex) == sizeof(float) * 9,
              "MeshVertex must match the packed NVM asset format.");
