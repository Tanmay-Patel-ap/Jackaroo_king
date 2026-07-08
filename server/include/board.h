#pragma once

#include "types.h"
#include "position.h"
#include "marble.h"
#include <vector>
#include <array>
#include <optional>

struct Cell {
    CellType type = CellType::Normal;
    Position pos;
    Color    safeColor = Color::Blue;   // meaningful for SafeZone/SafeSq
    int      occupantMarbleId = -1;     // marble owner id or -1
    int      occupantPlayerId = -1;
};

class Board {
public:
    static constexpr int kTrackSize = 77;  // 0-76 circular

    Board();

    // Track access
    const Cell& trackCell(int index) const;
    Cell&       trackCell(int index);

    // Safe lane access (4 cells per color)
    const Cell& safeCell(Color color, int step) const; // step 0-3
    Cell&       safeCell(Color color, int step);

    // Home cells (one per color, final destination)
    const Cell& homeCell(Color color) const;
    Cell&       homeCell(Color color);

    // Entry points (track index where a color spawns)
    static int entryIndex(Color color);

    // The track index where a color leaves the loop to enter its safe lane
    static int safeLaneEntry(Color color);

    // Advance along track (handles wrap-around)
    int nextTrackIndex(int from, int steps) const;

    // Moves backwards along track
    int prevTrackIndex(int from, int steps) const;

    // Marble management on cells
    void placeMarble(int cellIndex, int playerId, int marbleId);
    void removeMarble(int cellIndex);
    bool isOccupied(int cellIndex) const;
    bool isOccupiedBy(int cellIndex, int playerId) const;

    // Check if any marble is between two track indices (exclusive of to)
    bool hasMarbleBetween(int from, int to, int steps) const;

private:
    void initTrack();
    void initSafeLanes();
    void initHomeCells();

    std::array<Cell, kTrackSize> track_;
    std::array<std::array<Cell, 4>, 4> safeLanes_; // [color][step]
    std::array<Cell, 4> homeCells_;
};
