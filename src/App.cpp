#include "App.h"
#include <iostream>
#include <algorithm>
#include "Logger.h"

App::App() : state(AppState::DESIGN), gridW(8), gridH(8), cellSize(40), solver(8, 8), visualizationMode(true), nextPieceId(1) {
    currentDrawGrid.resize(gridH, std::vector<int>(gridW, 0));
    
    colorPalette = {
        RED, BLUE, GREEN, ORANGE, PURPLE, PINK, YELLOW, LIME,
        SKYBLUE, VIOLET, MAGENTA, MAROON, GOLD, BEIGE, BROWN
    };
}

void App::run() {
    Logger::init();
    LOG("App initializing raylib...");
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1400, 800, "Polyomino Solver DLX");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        if (state == AppState::DESIGN) {
            handleDesignInput();
        } else if (state == AppState::SOLVING) {
            SolverState sState = solver.getState();
            if (sState == SolverState::SOLVED || sState == SolverState::NO_SOLUTION) {
                LOG("Solver finished. State: " + std::to_string((int)sState));
                state = AppState::DONE;
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        drawGrid();
        drawInventory();
        
        // Draw controls
        int btnX = 40;
        int btnY = GetScreenHeight() - 80;
        
        if (state == AppState::DESIGN) {
            DrawText(TextFormat("Grid Width/Height: %dx%d", gridW, gridH), 40, 10, 20, DARKGRAY);
            
            Rectangle wMinus = { 300, 10, 20, 20 };
            DrawRectangleRec(wMinus, LIGHTGRAY); DrawText("-", wMinus.x + 6, wMinus.y + 2, 20, BLACK);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), wMinus)) if (gridW > 1) resizeGrid(gridW - 1, gridH);
            
            Rectangle wPlus = { 330, 10, 20, 20 };
            DrawRectangleRec(wPlus, LIGHTGRAY); DrawText("+", wPlus.x + 4, wPlus.y + 2, 20, BLACK);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), wPlus)) resizeGrid(gridW + 1, gridH);

            Rectangle hMinus = { 370, 10, 20, 20 };
            DrawRectangleRec(hMinus, LIGHTGRAY); DrawText("-", hMinus.x + 6, hMinus.y + 2, 20, BLACK);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), hMinus)) if (gridH > 1) resizeGrid(gridW, gridH - 1);
            
            Rectangle hPlus = { 400, 10, 20, 20 };
            DrawRectangleRec(hPlus, LIGHTGRAY); DrawText("+", hPlus.x + 4, hPlus.y + 2, 20, BLACK);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), hPlus)) resizeGrid(gridW, gridH + 1);

            DrawRectangle(btnX, btnY, 120, 40, LIGHTGRAY);
            DrawText("Save Piece", btnX + 10, btnY + 10, 20, BLACK);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                Vector2 mp = GetMousePosition();
                if (mp.x >= btnX && mp.x <= btnX + 120 && mp.y >= btnY && mp.y <= btnY + 40) {
                    savePiece();
                }
            }
            
            btnX += 140;
            DrawRectangle(btnX, btnY, 120, 40, LIGHTGRAY);
            DrawText("Clear Grid", btnX + 10, btnY + 10, 20, BLACK);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                Vector2 mp = GetMousePosition();
                if (mp.x >= btnX && mp.x <= btnX + 120 && mp.y >= btnY && mp.y <= btnY + 40) {
                    clearDrawGrid();
                }
            }

            btnX += 140;
            DrawRectangle(btnX, btnY, 120, 40, canSolvePuzzle ? GREEN : GRAY);
            DrawText("Solve", btnX + 30, btnY + 10, 20, canSolvePuzzle ? BLACK : DARKGRAY);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsKeyPressed(KEY_ENTER)) {
                Vector2 mp = GetMousePosition();
                if (canSolvePuzzle && ((IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && mp.x >= btnX && mp.x <= btnX + 120 && mp.y >= btnY && mp.y <= btnY + 40) || IsKeyPressed(KEY_ENTER))) {
                    if (IsKeyPressed(KEY_ENTER)) LOG("Solve button pressed (Enter)");
                    std::vector<Piece> expanded;
                    int nextExpId = 1;
                    activeRarities.clear();
                    for (const auto& p : inventory) {
                        for (int k = 0; k < p.qtyCommon; ++k) { Piece exp = p; exp.id = nextExpId++; exp.rarity = Rarity::COMMON; activeRarities[exp.id] = exp.rarity; expanded.push_back(exp); }
                        for (int k = 0; k < p.qtyRare; ++k) { Piece exp = p; exp.id = nextExpId++; exp.rarity = Rarity::RARE; activeRarities[exp.id] = exp.rarity; expanded.push_back(exp); }
                        for (int k = 0; k < p.qtyEpic; ++k) { Piece exp = p; exp.id = nextExpId++; exp.rarity = Rarity::EPIC; activeRarities[exp.id] = exp.rarity; expanded.push_back(exp); }
                        for (int k = 0; k < p.qtyLegendary; ++k) { Piece exp = p; exp.id = nextExpId++; exp.rarity = Rarity::LEGENDARY; activeRarities[exp.id] = exp.rarity; expanded.push_back(exp); }
                    }
                    LOG("Expanded inventory size: " + std::to_string(expanded.size()));
                    solver.setup(expanded);
                    solver.startSolve(visualizationMode);
                    state = AppState::SOLVING;
                }
            }
            
            // Visualization toggle
            btnX += 140;
            Color btnColor = visualizationMode ? LIME : LIGHTGRAY;
            DrawRectangle(btnX, btnY, 200, 40, btnColor);
            DrawText(TextFormat("Visual Mode: %s", visualizationMode ? "ON" : "OFF"), btnX + 10, btnY + 10, 20, BLACK);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                Vector2 mp = GetMousePosition();
                if (mp.x >= btnX && mp.x <= btnX + 200 && mp.y >= btnY && mp.y <= btnY + 40) {
                    visualizationMode = !visualizationMode;
                }
            }
            
            // Clear Inventory
            btnX += 220;
            DrawRectangle(btnX, btnY, 150, 40, RED);
            DrawText("Clear Pieces", btnX + 10, btnY + 10, 20, WHITE);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                Vector2 mp = GetMousePosition();
                if (mp.x >= btnX && mp.x <= btnX + 150 && mp.y >= btnY && mp.y <= btnY + 40) {
                    inventory.clear();
                    nextPieceId = 1;
                }
            }
            
        } else if (state == AppState::SOLVING) {
            DrawText("Solving...", 40, 500, 30, RED);
            
            // Allow canceling
            DrawRectangle(200, 500, 120, 40, LIGHTGRAY);
            DrawText("Cancel", 220, 510, 20, BLACK);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                Vector2 mp = GetMousePosition();
                if (mp.x >= 200 && mp.x <= 320 && mp.y >= 500 && mp.y <= 540) {
                    solver.stopSolve();
                    state = AppState::DESIGN;
                }
            }
        } else if (state == AppState::DONE) {
            SolverState sState = solver.getState();
            if (sState == SolverState::SOLVED) {
                DrawText(TextFormat("Solved in %.2fs!", solver.getSolveTime()), 40, btnY, 30, GREEN);
            } else {
                DrawText(TextFormat("No Solution (%.2fs)", solver.getSolveTime()), 40, btnY, 30, RED);
            }
            
            DrawRectangle(400, btnY, 120, 40, LIGHTGRAY);
            DrawText("Back", 430, btnY + 10, 20, BLACK);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                Vector2 mp = GetMousePosition();
                if (mp.x >= 400 && mp.x <= 520 && mp.y >= btnY && mp.y <= btnY + 40) {
                    state = AppState::DESIGN;
                    clearDrawGrid();
                }
            }
        }

        EndDrawing();
    }

    solver.stopSolve();
    CloseWindow();
}

