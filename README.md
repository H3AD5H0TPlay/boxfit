# Polyomino Solver DLX

An interactive, high-performance C++ application designed to solve complex 2D bin packing and polyomino tiling problems. It allows users to visually design custom shapes (polyominoes), specify quantities, and find the most space-efficient packing arrangement within a grid.

## What it Does
- **Interactive UI**: Draw custom polyomino pieces on an 8x8 design grid.
- **Inventory Management**: Save your custom pieces, group them by identical shapes, and adjust the quantity of each piece you want to pack.
- **Grid Configuration**: Specify the dimensions of the target bounding box (e.g., 8x8, 10x10) that you want to pack the pieces into.
- **Visual Solving Engine**: Watch the algorithm backtrack and piece together the puzzle in real-time using "Visualization Mode", or run it at maximum speed to instantly generate the most optimal layout.

## How it Works
The core of the application is built on **Knuth's Algorithm X**, implemented using the **Dancing Links (DLX)** data structure. This is one of the most efficient known algorithms for solving "Exact Cover" problems (like Sudoku or Polyomino tiling).

1. **Matrix Generation**: 
   The application converts your target grid and your inventory of pieces into a massive boolean matrix.
   - **Columns** represent constraints: "Piece X must be placed exactly once" and "Grid Cell Y can be covered at most once."
   - **Rows** represent every single mathematically possible placement and rotation for every piece on the board.

2. **The "Dummy Row" Optimization**:
   Standard Exact Cover algorithms crash or fail if you provide more pieces than can physically fit in the box. To solve this, the engine generates a "Dummy Row" for each piece. This mathematically gives the algorithm the option to "leave the piece in the inventory" without failing the puzzle. This transforms the solver from a rigid puzzle solver into a flexible Knapsack Optimizer.

3. **Exhaustive Search**:
   The engine rapidly links and unlinks matrix nodes (Dancing Links), exploring up to 5,000,000 combinations per second to find the most mathematically perfect layout.

## What it Considers (The "Gravity" Scoring Engine)
Because you can provide more pieces than the grid can hold, the engine uses a 3-tier heuristic scoring system to evaluate millions of layouts and determine which one is the "best":

1. **Rule 1 (Maximum Fill)**: 
   The primary goal is to pack as many solid blocks into the grid as physically possible. A layout that fits 54 blocks will always beat a layout that fits 53 blocks.
   *Implementation: First-Fit Decreasing. Pieces are sorted by area before matrix generation, ensuring the algorithm naturally prioritizes placing large, awkward pieces before filling gaps with 1x1s.*

2. **Rule 2 (Density / Bounding Box Penalty)**: 
   As a tie-breaker, the engine calculates the bounding box area of the placed pieces. It heavily penalizes layouts that leave empty holes between pieces. This forces the pieces to interlock tightly.

3. **Rule 3 (Gravity)**:
   As a secondary tie-breaker, the engine evaluates the distance of every placed block from the top-left corner (0,0) of the grid. It penalizes pieces that are placed far away. This ensures that the dense cluster of pieces is neatly shoved into the top-left corner, leaving a clean, contiguous open space at the bottom-right for future additions.

## How to Build and Run

### Prerequisites
- A modern C++ compiler (e.g., GCC, Clang, MSVC)
- [CMake](https://cmake.org/) (Version 3.10+)
- [Git](https://git-scm.com/) (For cloning dependencies)

*Note: The project uses Raylib, which is automatically fetched and built by CMake.*

### Build Steps

1. Clone the repository:
   ```bash
   git clone https://github.com/H3AD5H0TPlay/boxfit.git
   cd boxfit
   ```

2. Generate the build system using CMake:
   ```bash
   cmake -B build
   ```

3. Compile the application:
   ```bash
   cmake --build build --config Release
   ```

4. Run the executable:
   - **Windows**: `build\Release\PolyominoSolver.exe` or `build\PolyominoSolver.exe`
   - **Linux/Mac**: `./build/PolyominoSolver`
