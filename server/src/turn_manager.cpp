#include "turn_manager.h"
#include "player.h"

TurnManager::TurnManager(const std::vector<Player*>& players)
    : players_(players), currentIdx_(0) {}

Player* TurnManager::currentPlayer() const {
    if (players_.empty()) return nullptr;
    return players_[currentIdx_];
}

void TurnManager::nextTurn() {
    if (extraTurn_) {
        // Keep the same player for an extra turn
        extraTurn_ = false;
        return;
    }
    if (skipNext_) {
        skipNext_ = false;
        // Skip the next player in line
        currentIdx_ = (currentIdx_ + 1) % players_.size();
    }
    currentIdx_ = (currentIdx_ + 1) % players_.size();
}

void TurnManager::grantExtraTurn() {
    extraTurn_ = true;
    // Current player keeps the turn — do not advance
}

void TurnManager::skipNextTurn() {
    skipNext_ = true;
}

void TurnManager::skipCurrentPlayerDiscard() {
    // Forces the current player to discard one card
    Player* p = currentPlayer();
    if (p && p->handSize() > 0) {
        p->removeFromHand(p->hand().back().id); // discard last card for now
    }
}
