#pragma once

struct Position {
    int x = 0;
    int y = 0;

    bool operator==(const Position& o) const { return x == o.x && y == o.y; }
    bool operator!=(const Position& o) const { return !(*this == o); }
};
