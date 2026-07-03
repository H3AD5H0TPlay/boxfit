#pragma once
#include <vector>
#include <raylib.h>

enum class Rarity {
    COMMON,
    RARE,
    EPIC,
    LEGENDARY
};

struct Piece {
    int id;
    Color color; // Inventory base color
    int width, height;
    std::vector<std::vector<int>> shape; // 1 for solid, 0 for empty
    
    // Inventory quantities
    int quantity = 1;
    int qtyCommon = 0;
    int qtyRare = 0;
    int qtyEpic = 0;
    int qtyLegendary = 0;
    
    // Solver properties
    Rarity rarity = Rarity::COMMON;

    // Returns a new piece rotated 90 degrees clockwise
    Piece rotate() const;

    // Returns a normalized piece (bounding box minimized)
    Piece normalize() const;

    // Generate all unique rotations of this piece
    std::vector<Piece> generateAllRotations() const;

    bool operator==(const Piece& other) const;
};
