#pragma once

#include "types.h"
#include "board.h"
#include "deck.h"
#include "player.h"
#include "rule_engine.h"
#include "turn_manager.h"
#include <memory>
#include <vector>

class Game {
public:
    Game(const std::vector<std::string>& playerNames, const std::vector<Color>& playerColors);

    void start();

    // Access
    Board& board() { return board_; }
    Deck& deck() { return *deck_; }
    Player& player(int idx) { return *players_[idx]; }
    const Player& player(int idx) const { return *players_[idx]; }
    TurnManager& turnManager() { return *turnManager_; }
    RuleEngine& rules() { return rules_; }
    int playerCount() const { return static_cast<int>(players_.size()); }
    bool isGameOver() const;
    bool allHandsEmpty() const;
    int nextPlayerIndex(int currentIdx) const { return (currentIdx + 1) % players_.size(); }

    // Turn logic
    bool playCard(int playerIdx, int marbleId, CardId cardId, SplitChoice split);
    bool playForceDiscard(int playerIdx, CardId cardPlayed, CardId victimDiscard);
    bool discardCard(int playerIdx, CardId cardId);

private:
    Board board_;
    std::unique_ptr<Deck> deck_;
    std::vector<std::unique_ptr<Player>> players_;
    std::vector<Player*> playerPtrs_;
    RuleEngine rules_;
    std::unique_ptr<TurnManager> turnManager_;
    bool gameOver_ = false;
    bool firstDeal_ = true;

    void dealHands();
};
