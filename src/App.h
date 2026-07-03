#pragma once
#include <vector>
#include <raylib.h>
#include "Polyomino.h"
#include "SolverDLX.h"
#include <map>

enum class AppState {
    DESIGN,
    SOLVING,
    DONE
};

class App {
public:
    App();
    void run();

private:
    AppState state;
    
    int gridW;
    int gridH;
    int cellSize;
    std::vector<std::vector<int>> currentDrawGrid; // For designing
    
    std::vector<Piece> inventory;
    
    SolverDLX solver;
    bool visualizationMode;
    
    int nextPieceId;
    std::vector<Color> colorPalette;
    int inventoryScrollY = 0;
    bool canSolvePuzzle = true;
    std::map<int, Rarity> activeRarities;

    // UI Helpers
    void drawGrid();
    void drawInventory();
    void handleDesignInput();
    void savePiece();
    void clearDrawGrid();
    void resizeGrid(int w, int h);
};
