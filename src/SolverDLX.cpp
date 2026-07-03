#include "SolverDLX.h"
#include <iostream>
#include <chrono>
#include <algorithm>
#include "Logger.h"

SolverDLX::SolverDLX(int gridW, int gridH) : gridW(gridW), gridH(gridH), state(SolverState::IDLE), header(nullptr) {
    currentGrid.resize(gridH, std::vector<int>(gridW, -1)); // -1 means empty
}

SolverDLX::~SolverDLX() {
    stopSolve();
    for (auto* n : allNodes) delete n;
}

void SolverDLX::setGridSize(int w, int h) {
    stopSolve();
    std::lock_guard<std::mutex> lock(gridMutex);
    gridW = w;
    gridH = h;
    currentGrid.resize(gridH);
    for (auto& row : currentGrid) row.resize(gridW, -1);
}

void SolverDLX::setup(const std::vector<Piece>& p) {
    pieces = p;
    // Sort pieces by size descending for better greedy packing
    std::sort(pieces.begin(), pieces.end(), [](const Piece& a, const Piece& b) {
        int areaA = 0, areaB = 0;
        for (const auto& row : a.shape) for (int cell : row) areaA += cell;
        for (const auto& row : b.shape) for (int cell : row) areaB += cell;
        return areaA > areaB;
    });
    stopSolve();
    std::lock_guard<std::mutex> lock(gridMutex);
    currentGrid.resize(gridH);
    for (auto& row : currentGrid) row.resize(gridW, 0);
}

void SolverDLX::startSolve(bool visMode) {
    LOG("startSolve called, visMode: " + std::to_string(visMode));
    stopSolve();
    visualizationMode = visMode;
    shouldStop = false;
    bestScore = -2000000000000000000LL;
    nodesExplored = 0;
    bestSolution.clear();
    state = SolverState::RUNNING;

    workerThread = std::thread([this]() {
        LOG("Worker thread started");
        auto start = std::chrono::steady_clock::now();
        buildMatrix();
        LOG("buildMatrix complete. maxPossibleScore: " + std::to_string(maxPossibleScore));
        search(0);
        auto end = std::chrono::steady_clock::now();
        solveTimeSeconds = std::chrono::duration<double>(end - start).count();
        LOG("Worker thread finished search. time: " + std::to_string(solveTimeSeconds) + " bestScore: " + std::to_string(bestScore));
        // Always set state to SOLVED if we found anything, even if we timed out
        state = (bestScore > -2000000000000000000LL) ? SolverState::SOLVED : SolverState::NO_SOLUTION;
    });
}

void SolverDLX::stopSolve() {
    if (state == SolverState::RUNNING) {
        shouldStop = true;
        if (workerThread.joinable()) {
            workerThread.join();
        }
        state = SolverState::IDLE;
    } else if (workerThread.joinable()) {
        workerThread.join();
    }
}

SolverState SolverDLX::getState() const {
    return state;
}

std::vector<std::vector<int>> SolverDLX::getCurrentGrid() {
    std::lock_guard<std::mutex> lock(gridMutex);
    return currentGrid;
}

void SolverDLX::updateGridFromSolution() {
    std::vector<std::vector<int>> newGrid(gridH, std::vector<int>(gridW, -1));
    for (DLXNode* rowNode : solutionRowNodes) {
        const Placement& p = rowPlacements[rowNode->rowID];
        for (int y = 0; y < p.piece.height; ++y) {
            for (int x = 0; x < p.piece.width; ++x) {
                if (p.piece.shape[y][x]) {
                    newGrid[p.py + y][p.px + x] = p.piece.id;
                }
            }
        }
    }
    
    std::lock_guard<std::mutex> lock(gridMutex);
    currentGrid = newGrid;
}

void SolverDLX::cover(DLXNode* col) {
    col->right->left = col->left;
    col->left->right = col->right;
    for (DLXNode* i = col->down; i != col; i = i->down) {
        for (DLXNode* j = i->right; j != i; j = j->right) {
            j->down->up = j->up;
            j->up->down = j->down;
            j->column->nodeCount--;
        }
    }
}

void SolverDLX::uncover(DLXNode* col) {
    for (DLXNode* i = col->up; i != col; i = i->up) {
        for (DLXNode* j = i->left; j != i; j = j->left) {
            j->column->nodeCount++;
            j->down->up = j;
            j->up->down = j;
        }
    }
    col->right->left = col;
    col->left->right = col;
}

