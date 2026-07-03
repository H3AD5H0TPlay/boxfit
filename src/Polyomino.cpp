#include "Polyomino.h"
#include <algorithm>

Piece Piece::rotate() const {
    Piece p;
    p.id = id;
    p.color = color;
    p.quantity = quantity;
    p.qtyCommon = qtyCommon;
    p.qtyRare = qtyRare;
    p.qtyEpic = qtyEpic;
    p.qtyLegendary = qtyLegendary;
    p.rarity = rarity;
    p.width = height;
    p.height = width;
    p.shape.resize(p.height, std::vector<int>(p.width, 0));

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            p.shape[x][height - 1 - y] = shape[y][x];
        }
    }
    return p;
}

Piece Piece::normalize() const {
    int minX = width, minY = height, maxX = -1, maxY = -1;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (shape[y][x]) {
                if (x < minX) minX = x;
                if (y < minY) minY = y;
                if (x > maxX) maxX = x;
                if (y > maxY) maxY = y;
            }
        }
    }

    if (minX > maxX || minY > maxY) return *this; // Empty

    Piece p;
    p.id = id;
    p.color = color;
    p.quantity = quantity;
    p.qtyCommon = qtyCommon;
    p.qtyRare = qtyRare;
    p.qtyEpic = qtyEpic;
    p.qtyLegendary = qtyLegendary;
    p.rarity = rarity;
    p.width = maxX - minX + 1;
    p.height = maxY - minY + 1;
    p.shape.resize(p.height, std::vector<int>(p.width, 0));

    for (int y = 0; y < p.height; ++y) {
        for (int x = 0; x < p.width; ++x) {
            p.shape[y][x] = shape[minY + y][minX + x];
        }
    }
    return p;
}

bool Piece::operator==(const Piece& other) const {
    if (width != other.width || height != other.height) return false;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (shape[y][x] != other.shape[y][x]) return false;
        }
    }
    return true;
}

std::vector<Piece> Piece::generateAllRotations() const {
    std::vector<Piece> rotations;
    Piece current = this->normalize();
    rotations.push_back(current);

    for (int i = 0; i < 3; ++i) {
        current = current.rotate().normalize();
        bool isUnique = true;
        for (const auto& r : rotations) {
            if (current == r) {
                isUnique = false;
                break;
            }
        }
        if (isUnique) {
            rotations.push_back(current);
        }
    }
    return rotations;
}
