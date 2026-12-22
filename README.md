[README.md](https://github.com/user-attachments/files/36727026/README.md)

**A 3D Room-Cleaning Simulation built with C++17, Qt 6 and OpenGL 3.3**  
**Group:** A-G02 · **The Iraqi University** · College of Engineering · Department of Artificial Intelligence and Robotics

NOVA is an educational desktop simulation of an autonomous-style cleaning robot operating in furnished indoor environments. The user selects a room, deploys the robot and watches it navigate between predefined dirt patches, clean them gradually and update the mission statistics.

> NOVA is a software simulation, not a physical robot controller. The Backend uses deterministic predefined room data and a Greedy dirt-priority rule. It does not use real sensors, machine learning, or full obstacle-aware path planning.

## Screenshots and visual previews

The following images are project design/render previews generated from the room assets. They are not screenshots captured from a running Qt application.

### Game-inspired launcher

<img width="1600" height="1000" alt="menu_preview" src="https://github.com/user-attachments/assets/4e465d63-dde2-4c70-92eb-8f0dff9a0ce0" />


### Mission control dashboard

<img width="1600" height="1000" alt="dashboard_preview" src="https://github.com/user-attachments/assets/5f2a5968-455d-45bc-95bd-ddaad468c7c4" />


### Six 3D room environments

<img width="1800" height="810" alt="room_gallery" src="https://github.com/user-attachments/assets/88de2ce9-a53a-45b7-86e5-ecdb21172e6d" />


### Backend and Frontend class architecture

<img width="1900" height="1250" alt="class_architecture" src="https://github.com/user-attachments/assets/dd2b2db5-cfdf-404b-94ea-8cd26183ed24" />


## Main features

- Six room environments: Living Room, Kitchen, Bedroom, Bathroom, Dining Room and Home Office.
- A dedicated launcher with room selection and project/team information.
- A real-time perspective 3D viewport rendered with OpenGL 3.3 Core through `QOpenGLWidget`.
- Offline room meshes stored in the project's compact NVM triangle format.
- A 3D NOVA R1 cleaning robot model and dynamically displayed dirt patches.
- Greedy target selection: the robot selects the remaining patch with the highest dirt level.
- Smooth time-step movement and incremental cleaning.
- Simulated battery consumption and recharge.
- Mission states: Standby, Moving, Cleaning, Paused, Complete and LowBattery.
- Live progress, remaining dirt, cleaning steps, battery and target-patch indicators.
- Mouse-drag camera orbit and mouse-wheel zoom.
- Backend can be compiled and tested independently from Qt.

## Technologies and development platform

| Component | Technology |
|---|---|
| Main language | C++17 |
| GUI framework | Qt 6 Widgets |
| 3D rendering | OpenGL 3.3 Core, `QOpenGLWidget`, Qt OpenGL classes |
| Build system | CMake 3.21+ |
| IDE / development environment | Qt Creator |
| Backend testing | Standalone C++17 smoke test |
| Optional asset tools | Python 3, `trimesh` and `numpy` for regenerating room meshes/previews |

The project requests Qt 6.2 or newer in CMake. Qt 6.12.1 is the recommended setup used in the project instructions. Install the `Widgets`, `OpenGL` and `OpenGLWidgets` modules and use a compiler kit that matches the Qt installation (for example, Desktop MinGW 64-bit with a MinGW Qt kit).

## Architecture

NOVA is deliberately divided into two layers.

### Backend — `Core/`

The Backend is standard C++17 and has no Qt dependency. It owns the cleaning data and decision-making logic.

| Class | Responsibility |
|---|---|
| `Room` | Stores room identity/type and the vector of `DirtPatch` records. Calculates total dirt and cleaning percentage, cleans a patch and restores the initial state. |
| `Robot` | Abstract base class for the robot. Stores identity, position and battery; declares virtual cleaning, status and recharge operations. |
| `CleaningRobot` | Concrete robot derived from `Robot`. Implements incremental dirt removal, status reporting and recharge. |
| `CleaningStrategy` | Abstract strategy interface that defines the target-patch selection operation. |
| `HighestDirtStrategy` | Concrete Greedy strategy derived from `CleaningStrategy`; selects the patch with the highest remaining dirt level. |
| `CleaningSystem` | Coordinates the room collection, robot, strategy, mission state, simulation time steps and mission statistics. |
| `DirtPatch` | Value record containing the patch coordinates, current dirt level and original dirt level. |

### Frontend — `GUI/`

The Frontend is responsible for presentation, user interaction and visual rendering. It calls the Backend API and displays the resulting state; it does not contain the dirt-priority decision algorithm.

| Class | Responsibility |
|---|---|
| `MainMenuWindow` | Game-inspired launcher, room selection, team information and entry to the mission. |
| `MainWindow` | Mission dashboard, controls, timer events and displaying live statistics. |
| `Scene3DWidget` | OpenGL 3D renderer, room/robot/dirt geometry, camera controls and scene updates. |
| `MeshAssetLoader` | Loads the prebuilt NVM room mesh assets. |
| `MeshVertex` | Vertex layout shared by the mesh loader and OpenGL renderer. |

### Class relationship diagram

The key inheritance relationships are `CleaningRobot : Robot` and `HighestDirtStrategy : CleaningStrategy`. `CleaningSystem` owns the room list, a concrete robot and a strategy object. The Frontend sends commands to `CleaningSystem`, reads its state and passes the visual data to `Scene3DWidget`.

## How the cleaning algorithm works

1. The user selects one of the six predefined rooms.
2. `CleaningSystem::start()` validates the battery and sets the mission state.
3. `HighestDirtStrategy::selectPatch()` scans the room's patch vector and chooses the patch with the greatest positive dirt level.
4. `CleaningSystem::tick(deltaSeconds)` moves the robot toward the selected patch using a time-step update.
5. When the robot reaches the patch, `CleaningRobot::clean()` removes dirt in small increments and consumes simulated battery power.
6. When a patch reaches zero, the strategy selects the next target.
7. The mission is complete when no dirty patch remains. The Frontend refreshes the 3D scene and mission statistics throughout the process.

Cleaning completion is calculated as:

```text
cleaned percentage = 100 - (remaining dirt × 100 / initial dirt)
```

The battery is a simplified simulation value. The furniture is rendered in the scene, but this version does not implement collision-aware obstacle avoidance.

## Class design and OOP concepts

- **Encapsulation:** room data, robot position/battery and mission state are managed through class APIs.
- **Abstraction:** `Robot` and `CleaningStrategy` define interfaces without depending on the concrete implementation.
- **Inheritance:** `CleaningRobot` derives from `Robot`; `HighestDirtStrategy` derives from `CleaningStrategy`.
- **Runtime polymorphism:** the strategy is stored through `std::unique_ptr<CleaningStrategy>` and used through virtual functions.
- **Composition:** `CleaningSystem` owns its room collection, robot and strategy object.
- **Separation of concerns:** the Backend does not include Qt; the Frontend translates UI actions into Backend calls and draws the state.

## Build and run in Qt Creator

1. Install Qt 6 with the `Widgets`, `OpenGL` and `OpenGLWidgets` components.
2. Install CMake 3.21 or newer and a C++17 compiler compatible with your Qt kit.
3. Extract or clone this repository to a writable folder.
4. Open `CMakeLists.txt` in Qt Creator using **Open File or Project**.
5. Select a matching Desktop Qt kit and compiler.
6. Configure the project, then choose **Build → Build Project**.
7. Run the `NOVA` target.

If CMake cannot find `OpenGLWidgets` or `OpenGL`, use Qt Maintenance Tool to add the matching modules. The graphics driver must support desktop OpenGL 3.3 Core Profile.

## Controls

| Action | Result |
|---|---|
| Deploy Cleaning | Starts or resumes the current cleaning mission. |
| Pause / Resume | Pauses or continues a running mission. |
| Recharge | Restores the simulated battery to 100%. |
| Reset | Restores the selected room's original dirt distribution and resets the robot. |
| Environment selector | Switches to another predefined room. |
| Mouse drag | Orbits the 3D camera. |
| Mouse wheel | Zooms the 3D camera in or out. |

## Backend verification

The Backend has a standalone smoke test in `tests/backend_smoke.cpp`. It can be compiled without Qt:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -I. \
  tests/backend_smoke.cpp \
  Core/Room.cpp Core/Robot.cpp Core/CleaningRobot.cpp \
  Core/HighestDirtStrategy.cpp Core/CleaningSystem.cpp \
  -o backend_smoke

./backend_smoke
```

Reference test results for the six default rooms:

| Room | Cleaning | Steps | Battery left | Simulation ticks |
|---|---:|---:|---:|---:|
| Living Room | 100% | 44 | 87.5% | 952 |
| Kitchen | 100% | 61 | 83.4% | 1168 |
| Bedroom | 100% | 40 | 88.4% | 846 |
| Bathroom | 100% | 55 | 85.3% | 987 |
| Dining Room | 100% | 38 | 88.9% | 866 |
| Home Office | 100% | 32 | 90.2% | 748 |

These are simulation test results, not measurements from a physical robot.

## Team and project responsibility

**Group:** A-G02  
**Stage:** Second Stage — Evening Study — Section A  
**Department:** Artificial Intelligence and Robotics  
**College:** College of Engineering  
**University:** The Iraqi University

| Team member | Student code |
|---|---|
| أمير عاصم هادي علي | A-003 |
| محمد عشق صادق صالح | A-033 |
| حيدر نذير سلطان راضي | A-018 |

### AI tools and authorship disclosure

ChatGPT was used as an assistance tool for the Frontend visual design and GUI code support, and for structuring, preparing and formatting this project report and its documentation. The Backend implementation in `Core/`—including the room model, robot behavior, cleaning strategy, mission-state logic and cleaning algorithm—was developed by the team. The team members take responsibility for understanding, reviewing, testing, maintaining and presenting the Backend code. AI assistance is disclosed transparently and does not transfer Backend authorship or responsibility away from the team.

## Repository structure

```text
NOVA_Smart_Cleaning_Robot/
├── CMakeLists.txt
├── main.cpp
├── Core/                 # Pure C++17 backend classes
├── GUI/                  # Qt widgets and OpenGL frontend
├── assets/
│   ├── rooms/            # Six prebuilt NVM 3D room meshes
│   ├── room_0.png ...    # Room preview images
│   └── *.png             # UI and institutional visual assets
├── docs/
│   ├── class_architecture.png
│   ├── cleaning_flow.png
│   └── NOVA_Smart_Cleaning_Robot_Report.docx
├── tests/                # Standalone backend smoke test
└── tools/                # Optional Python mesh/preview generation tools
```

## Scope and limitations

NOVA currently models predefined dirt patches and uses a Greedy highest-dirt-first strategy. It does not include real sensor input, machine-learning perception, full path planning, physical collision checking, charging-dock navigation or hardware control. The 3D scene is a stylized geometric rendering rather than a photorealistic physics simulation.

## Institutional visual assets

The university and College of Engineering logo images included in this repository are clean redraw approximations based on publicly visible references, not original official master artwork. Replace them with department-approved original files if exact official branding is required.

Reference pages:
- [The Iraqi University](https://aliraqia.edu.iq/)
- [University emblem image](https://aliraqia.edu.iq/wp-content/uploads/2025/09/cropped-New-Project.png)
- [College of Engineering emblem image](https://aliraqia.edu.iq/wp-content/uploads/2025/10/eng-1-1.webp)

## License

[UploadinMIT License

Copyright (c) 2026 NOVA Smart Cleaning Robot Team (Group A-G02)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
g NOVA_LICENSE_MIT.license…]()