void App::handleDesignInput() {
    int offsetX = 40;
    int offsetY = 40;
    
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        Vector2 mp = GetMousePosition();
        if (mp.x >= offsetX && mp.x < offsetX + gridW * cellSize &&
            mp.y >= offsetY && mp.y < offsetY + gridH * cellSize) {
            int cx = ((int)mp.x - offsetX) / cellSize;
            int cy = ((int)mp.y - offsetY) / cellSize;
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                currentDrawGrid[cy][cx] = !currentDrawGrid[cy][cx];
            } else if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
                // Allows dragging to paint
                currentDrawGrid[cy][cx] = 1;
            }
        }
    }
}

void App::savePiece() {
    Piece p;
    p.id = nextPieceId;
    p.color = colorPalette[(nextPieceId - 1) % colorPalette.size()];
    p.width = gridW;
    p.height = gridH;
    p.shape = currentDrawGrid;
    
    p = p.normalize();
    if (p.width > 0 && p.height > 0) { // Not empty
        // Check for duplicates (accounting for rotations)
        bool found = false;
        auto rots = p.generateAllRotations();
        for (auto& existing : inventory) {
            for (const auto& r : rots) {
                if (existing == r) {
                    existing.quantity++;
                    found = true;
                    break;
                }
            }
            if (found) break;
        }
        if (!found) {
            inventory.push_back(p);
            nextPieceId++;
        }
        clearDrawGrid();
    }
}

