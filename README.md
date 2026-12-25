# Data Structures & Algorithms Visualizer

This shows data structures and algorithms one step after another, so a student
can see where a value goes, which values get compared, and how a red-black tree
repairs itself. One version is written in ARM64 assembly for the terminal, one
in C++ with OpenGL and one in Rust with egui.

![The assembly version inserting values into a red-black tree, with the cost of the run beside it](docs/assembly.gif)

The assembly version also runs in the browser with nothing to install, in the
[AArch64 Playground](https://aarch64-playground.com/playground?example=dsav).

## Check it

On an x86 Linux machine this installs the ARM64 compiler and qemu. An ARM64
machine only needs `gcc`, `m4` and `make`.

    sudo apt install gcc-aarch64-linux-gnu qemu-user m4 make
    git clone https://github.com/Abdalla-Eldoumani/dsav
    cd dsav/dsav-assembly
    make test

It builds the assembly and changes both of its trees at random, checking the
rules of each tree after every change. When every check passes it prints

    180000 random inserts and deletes, and both trees kept their rules after every one

## The three versions

|            | Assembly | C++ and Rust |
|------------|----------|--------------|
| Structures | array, stack, queue, linked list, binary search tree, red-black tree, heap, hash table, graph | the first six |
| Sorting    | bubble, selection, insertion, merge, quick, heap, shell, counting | the first five |
| Searching  | linear, binary, jump, interpolation | linear, binary |
| Recursion  | towers of Hanoi with its call stack | |

### Assembly, in `dsav-assembly/`

    cd dsav-assembly && make run

It draws with ANSI escape codes on an 80x24 screen. Each algorithm's screen has
a card with its cost in the best, average and worst case, and in memory.

### C++, in `dsav-cpp/`

![The C++ version's red-black tree with the last repair explained in words](docs/cpp.png)

    sudo apt install cmake g++ libglfw3-dev libglm-dev
    cd dsav-cpp && mkdir build && cd build
    cmake .. -DCMAKE_BUILD_TYPE=Release && cmake --build .
    ./pure-cpp/dsav-pure

It opens on a sort that is already running. You can pause it, take one step,
change the speed, and drag or zoom the picture. The red-black tree gives the
reason for every repair as it happens. The first `cmake` downloads Dear ImGui.

### Rust, in `dsav-rust/`

![The Rust version's red-black tree](docs/rust.png)

    cd dsav-rust && cargo run --release --bin dsav-gui

This one can step back as well as forward, and has ten colour themes.

## What it doesn't do yet

Heaps, hash tables and graphs are only in the assembly version. The C++ version
can't step back. On an ARM64 machine the C++ build also makes
`dsav-asm-linked`, which draws the assembly version's own stack in a window,
and the stack is the only structure it has.

Each folder's README has the requirements, the controls and the layout of the
code.

MIT licensed, by Abdalla Eldoumani.
