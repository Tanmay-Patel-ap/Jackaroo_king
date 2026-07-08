#include "rule_engine.h"
#include <cassert>
#include <algorithm>

RuleEngine::RuleEngine() {}

// ---- Validation ----

bool RuleEngine::isSpawnValid(const Player& p) const {
    return p.marblesInGraveyard() > 0;
}

bool RuleEngine::isMoveValid(const Player& player, int marbleId,
                             const Card& card, SplitChoice split,
                             const Board& board, const Player& opponent) const
{
    const Marble& m = player.marble(marbleId);

    // Spawn case
    if (m.state == MarbleState::InGraveyard) {
        if (!card.canSpawn()) return false;
        int entry = Board::entryIndex(player.color());
        if (board.isOccupiedBy(entry, player.id())) return false;
        return true;
    }

    // Must be on track or in safe zone
    if (m.state != MarbleState::OnTrack && m.state != MarbleState::InSafeZone)
        return false;

    // +13 forward sweep ignores ALL marbles for blocking (captures everything in path)
    bool isPlus13Sweep = (card.id == CardId::Plus13 && !card.isBackward());

    // Split-7 validation
    if (card.canSplit()) {
        if (split.steps1 < 0 || split.steps2 < 0) return false;
        if (split.steps1 + split.steps2 != 7) return false;
        if (split.steps1 == 0 && split.steps2 == 0) return false;

        int steps = split.steps1;
        if (steps == 0) return true;

        if (card.isBackward()) return false;

        if (m.state == MarbleState::OnTrack) {
            if (isBlockedByMarble(board, m.trackIndex, steps, player, opponent, false))
                return false;
        }

        if (m.state == MarbleState::OnTrack) {
            int entry = Board::safeLaneEntry(player.color());
            int homeSteps = (entry - m.trackIndex + Board::kTrackSize) % Board::kTrackSize;
            int totalToHome = homeSteps + 4 + 1;
            if (steps > totalToHome) return false;
        } else if (m.state == MarbleState::InSafeZone) {
            if (m.safeZoneStep + steps > 4) return false;
        }

        return true;
    }

    int steps = card.value;
    if (card.isBackward()) {
        steps = -card.value;
    }

    // +5 can move any marble
    if (card.canMoveAny() && m.state == MarbleState::OnTrack) {
    }

    // Blocking check
    if (steps > 0 && m.state == MarbleState::OnTrack) {
        if (isBlockedByMarble(board, m.trackIndex, steps, player, opponent, isPlus13Sweep))
            return false;
    }

    // Exact home check for forward moves
    if (steps > 0) {
        if (m.state == MarbleState::OnTrack) {
            int entry = Board::safeLaneEntry(player.color());
            int homeSteps = (entry - m.trackIndex + Board::kTrackSize) % Board::kTrackSize;
            int totalToHome = homeSteps + 4 + 1;
            if (steps > totalToHome) return false;
        } else if (m.state == MarbleState::InSafeZone) {
            if (m.safeZoneStep + steps > 4) return false;
        }
    }

    if (steps < 0 && m.state != MarbleState::OnTrack) return false;

    return true;
}

bool RuleEngine::isSwapValid(const Player& player, int myMarbleId,
                             int targetPlayerId, int targetMarbleId,
                             const Board& board, const Player& targetPlayer) const
{
    (void)board;
    const Marble& mine = player.marble(myMarbleId);
    const Marble& target = targetPlayer.marble(targetMarbleId);

    if (mine.state != MarbleState::OnTrack) return false;
    if (target.state != MarbleState::OnTrack) return false;
    return true;
}

// ---- Execution ----

MoveResult RuleEngine::executeSpawn(Player& player, int marbleId,
                                    Board& board, const Card& card)
{
    MoveResult res;
    if (!card.canSpawn()) return res;
    if (player.marblesInGraveyard() == 0) return res;

    Marble& m = player.marble(marbleId);
    if (m.state != MarbleState::InGraveyard) return res;

    int entryIdx = Board::entryIndex(player.color());
    m.state = MarbleState::OnTrack;
    m.trackIndex = entryIdx;
    m.safeZoneStep = -1;

    board.placeMarble(entryIdx, player.id(), marbleId);
    return res;
}

MoveResult RuleEngine::executeMove(Player& player, int marbleId,
                                   const Card& card, SplitChoice split,
                                   Board& board, Player& opponent)
{
    MoveResult res;

    if (card.canSplit()) {
        int steps = split.steps1;
        if (steps > 0) {
            res = applySteps(player, marbleId, steps, board, opponent, true);
        }
        return res;
    }

    int steps = card.value;
    if (card.isBackward()) steps = -card.value;

    bool isPlus13Sweep = (card.id == CardId::Plus13 && steps > 0);
    return applySteps(player, marbleId, steps, board, opponent, false, isPlus13Sweep);
}

MoveResult RuleEngine::executeSwap(Player& player, int myMarbleId,
                                   int targetPlayerId, int targetMarbleId,
                                   Board& board, Player& targetPlayer)
{
    MoveResult res;
    Marble& mine = player.marble(myMarbleId);
    Marble& target = targetPlayer.marble(targetMarbleId);

    if (mine.state != MarbleState::OnTrack) return res;
    if (target.state != MarbleState::OnTrack) return res;

    int myIdx = mine.trackIndex;
    int targetIdx = target.trackIndex;

    board.removeMarble(myIdx);
    board.removeMarble(targetIdx);

    mine.trackIndex = targetIdx;
    target.trackIndex = myIdx;

    board.placeMarble(targetIdx, player.id(), myMarbleId);
    board.placeMarble(myIdx, targetPlayer.id(), targetMarbleId);

    return res;
}

