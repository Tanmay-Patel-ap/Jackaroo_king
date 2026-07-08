#pragma once

#include "types.h"
#include "card.h"
#include "board.h"
#include "player.h"

class RuleEngine {
public:
    RuleEngine();

    // ---- Validation ----
    bool isSpawnValid(const Player& p) const;
    bool isMoveValid(const Player& player, int marbleId,
                     const Card& card, SplitChoice split,
                     const Board& board, const Player& opponent) const;
    bool isSwapValid(const Player& player, int myMarbleId,
                     int targetPlayerId, int targetMarbleId,
                     const Board& board, const Player& targetPlayer) const;

    // ---- Execution ----
    MoveResult executeSpawn(Player& player, int marbleId,
                            Board& board, const Card& card);
    MoveResult executeMove(Player& player, int marbleId,
                           const Card& card, SplitChoice split,
                           Board& board, Player& opponent);
    MoveResult executeSwap(Player& player, int myMarbleId,
                           int targetPlayerId, int targetMarbleId,
                           Board& board, Player& targetPlayer);

private:
    // Forward/backward step logic
    MoveResult applySteps(Player& player, int marbleId, int steps,
                          Board& board, Player& opponent, bool isSplitMove,
                          bool sweepAll = false);

    // Capture helper
    void captureMarble(Board& board, Player& victim, int cellIndex);

    // Block checks
    bool isBlockedByMarble(const Board& board, int from, int steps,
                           const Player& player, const Player& opponent,
                           bool ignoreOpponent = false) const;

    // Safe lane helpers
    bool isOnSafeLane(int trackIndex, Color color) const;

    Color toColor(int colorIdx) const { return static_cast<Color>(colorIdx); }
};
