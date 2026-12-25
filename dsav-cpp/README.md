# Data Structures & Algorithms Visualizer - C++

OpenGL visualizer with Dear ImGui controls. Two builds live here. One is
written entirely in C++. The other draws in C++ while the stack it shows runs
in ARMv8 assembly.

![The red-black tree after an insert, with the repair explained in words](../docs/cpp.png)

## Versions

- `pure-cpp/` builds `dsav-pure` everywhere: array, stack, queue, linked
  list, binary search tree, and red-black tree visualizers plus sorting
  (bubble, selection, insertion, merge, quick) and searching (linear,
  binary). Every red-black repair is played with a sentence that says why it
  is needed, and every view can be dragged and zoomed.
- `asm-linked/` builds `dsav-asm-linked` on ARM64 only (or anywhere with
  `-DBUILD_ASM_LINKED=ON`): the stack visualizer backed by the real
  assembly from `../dsav-assembly` through its accessor functions
  (`stack_push`, `stack_get_data`, ...). Building it runs `make` in the
  sibling assembly project, so that project's requirements apply too.

## Requirements

- CMake 3.16+ and a C++17 compiler
- GLFW3 and GLM as system packages
  (`apt install libglfw3-dev libglm-dev` / `brew install glfw glm`)
- OpenGL 3.3+
- Network access on the first configure: Dear ImGui is fetched from its
  repository (v1.93.1, docking branch) at configure time. GLAD is vendored in
  `common/`.

## Building

    mkdir build && cd build
    cmake .. -DCMAKE_BUILD_TYPE=Release
    cmake --build .
    ./pure-cpp/dsav-pure

Those paths assume a single-config generator (Make, Ninja). With a
multi-config generator (Visual Studio) pass `--config Release` to the
build and look for `pure-cpp/Release/dsav-pure.exe`.

`ctest` in the build folder runs two tests. One puts 20,000 random inserts and
deletes through both trees and checks their rules after every one. The other
checks the animation queue that play, pause and step rely on.

## Controls

- The sidebar picks the view, and its buttons run the operations. Play, pause
  and step control the playback, and the speed slider runs from 0.1x to 5x.
- Drag to move the picture, scroll to move it up or down, and use Ctrl+scroll
  to zoom from 0.3x to 3x around the cursor.
- Ctrl+R resets the view you are on.
- Escape closes a menu or leaves a text field, and quits when neither is open.
  F11 toggles fullscreen.

## Layout

    common/       shared renderer, canvas, animation system, colors, vendored GLAD
    pure-cpp/     data structures, algorithms, and visualizers in C++
    asm-linked/   the assembly-backed stack visualizer and its interface
    tests/        the tree test and the animation test

Colors follow Catppuccin Mocha: yellow comparing, orange swapping, green
sorted, blue active, red removed.