// ---- Private helpers ----

MoveResult RuleEngine::applySteps(Player& player, int marbleId, int steps,
                                  Board& board, Player& opponent, bool isSplitMove,
                                  bool sweepAll)
{
    MoveResult res;
    Marble& m = player.marble(marbleId);
    (void)isSplitMove;

    if (steps > 0) {
        if (m.state == MarbleState::OnTrack) {
            int from = m.trackIndex;
            int entry = Board::safeLaneEntry(player.color());
            int distToEntry = (entry - from + Board::kTrackSize) % Board::kTrackSize;

            if (steps <= distToEntry) {
                int targetIdx = board.nextTrackIndex(from, steps);

                // Sweep: capture ALL marbles in path (own, teammate, opponent)
                if (sweepAll) {
                    for (int s = 1; s <= steps; ++s) {
                        int idx = board.nextTrackIndex(from, s);
                        int occPlayer = board.trackCell(idx).occupantPlayerId;
                        if (occPlayer >= 0) {
                            Player* victim = (occPlayer == player.id()) ? &player : &opponent;
                            for (int i = 0; i < 4; ++i) {
                                if (victim->marble(i).trackIndex == idx &&
                                    victim->marble(i).state == MarbleState::OnTrack) {
                                    board.removeMarble(idx);
                                    captureMarble(board, *victim, i);
                                    res.captured = true;
                                    break;
                                }
                            }
                        }
                    }
                } else {
                    // Normal: remove from current cell
                    board.removeMarble(from);

                    // Capture if final cell occupied by opponent
                    int destPlayer = board.trackCell(targetIdx).occupantPlayerId;
                    if (destPlayer >= 0 && destPlayer != player.id()) {
                        Player& victim = (destPlayer == opponent.id()) ? opponent : opponent;
                        for (int i = 0; i < 4; ++i) {
                            if (victim.marble(i).trackIndex == targetIdx &&
                                victim.marble(i).state == MarbleState::OnTrack) {
                                captureMarble(board, victim, i);
                                res.captured = true;
                                break;
                            }
                        }
                    }
                }

                // Place marble (already removed in sweep path via capture)
                if (!sweepAll) {
                    board.placeMarble(targetIdx, player.id(), marbleId);
                }
                m.trackIndex = targetIdx;
            } else {
                int toEntry = distToEntry;

                // Sweep: capture ALL marbles in path (own, teammate, opponent)
                if (sweepAll) {
                    for (int s = 1; s <= toEntry; ++s) {
                        int idx = board.nextTrackIndex(from, s);
                        int occPlayer = board.trackCell(idx).occupantPlayerId;
                        if (occPlayer >= 0) {
                            Player* victim = (occPlayer == player.id()) ? &player : &opponent;
                            for (int i = 0; i < 4; ++i) {
                                if (victim->marble(i).trackIndex == idx &&
                                    victim->marble(i).state == MarbleState::OnTrack) {
                                    board.removeMarble(idx);
                                    captureMarble(board, *victim, i);
                                    res.captured = true;
                                    break;
                                }
                            }
                        }
                    }
                }

                int remaining = steps - distToEntry;
                board.removeMarble(from);

                if (remaining <= 4) {
                    m.state = MarbleState::InSafeZone;
                    m.trackIndex = -1;
                    m.safeZoneStep = remaining - 1;

                    if (m.safeZoneStep >= 4) {
                        m.state = MarbleState::AtHome;
                        m.safeZoneStep = -1;
                        res.reachedHome = true;
                    }
                } else {
                    m.state = MarbleState::AtHome;
                    m.trackIndex = -1;
                    m.safeZoneStep = -1;
                    res.reachedHome = true;
                }
            }
        } else if (m.state == MarbleState::InSafeZone) {
            int newStep = m.safeZoneStep + steps;
            if (newStep >= 4) {
                m.state = MarbleState::AtHome;
                m.safeZoneStep = -1;
                res.reachedHome = true;
            } else {
                m.safeZoneStep = newStep;
            }
        }
    } else if (steps < 0) {
        if (m.state == MarbleState::OnTrack) {
            int from = m.trackIndex;
            int targetIdx = board.prevTrackIndex(from, -steps);
            board.removeMarble(from);
            board.placeMarble(targetIdx, player.id(), marbleId);
            m.trackIndex = targetIdx;
        }
    }

    if (res.captured || res.reachedHome) {
        res.extraTurn = true;
    }

    return res;
}

void RuleEngine::captureMarble(Board& board, Player& victim, int marbleIdx) {
    Marble& m = victim.marble(marbleIdx);
    if (m.state == MarbleState::OnTrack) {
        board.removeMarble(m.trackIndex);
    }
    m.state = MarbleState::InGraveyard;
    m.trackIndex = -1;
    m.safeZoneStep = -1;
}

bool RuleEngine::isBlockedByMarble(const Board& board, int from, int steps,
                                   const Player& player, const Player& opponent,
                                   bool ignoreOpponent) const
{
    int entry = Board::safeLaneEntry(player.color());

    for (int s = 1; s < steps; ++s) {
        int idx = board.nextTrackIndex(from, s);

        if (idx == entry && s < steps) {
            if (!ignoreOpponent) {
                if (board.isOccupiedBy(entry, opponent.id())) return true;
                if (board.isOccupiedBy(entry, player.id())) return true;
            }
            break;
        }

        if (board.isOccupied(idx)) {
            if (ignoreOpponent) {
                // +13 sweep: captures everything in path, no blocking
                continue;
            }
            return true;
        }
    }
    return false;
}

bool RuleEngine::isOnSafeLane(int trackIndex, Color color) const {
    int entry = Board::safeLaneEntry(color);
    return trackIndex == entry;
}
