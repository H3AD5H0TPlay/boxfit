#pragma once
#include "Polyomino.h"
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>

enum class SolverState {
    IDLE,
    RUNNING,
    SOLVED,
    NO_SOLUTION
};

struct DLXNode {
    DLXNode *left, *right, *up, *down;
    DLXNode *column;
    int rowID;
    int colID;
    int nodeCount; // used in column headers
};

class SolverDLX {
public:
    SolverDLX(int gridW, int gridH);
    ~SolverDLX();

    void setup(const std::vector<Piece>& pieces);
    void setGridSize(int w, int h);
    void startSolve(bool visualizationMode);
    void stopSolve();

    SolverState getState() const;
    std::vector<std::vector<int>> getCurrentGrid(); // Safe to call from UI thread
    double getSolveTime() const { return solveTimeSeconds; }

private:
    int gridW, gridH;
    std::vector<Piece> pieces;
    double solveTimeSeconds = 0.0;

    SolverState state;
    bool visualizationMode;

    std::thread workerThread;
    std::atomic<bool> shouldStop;
    
    long long bestScore;
    int maxPossibleScore;
    long long nodesExplored;
    std::vector<DLXNode*> bestSolution;
    mutable std::mutex gridMutex;
    std::vector<std::vector<int>> currentGrid;

    // DLX Structures
    DLXNode* header;
    std::vector<DLXNode*> columnHeaders;
    std::vector<DLXNode*> allNodes;

    struct Placement {
        Piece piece;
        int px, py;
    };
    std::vector<Placement> rowPlacements;
    std::vector<DLXNode*> solutionRowNodes;

    void buildMatrix();
    void cover(DLXNode* col);
    void uncover(DLXNode* col);
    bool search(int k);
    void updateGridFromSolution();
};