void App::clearDrawGrid() {
    for (int y = 0; y < gridH; ++y)
        for (int x = 0; x < gridW; ++x)
            currentDrawGrid[y][x] = 0;
}

void App::resizeGrid(int w, int h) {
    gridW = w;
    gridH = h;
    currentDrawGrid.resize(gridH);
    for (auto& row : currentDrawGrid) row.resize(gridW, 0);
    clearDrawGrid();
    solver.setGridSize(gridW, gridH);
}

void App::drawGrid() {
    int offsetX = 40;
    int offsetY = 40;
    
    std::vector<std::vector<int>> gridToDraw;
    if (state == AppState::DESIGN) {
        gridToDraw = currentDrawGrid;
    } else {
        gridToDraw = solver.getCurrentGrid(); // Thread safe copy
    }

    for (int y = 0; y < gridH; ++y) {
        for (int x = 0; x < gridW; ++x) {
            Rectangle rect = { (float)(offsetX + x * cellSize), (float)(offsetY + y * cellSize), (float)cellSize, (float)cellSize };
            
            Color c = LIGHTGRAY;
            int pid = gridToDraw[y][x];
            if (state == AppState::DESIGN && pid == 1) {
                c = DARKGRAY;
            } else if (state != AppState::DESIGN && pid > 0) {
                if (activeRarities.count(pid)) {
                    Rarity r = activeRarities[pid];
                    if (r == Rarity::COMMON) c = GREEN;
                    else if (r == Rarity::RARE) c = BLUE;
                    else if (r == Rarity::EPIC) c = PURPLE;
                    else if (r == Rarity::LEGENDARY) c = ORANGE;
                }
            }
            
            DrawRectangleRec(rect, c);
            DrawRectangleLinesEx(rect, 1.0f, Fade(BLACK, 0.2f)); // Faint inner lines
        }
    }

    // Draw thick borders
    for (int y = 0; y < gridH; ++y) {
        for (int x = 0; x < gridW; ++x) {
            int pid = gridToDraw[y][x];
            if (pid > 0) {
                int px = offsetX + x * cellSize;
                int py = offsetY + y * cellSize;
                if (y == 0 || gridToDraw[y-1][x] != pid) DrawLineEx({(float)px, (float)py}, {(float)(px + cellSize), (float)py}, 4.0f, BLACK);
                if (y == gridH - 1 || gridToDraw[y+1][x] != pid) DrawLineEx({(float)px, (float)(py + cellSize)}, {(float)(px + cellSize), (float)(py + cellSize)}, 4.0f, BLACK);
                if (x == 0 || gridToDraw[y][x-1] != pid) DrawLineEx({(float)px, (float)py}, {(float)px, (float)(py + cellSize)}, 4.0f, BLACK);
                if (x == gridW - 1 || gridToDraw[y][x+1] != pid) DrawLineEx({(float)(px + cellSize), (float)py}, {(float)(px + cellSize), (float)(py + cellSize)}, 4.0f, BLACK);
            }
        }
    }
}

