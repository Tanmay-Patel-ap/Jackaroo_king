#pragma once

#include "types.h"
#include "card.h"
#include <vector>

class Player;

class TurnManager {
public:
    TurnManager(const std::vector<Player*>& players);

    Player* currentPlayer() const;
    int currentPlayerIndex() const { return currentIdx_; }
    void nextTurn();
    void grantExtraTurn();   // combo: same player goes again
    void skipNextTurn();     // +10 turn-end in Complex
    void skipCurrentPlayerDiscard(); // force discard of one card
    bool isExtraTurn() const { return extraTurn_; }

    const std::vector<Player*>& playerOrder() const { return players_; }

private:
    std::vector<Player*> players_;
    int currentIdx_ = 0;
    bool extraTurn_ = false;
    bool skipNext_ = false;
};
