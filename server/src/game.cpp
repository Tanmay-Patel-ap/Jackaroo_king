#include "game.h"

Game::Game(const std::vector<std::string>& playerNames,
           const std::vector<Color>& playerColors)
    : rules_()
{
    for (size_t i = 0; i < playerNames.size(); ++i) {
        auto p = std::make_unique<Player>(static_cast<int>(i), playerColors[i], playerNames[i]);
        playerPtrs_.push_back(p.get());
        players_.push_back(std::move(p));
    }
    deck_ = std::make_unique<Deck>();
    turnManager_ = std::make_unique<TurnManager>(playerPtrs_);
}

void Game::start() {
    dealHands();
}

void Game::dealHands() {
    if (firstDeal_) {
        firstDeal_ = false;
        for (auto& p : players_) {
            p->addToHand(Card::fromId(CardId::Spawn, false));
        }
        for (auto& p : players_) {
            for (int i = 0; i < 3; ++i) {
                p->addToHand(deck_->draw());
            }
        }
    } else {
        for (auto& p : players_) {
            for (int i = 0; i < 4; ++i) {
                p->addToHand(deck_->draw());
            }
        }
    }
}

bool Game::allHandsEmpty() const {
    for (auto& p : players_) {
        if (p->handSize() > 0) return false;
    }
    return true;
}

bool Game::isGameOver() const {
    for (auto& p : players_) {
        if (p->allMarblesAtHome()) return true;
    }
    return false;
}

bool Game::playForceDiscard(int playerIdx, CardId cardPlayed, CardId victimDiscard) {
    Player& p = *players_[playerIdx];

    // Must be +10 or Discard
    if (cardPlayed != CardId::Plus10 && cardPlayed != CardId::Discard) return false;

    // Remove the played card from current player's hand
    p.removeFromHand(cardPlayed);

    int targetIdx = nextPlayerIndex(playerIdx);
    Player& target = *players_[targetIdx];

    target.removeFromHand(victimDiscard);

    deck_->reshuffleDiscard();
    if (allHandsEmpty()) dealHands();

    turnManager_->skipNextTurn();
    turnManager_->nextTurn();
    return true;
}

bool Game::discardCard(int playerIdx, CardId cardId) {
    Player& p = *players_[playerIdx];
    p.removeFromHand(cardId);

    deck_->reshuffleDiscard();
    if (allHandsEmpty()) dealHands();

    turnManager_->nextTurn();
    return true;
}
bool Game::playCard(int playerIdx, int marbleId, CardId cardId, SplitChoice split) {
    Player& p = *players_[playerIdx];
    Card card = Card::fromId(cardId, true);

    Player* opponent = nullptr;
    for (auto& pl : players_) {
        if (pl->id() != playerIdx) {
            opponent = pl.get();
            break;
        }
    }

    // ---- Spawn ----
    if (card.canSpawn() && p.marble(marbleId).state == MarbleState::InGraveyard) {
        if (rules_.isSpawnValid(p)) {
            MoveResult res = rules_.executeSpawn(p, marbleId, board_, card);
            p.removeFromHand(cardId);
            deck_->reshuffleDiscard();
            if (allHandsEmpty()) dealHands();
            if (res.extraTurn) {
                turnManager_->grantExtraTurn();
            } else {
                turnManager_->nextTurn();
            }
            return true;
        }
    }

    // ---- Swap ----
    if (cardId == CardId::Swap) {
        if (opponent) {
            int myId = marbleId;
            int targetId = split.steps1;
            if (rules_.isSwapValid(p, myId, opponent->id(), targetId, board_, *opponent)) {
                rules_.executeSwap(p, myId, opponent->id(), targetId, board_, *opponent);
                p.removeFromHand(cardId);
                if (allHandsEmpty()) dealHands();
                turnManager_->nextTurn();
                return true;
            }
        }
        return false;
    }

    // ---- Normal move ----
    if (p.marble(marbleId).state == MarbleState::OnTrack ||
        p.marble(marbleId).state == MarbleState::InSafeZone ||
        p.marble(marbleId).state == MarbleState::InGraveyard)
    {
        if (!rules_.isMoveValid(p, marbleId, card, split, board_, *opponent)) {
            return false;
        }

        MoveResult res;
        if (card.canSplit()) {
            res = rules_.executeMove(p, marbleId, card, split, board_, *opponent);

            if (split.steps2 > 0) {
                auto ids = p.onTrackMarbleIds();
                for (int id : ids) {
                    if (id != marbleId) {
                        SplitChoice s2{};
                        s2.steps1 = split.steps2;
                        rules_.executeMove(p, id, card, s2, board_, *opponent);
                        break;
                    }
                }
            }
        } else if (cardId == CardId::Plus5 && card.canMoveAny() &&
                   opponent && p.marble(marbleId).color != p.color()) {
            res = rules_.executeMove(*opponent, marbleId, card, split, board_, p);
        } else {
            res = rules_.executeMove(p, marbleId, card, split, board_, *opponent);
        }

        p.removeFromHand(cardId);
        if (allHandsEmpty()) dealHands();

        if (res.extraTurn) {
            turnManager_->grantExtraTurn();
        } else {
            turnManager_->nextTurn();
        }

        if (isGameOver()) {
            gameOver_ = true;
        }

        return true;
    }

    return false;
}