void App::drawInventory() {
    int startX = 600;
    int startY = 40;
    int cellSizeSmall = 25;
    
    DrawText("Piece Inventory", startX, startY, 25, DARKGRAY);
    startY += 40;
    
    if (state == AppState::DESIGN) {
        float wheel = GetMouseWheelMove();
        inventoryScrollY += (int)(wheel * 30.0f);
        if (inventoryScrollY > 0) inventoryScrollY = 0;
    }
    
    int cx = startX;
    int cy = startY + inventoryScrollY;
    
    BeginScissorMode(startX, startY, GetScreenWidth() - startX, GetScreenHeight() - startY);
    
    bool canSolve = true;
    for (size_t i = 0; i < inventory.size(); ++i) {
        Piece& p = inventory[i];
        int pieceDrawHeight = (p.height > 2 ? p.height : 2) * cellSizeSmall; 
        
        for (int y = 0; y < p.height; ++y) {
            for (int x = 0; x < p.width; ++x) {
                if (p.shape[y][x]) {
                    Rectangle rect = { (float)(cx + x * cellSizeSmall), (float)(cy + y * cellSizeSmall), (float)cellSizeSmall, (float)cellSizeSmall };
                    DrawRectangleRec(rect, LIGHTGRAY);
                    DrawRectangleLinesEx(rect, 1.0f, BLACK);
                }
            }
        }
        
        int textX = cx + p.width * cellSizeSmall + 20;
        
        // Total Limit Control
        DrawText(TextFormat("Total: %d", p.quantity), textX, cy, 20, BLACK);
        if (state == AppState::DESIGN) {
            Rectangle minusBtn = { (float)textX, (float)(cy + 25), 25, 25 };
            DrawRectangleRec(minusBtn, LIGHTGRAY); DrawText("-", minusBtn.x + 8, minusBtn.y + 4, 20, BLACK);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), minusBtn) && p.quantity > 1) p.quantity--;
            
            Rectangle plusBtn = { (float)(textX + 30), (float)(cy + 25), 25, 25 };
            DrawRectangleRec(plusBtn, LIGHTGRAY); DrawText("+", plusBtn.x + 6, plusBtn.y + 4, 20, BLACK);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), plusBtn)) p.quantity++;
        }
        
        // Rarity Controls Helper
        auto drawRarityCtrl = [&](int rx, const char* lbl, Color col, int& val) {
            DrawRectangle(rx, cy, 20, 20, col);
            DrawText(lbl, rx + 25, cy + 4, 15, DARKGRAY);
            DrawText(TextFormat("%d", val), rx + 15, cy + 25, 20, BLACK);
            if (state == AppState::DESIGN) {
                Rectangle mBtn = { (float)rx, (float)(cy + 50), 20, 20 };
                DrawRectangleRec(mBtn, LIGHTGRAY); DrawText("-", mBtn.x + 6, mBtn.y + 2, 15, BLACK);
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), mBtn) && val > 0) val--;
                
                Rectangle pBtn = { (float)(rx + 25), (float)(cy + 50), 20, 20 };
                DrawRectangleRec(pBtn, LIGHTGRAY); DrawText("+", pBtn.x + 6, pBtn.y + 2, 15, BLACK);
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), pBtn)) val++;
            }
        };
        
        int rx = textX + 80;
        drawRarityCtrl(rx, "COM", GREEN, p.qtyCommon);
        drawRarityCtrl(rx + 60, "RAR", BLUE, p.qtyRare);
        drawRarityCtrl(rx + 120, "EPI", PURPLE, p.qtyEpic);
        drawRarityCtrl(rx + 180, "LEG", ORANGE, p.qtyLegendary);
        
        int sum = p.qtyCommon + p.qtyRare + p.qtyEpic + p.qtyLegendary;
        if (sum != p.quantity) {
            DrawText(TextFormat("Err: Sum is %d", sum), textX, cy + 80, 20, RED);
            canSolve = false;
        } else {
            DrawText("OK", textX, cy + 80, 20, DARKGREEN);
        }
        
        if (state == AppState::DESIGN) {
            Rectangle delBtn = { (float)(rx + 240), (float)cy, 25, 25 };
            DrawRectangleRec(delBtn, RED);
            DrawText("X", delBtn.x + 6, delBtn.y + 4, 20, WHITE);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), delBtn)) {
                inventory.erase(inventory.begin() + i);
                i--;
                continue;
            }
        }
        
        cy += pieceDrawHeight + 80; // Extra height for controls
    }
    EndScissorMode();
    this->canSolvePuzzle = canSolve; // Store for run()
}
