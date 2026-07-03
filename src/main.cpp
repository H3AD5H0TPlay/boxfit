/*
=============================================================================
POLYOMINO PACKING SOLVER (Dancing Links Exact Cover)
=============================================================================

COMPILATION INSTRUCTIONS (Windows):

Option A: CMake (Recommended)
-----------------------------
Prerequisites: CMake and a C++ compiler (MSVC, MinGW/GCC)
1. Open a terminal in the root directory containing CMakeLists.txt
2. Run: `cmake -B build` (this will automatically download Raylib 5.0)
3. Run: `cmake --build build --config Release`
4. The standalone executable will be located in the `build/` or `build/Release/` folder.

Option B: GCC / MinGW (Manual build)
------------------------------------
Prerequisites: GCC and pre-compiled Raylib binaries for Windows.
1. Download raylib for Windows from https://github.com/raysan5/raylib/releases
2. Run the following command in the `src/` directory (adjust paths to your Raylib installation):
   g++ main.cpp App.cpp Polyomino.cpp SolverDLX.cpp -o PolyominoSolver.exe -O3 -I/path/to/raylib/include -L/path/to/raylib/lib -lraylib -lopengl32 -lgdi32 -lwinmm
3. Run `PolyominoSolver.exe`

=============================================================================
*/

#include "App.h"

int main() {
    App app;
    app.run();
    return 0;
}