bool SolverDLX::search(int k) {
    if (shouldStop) return true;
    nodesExplored++;
    
    if (nodesExplored > 5000000) { // Limit to ~1 second max
        if (nodesExplored == 5000001) LOG("Max nodes reached. Stopping search.");
        shouldStop = true;
        return true;
    }

    if (header->right == header) {
        long long profitScore = 0;
        int minX = gridW, minY = gridH, maxX = 0, maxY = 0;
        long long distPenalty = 0;
        
        for (auto* r : solutionRowNodes) {
            const Placement& p = rowPlacements[r->rowID];
            if (p.py != -1) {
                long long multiplier = 1;
                if (p.piece.rarity == Rarity::COMMON) multiplier = 1;
                else if (p.piece.rarity == Rarity::RARE) multiplier = 2;
                else if (p.piece.rarity == Rarity::EPIC) multiplier = 3;
                else if (p.piece.rarity == Rarity::LEGENDARY) multiplier = 5;

                for (int y = 0; y < p.piece.height; ++y) {
                    for (int x = 0; x < p.piece.width; ++x) {
                        if (p.piece.shape[y][x]) {
                            profitScore += multiplier;
                            int gx = p.px + x;
                            int gy = p.py + y;
                            if (gx < minX) minX = gx;
                            if (gy < minY) minY = gy;
                            if (gx > maxX) maxX = gx;
                            if (gy > maxY) maxY = gy;
                            distPenalty += (gx + gy);
                        }
                    }
                }
            }
        }
        
        int bbArea = (maxX >= minX && maxY >= minY) ? (maxX - minX + 1) * (maxY - minY + 1) : 0;
        long long currentScore = profitScore * 1000000LL - bbArea * 1000LL - distPenalty;
        
        if (currentScore > bestScore) {
            LOG("New bestScore: " + std::to_string(currentScore) + " at node " + std::to_string(nodesExplored));
            bestScore = currentScore;
            bestSolution = solutionRowNodes;
            
            std::vector<std::vector<int>> newGrid(gridH, std::vector<int>(gridW, 0));
            for (DLXNode* rowNode : bestSolution) {
                const Placement& p = rowPlacements[rowNode->rowID];
                if (p.py == -1) continue;
                for (int y = 0; y < p.piece.height; ++y) {
                    for (int x = 0; x < p.piece.width; ++x) {
                        if (p.piece.shape[y][x]) {
                            newGrid[p.py + y][p.px + x] = p.piece.id;
                        }
                    }
                }
            }
            {
                std::lock_guard<std::mutex> lock(gridMutex);
                currentGrid = newGrid;
            }
        }
        return false; // Force backtrack to keep optimizing
    }

    DLXNode* col = nullptr;
    int minNodes = 1e9;
    for (DLXNode* c = header->right; c != header; c = c->right) {
        if (c->nodeCount < minNodes) {
            minNodes = c->nodeCount;
            col = c;
        }
    }

    // minNodes is never < 1 because of the dummy row!
    if (minNodes < 1) return false;

    cover(col);

    for (DLXNode* r = col->down; r != col; r = r->down) {
        solutionRowNodes.push_back(r);
        for (DLXNode* j = r->right; j != r; j = j->right) {
            cover(j->column);
        }

        if (visualizationMode) {
            // Update visual with CURRENT branch
            std::vector<std::vector<int>> newGrid(gridH, std::vector<int>(gridW, 0));
            for (DLXNode* rowNode : solutionRowNodes) {
                const Placement& p = rowPlacements[rowNode->rowID];
                if (p.py == -1) continue;
                for (int y = 0; y < p.piece.height; ++y) {
                    for (int x = 0; x < p.piece.width; ++x) {
                        if (p.piece.shape[y][x]) {
                            newGrid[p.py + y][p.px + x] = p.piece.id;
                        }
                    }
                }
            }
            {
                std::lock_guard<std::mutex> lock(gridMutex);
                currentGrid = newGrid;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }

        search(k + 1);
        if (shouldStop) return true;

        for (DLXNode* j = r->left; j != r; j = j->left) {
            uncover(j->column);
        }
        solutionRowNodes.pop_back();
    }

    uncover(col);
    return false;
}

void SolverDLX::buildMatrix() {
    for (auto* n : allNodes) delete n;
    allNodes.clear();
    columnHeaders.clear();
    rowPlacements.clear();
    solutionRowNodes.clear();
    
    maxPossibleScore = 0;
    for (const auto& p : pieces) {
        for (const auto& row : p.shape) for (int cell : row) maxPossibleScore += cell;
    }
    if (maxPossibleScore > gridW * gridH) maxPossibleScore = gridW * gridH;

    int numPieceCols = pieces.size();
    int numGridCols = gridW * gridH;
    int numCols = numPieceCols + numGridCols;

    header = new DLXNode();
    header->left = header->right = header->up = header->down = header;
    header->column = header;
    allNodes.push_back(header);

    for (int i = 0; i < numCols; ++i) {
        DLXNode* col = new DLXNode();
        col->up = col->down = col;
        col->column = col;
        col->colID = i;
        col->nodeCount = 0;
        
        // Piece constraints are primary (i >= gridW * gridH)
        // Grid cells are secondary (i < gridW * gridH)
        if (i >= gridW * gridH) {
            col->left = header->left;
            col->right = header;
            header->left->right = col;
            header->left = col;
        } else {
            col->left = col;
            col->right = col;
        }
        
        columnHeaders.push_back(col);
        allNodes.push_back(col);
    }

    int rowIdx = 0;
    for (size_t pIdx = 0; pIdx < pieces.size(); ++pIdx) {
        auto rots = pieces[pIdx].generateAllRotations();
        for (const auto& rot : rots) {
            for (int y = 0; y <= gridH - rot.height; ++y) {
                for (int x = 0; x <= gridW - rot.width; ++x) {
                    
                    bool valid = true;
                    // Any static obstacles could be checked here
                    if (!valid) continue;

                    Placement p;
                    p.piece = rot;
                    p.px = x;
                    p.py = y;
                    rowPlacements.push_back(p);

                    DLXNode* rowNode = new DLXNode();
                    rowNode->left = rowNode->right = rowNode;
                    rowNode->rowID = rowIdx;
                    allNodes.push_back(rowNode);

                    std::vector<int> colsToCover;
                    colsToCover.push_back(gridW * gridH + pIdx); // Piece constraint
                    for (int py = 0; py < rot.height; ++py) {
                        for (int px = 0; px < rot.width; ++px) {
                            if (rot.shape[py][px]) {
                                colsToCover.push_back((y + py) * gridW + (x + px)); // Grid cell constraint
                            }
                        }
                    }
                    DLXNode* rowStart = nullptr;
                    DLXNode* prevNode = nullptr;
                    for (int colID : colsToCover) {
                        DLXNode* node = new DLXNode();
                        node->rowID = rowIdx;
                        node->colID = colID;
                        node->column = columnHeaders[colID];
                        node->column->nodeCount++;
                        
                        node->up = node->column->up;
                        node->down = node->column;
                        node->column->up->down = node;
                        node->column->up = node;
                        
                        if (!rowStart) {
                            rowStart = node;
                            node->left = node->right = node;
                        } else {
                            node->left = prevNode;
                            node->right = rowStart;
                            prevNode->right = node;
                            rowStart->left = node;
                        }
                        prevNode = node;
                        allNodes.push_back(node);
                    }
                    rowIdx++;
                }
            }
        }
        
        // ADD DUMMY ROW for this piece (Optional piece trick)
        Placement dummy;
        dummy.piece = pieces[pIdx];
        dummy.py = -1; // Marker for skipped
        dummy.px = -1;
        rowPlacements.push_back(dummy);
        
        DLXNode* dummyRowNode = new DLXNode();
        dummyRowNode->left = dummyRowNode->right = dummyRowNode;
        dummyRowNode->rowID = rowIdx;
        allNodes.push_back(dummyRowNode);
        
        DLXNode* cNode = columnHeaders[gridW * gridH + pIdx];
        DLXNode* n = new DLXNode();
        n->rowID = rowIdx;
        n->colID = cNode->colID;
        n->column = cNode;
        n->up = cNode->up;
        n->down = cNode;
        cNode->up->down = n;
        cNode->up = n;
        cNode->nodeCount++;
        n->left = n->right = n;
        allNodes.push_back(n);
        
        rowIdx++;
    }
}
