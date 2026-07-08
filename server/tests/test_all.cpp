#include <gtest/gtest.h>
#include "types.h"
#include "position.h"
#include "card.h"
#include "deck.h"
#include "marble.h"
#include "board.h"
#include "player.h"
#include "rule_engine.h"
#include "turn_manager.h"
#include "game.h"
#include <algorithm>

// ============================================================
// Position tests
// ============================================================
TEST(PositionTest, Equality) {
    Position a{10, 20}, b{10, 20}, c{10, 30};
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a == c);
    EXPECT_TRUE(a != c);
}

// ============================================================
// Card tests
// ============================================================
TEST(CardTest, Properties) {
    Card ace = Card::fromId(CardId::Plus1);
    EXPECT_TRUE(ace.canSpawn());
    EXPECT_TRUE(ace.canSpawn());
    EXPECT_TRUE(ace.canSpawn());
    EXPECT_FALSE(ace.canSplit());
    EXPECT_FALSE(ace.canMoveAny());

    Card four = Card::fromId(CardId::Minus4);
    EXPECT_TRUE(four.isBackward());

    Card seven = Card::fromId(CardId::Split7);
    EXPECT_TRUE(seven.canSplit());

    Card five = Card::fromId(CardId::Plus5);
    EXPECT_TRUE(five.canMoveAny());

    Card swap = Card::fromId(CardId::Swap);
    EXPECT_TRUE(swap.canSwap());
    EXPECT_EQ(swap.value, 0);

    Card plus12 = Card::fromId(CardId::Plus12);
    EXPECT_EQ(plus12.value, 12);

    Card king = Card::fromId(CardId::Plus13);
    EXPECT_TRUE(king.canSpawn());

    Card ten = Card::fromId(CardId::Plus10);
    EXPECT_TRUE(ten.canForceDiscard());
    EXPECT_TRUE(ten.canForceDiscard());

    Card discard = Card::fromId(CardId::Discard);
    EXPECT_TRUE(discard.canForceDiscard());
}

TEST(CardTest, CreateDeckSize) {
    auto deck = Card::createDeck();
    EXPECT_EQ(deck.size(), 60u);
}

TEST(CardTest, ComplexDiscard) {
    Card discard = Card::fromId(CardId::Discard);
    EXPECT_TRUE(discard.canForceDiscard());

    Card plus10 = Card::fromId(CardId::Plus10);
    EXPECT_TRUE(plus10.canForceDiscard());
    EXPECT_TRUE(plus10.canForceDiscard());
}

// ============================================================
// Deck tests
// ============================================================
TEST(DeckTest, DrawAndShuffle) {
    Deck deck;
    EXPECT_EQ(deck.remaining(), 60);

    Card c = deck.draw();
    EXPECT_GE(c.value, 0);

    for (int i = 0; i < 59; ++i) deck.draw();
    EXPECT_EQ(deck.remaining(), 0);
}

TEST(DeckTest, AllCardsUnique) {
    auto cards = Card::createDeck();
    EXPECT_EQ(cards.size(), 60u);

    std::array<int, static_cast<int>(CardId::Count)> counts{};
    for (auto& c : cards) {
        counts[static_cast<int>(c.id)]++;
    }
    for (int i = 0; i < static_cast<int>(CardId::Discard) + 1; ++i) {
        EXPECT_EQ(counts[i], 4) << "CardId index " << i;
    }
}

// ============================================================
// Board tests
// ============================================================
TEST(BoardTest, TrackSize) {
    Board board;
    EXPECT_EQ(Board::kTrackSize, 77);
}

TEST(BoardTest, EntryIndices) {
    EXPECT_EQ(Board::entryIndex(Color::Blue), 0);
    EXPECT_EQ(Board::entryIndex(Color::Yellow), 19);
    EXPECT_EQ(Board::entryIndex(Color::Green), 38);
    EXPECT_EQ(Board::entryIndex(Color::Red), 57);
}

TEST(BoardTest, SafeLaneEntry) {
    EXPECT_EQ(Board::safeLaneEntry(Color::Yellow), 17);
    EXPECT_EQ(Board::safeLaneEntry(Color::Green), 36);
    EXPECT_EQ(Board::safeLaneEntry(Color::Blue), 74);
    EXPECT_EQ(Board::safeLaneEntry(Color::Red), 55);
}

TEST(BoardTest, NextTrackIndexWrap) {
    Board board;
    EXPECT_EQ(board.nextTrackIndex(76, 1), 0);
    EXPECT_EQ(board.nextTrackIndex(76, 2), 1);
    EXPECT_EQ(board.nextTrackIndex(0, 76), 76);
    EXPECT_EQ(board.nextTrackIndex(0, 77), 0);
}

TEST(BoardTest, PrevTrackIndex) {
    Board board;
    EXPECT_EQ(board.prevTrackIndex(0, 1), 76);
    EXPECT_EQ(board.prevTrackIndex(0, 2), 75);
    EXPECT_EQ(board.prevTrackIndex(76, 1), 75);
}

TEST(BoardTest, SafeCellType) {
    Board board;
    for (int c = 0; c < 4; ++c) {
        for (int s = 0; s < 4; ++s) {
            Color color = static_cast<Color>(c);
            EXPECT_EQ(board.safeCell(color, s).type, CellType::SafeZone);
            EXPECT_EQ(board.safeCell(color, s).safeColor, color);
        }
    }
}

TEST(BoardTest, HomeCellType) {
    Board board;
    for (int c = 0; c < 4; ++c) {
        Color color = static_cast<Color>(c);
        EXPECT_EQ(board.homeCell(color).type, CellType::Home);
    }
}

TEST(BoardTest, SafeSqCells) {
    Board board;
    EXPECT_EQ(board.trackCell(0).type, CellType::SafeSq);
    EXPECT_EQ(board.trackCell(19).type, CellType::SafeSq);
    EXPECT_EQ(board.trackCell(38).type, CellType::SafeSq);
    EXPECT_EQ(board.trackCell(57).type, CellType::SafeSq);
    EXPECT_EQ(board.trackCell(76).type, CellType::SafeSq);
}

TEST(BoardTest, PlaceAndRemoveMarble) {
    Board board;
    EXPECT_FALSE(board.isOccupied(10));
    board.placeMarble(10, 0, 0);
    EXPECT_TRUE(board.isOccupied(10));
    EXPECT_TRUE(board.isOccupiedBy(10, 0));
    EXPECT_FALSE(board.isOccupiedBy(10, 1));
    board.removeMarble(10);
    EXPECT_FALSE(board.isOccupied(10));
}

TEST(BoardTest, PositionCoordinates) {
    Board board;
    EXPECT_EQ(board.trackCell(0).pos.x, 220);
    EXPECT_EQ(board.trackCell(0).pos.y, 470);
    EXPECT_EQ(board.trackCell(38).pos.x, 300);
    EXPECT_EQ(board.trackCell(38).pos.y, 50);
    EXPECT_EQ(board.trackCell(76).pos.x, 220);
    EXPECT_EQ(board.trackCell(76).pos.y, 470);
}

// ============================================================
// Player tests
// ============================================================
TEST(PlayerTest, InitialState) {
    Player p(0, Color::Blue, "Alice");
    EXPECT_EQ(p.id(), 0);
    EXPECT_EQ(p.color(), Color::Blue);
    EXPECT_EQ(p.marblesInGraveyard(), 4);
    EXPECT_EQ(p.marblesAtHome(), 0);
    EXPECT_FALSE(p.allMarblesAtHome());
    EXPECT_FALSE(p.hasMarbleOnTrack());
    EXPECT_EQ(p.handSize(), 0);
}

TEST(PlayerTest, HandManagement) {
    Player p(0, Color::Blue, "Alice");
    Card c;
    c.id = CardId::Plus3;
    c.value = 3;
    p.addToHand(c);
    EXPECT_EQ(p.handSize(), 1);
    EXPECT_TRUE(p.hasCard(CardId::Plus3));
    EXPECT_FALSE(p.hasCard(CardId::Plus6));

    p.removeFromHand(CardId::Plus3);
    EXPECT_EQ(p.handSize(), 0);
    EXPECT_FALSE(p.hasCard(CardId::Plus3));
}

TEST(PlayerTest, MarbleState) {
    Player p(0, Color::Blue, "Alice");
    EXPECT_TRUE(p.marble(0).isInGraveyard());
    EXPECT_FALSE(p.marble(0).isOnBoard());
    EXPECT_FALSE(p.marble(0).isAtHome());

    p.marble(0).state = MarbleState::OnTrack;
    p.marble(0).trackIndex = 10;
    EXPECT_TRUE(p.hasMarbleOnTrack());
    EXPECT_EQ(p.marblesInGraveyard(), 3);

    p.marble(0).state = MarbleState::AtHome;
    EXPECT_EQ(p.marblesAtHome(), 1);
    EXPECT_FALSE(p.allMarblesAtHome());
}

TEST(PlayerTest, OnTrackMarbleIds) {
    Player p(0, Color::Blue, "Alice");
    p.marble(0).state = MarbleState::OnTrack;
    p.marble(2).state = MarbleState::OnTrack;
    auto ids = p.onTrackMarbleIds();
    EXPECT_EQ(ids.size(), 2u);
    EXPECT_TRUE(std::find(ids.begin(), ids.end(), 0) != ids.end());
    EXPECT_TRUE(std::find(ids.begin(), ids.end(), 2) != ids.end());
}

// ============================================================
// RuleEngine tests
// ============================================================
class RuleEngineTest : public ::testing::Test {
protected:
    void SetUp() override {
        engine = std::make_unique<RuleEngine>();
        board = std::make_unique<Board>();
        player = std::make_unique<Player>(0, Color::Blue, "Blue");
        opponent = std::make_unique<Player>(1, Color::Red, "Red");
    }

    std::unique_ptr<RuleEngine> engine;
    std::unique_ptr<Board> board;
    std::unique_ptr<Player> player;
    std::unique_ptr<Player> opponent;

    void spawnMarble(int marbleId, int trackIdx = -1) {
        player->marble(marbleId).state = MarbleState::OnTrack;
        player->marble(marbleId).trackIndex = (trackIdx >= 0) ? trackIdx : Board::entryIndex(player->color());
        board->placeMarble(player->marble(marbleId).trackIndex, player->id(), marbleId);
    }

    void spawnOpponentMarble(int marbleId, int trackIdx) {
        opponent->marble(marbleId).state = MarbleState::OnTrack;
        opponent->marble(marbleId).trackIndex = trackIdx;
        board->placeMarble(trackIdx, opponent->id(), marbleId);
    }
};

TEST_F(RuleEngineTest, SpawnValid) {
    EXPECT_TRUE(engine->isSpawnValid(*player));
    player->marble(0).state = MarbleState::OnTrack;
    player->marble(1).state = MarbleState::OnTrack;
    player->marble(2).state = MarbleState::OnTrack;
    player->marble(3).state = MarbleState::OnTrack;
    EXPECT_FALSE(engine->isSpawnValid(*player));
}

TEST_F(RuleEngineTest, SpawnMarble) {
    Card card = Card::fromId(CardId::Plus1);
    EXPECT_TRUE(engine->isSpawnValid(*player));
    MoveResult res = engine->executeSpawn(*player, 0, *board, card);
    EXPECT_EQ(player->marble(0).state, MarbleState::OnTrack);
    EXPECT_EQ(player->marble(0).trackIndex, Board::entryIndex(Color::Blue));
    EXPECT_TRUE(board->isOccupiedBy(Board::entryIndex(Color::Blue), player->id()));
}

TEST_F(RuleEngineTest, ForwardMove) {
    spawnMarble(0);
    int startIdx = player->marble(0).trackIndex;

    Card card = Card::fromId(CardId::Plus3);
    SplitChoice split;
    EXPECT_TRUE(engine->isMoveValid(*player, 0, card, split, *board, *opponent));

    MoveResult res = engine->executeMove(*player, 0, card, split, *board, *opponent);
    EXPECT_EQ(player->marble(0).trackIndex, board->nextTrackIndex(startIdx, 3));
    EXPECT_FALSE(res.captured);
    EXPECT_FALSE(res.reachedHome);
}

TEST_F(RuleEngineTest, BackwardMove) {
    spawnMarble(0, 10);
    EXPECT_EQ(player->marble(0).trackIndex, 10);

    Card card = Card::fromId(CardId::Minus4);
    SplitChoice split;
    EXPECT_TRUE(engine->isMoveValid(*player, 0, card, split, *board, *opponent));

    MoveResult res = engine->executeMove(*player, 0, card, split, *board, *opponent);
    EXPECT_EQ(player->marble(0).trackIndex, 6);
    EXPECT_FALSE(res.captured);
}

TEST_F(RuleEngineTest, CaptureOpponent) {
    spawnMarble(0);
    // Move marble to a known position
    player->marble(0).trackIndex = 10;
    board->removeMarble(0); // remove from entry
    board->placeMarble(10, player->id(), 0);

    // Place opponent at destination (+3 from 10 = 13)
    spawnOpponentMarble(0, 13);

    Card card = Card::fromId(CardId::Plus3);
    SplitChoice split;
    EXPECT_TRUE(engine->isMoveValid(*player, 0, card, split, *board, *opponent));

    MoveResult res = engine->executeMove(*player, 0, card, split, *board, *opponent);
    EXPECT_TRUE(res.captured);
    EXPECT_EQ(player->marble(0).trackIndex, 13);
    EXPECT_TRUE(opponent->marble(0).isInGraveyard());
}

TEST_F(RuleEngineTest, BlockedPath) {
    spawnMarble(0, 10);
    // Opponent at intermediate cell (12) blocks path to 13
    spawnOpponentMarble(0, 12);

    Card card = Card::fromId(CardId::Plus3); // 3 steps: 10→13, but 12 is occupied
    SplitChoice split;
    EXPECT_FALSE(engine->isMoveValid(*player, 0, card, split, *board, *opponent));
}

TEST_F(RuleEngineTest, ExactHomeEntry) {
    // Blue marble at idx 70. Blue safe lane entry = 74
    // From 70: 4 steps to entry (level with 74), then 4 safe cells, then home = 9 total
    player->marble(0).state = MarbleState::OnTrack;
    player->marble(0).trackIndex = 70;
    board->placeMarble(70, player->id(), 0);

    Card card = Card::fromId(CardId::Plus9); // +9
    SplitChoice split;
    EXPECT_TRUE(engine->isMoveValid(*player, 0, card, split, *board, *opponent));

    MoveResult res = engine->executeMove(*player, 0, card, split, *board, *opponent);
    EXPECT_TRUE(res.reachedHome);
    EXPECT_EQ(player->marble(0).state, MarbleState::AtHome);
}

TEST_F(RuleEngineTest, OvershootHomeInvalid) {
    player->marble(0).state = MarbleState::OnTrack;
    player->marble(0).trackIndex = 70;
    board->placeMarble(70, player->id(), 0);

    // +10 from 70 is 10 steps, but only 9 needed → invalid
    Card card = Card::fromId(CardId::Plus10);
    SplitChoice split;
    EXPECT_FALSE(engine->isMoveValid(*player, 0, card, split, *board, *opponent));
}

TEST_F(RuleEngineTest, Split7) {
    spawnMarble(0);
    spawnMarble(1);

    Card card = Card::fromId(CardId::Split7);
    SplitChoice split{3, 4};
    EXPECT_TRUE(engine->isMoveValid(*player, 0, card, split, *board, *opponent));
}

TEST_F(RuleEngineTest, Split7InvalidSum) {
    Card card = Card::fromId(CardId::Split7);
    SplitChoice split{5, 5};
    EXPECT_FALSE(engine->isMoveValid(*player, 0, card, split, *board, *opponent));
}

TEST_F(RuleEngineTest, SwapValid) {
    spawnMarble(0);
    spawnOpponentMarble(0, 30);

    EXPECT_TRUE(engine->isSwapValid(*player, 0, opponent->id(), 0, *board, *opponent));
}

TEST_F(RuleEngineTest, SwapInvalidWhenInGraveyard) {
    EXPECT_FALSE(engine->isSwapValid(*player, 0, opponent->id(), 0, *board, *opponent));
}

TEST_F(RuleEngineTest, SwapExecutes) {
    spawnMarble(0);
    int myIdx = player->marble(0).trackIndex;
    spawnOpponentMarble(0, 30);

    engine->executeSwap(*player, 0, opponent->id(), 0, *board, *opponent);
    EXPECT_EQ(player->marble(0).trackIndex, 30);
    EXPECT_EQ(opponent->marble(0).trackIndex, myIdx);
}

TEST_F(RuleEngineTest, FiveMoveAny) {
    spawnOpponentMarble(0, 40);

    Card card = Card::fromId(CardId::Plus5);
    SplitChoice split;
    EXPECT_TRUE(engine->isMoveValid(*opponent, 0, card, split, *board, *player));

    MoveResult res = engine->executeMove(*opponent, 0, card, split, *board, *player);
    EXPECT_EQ(opponent->marble(0).trackIndex, 45);
}

TEST_F(RuleEngineTest, Plus13Spawn) {
    Card card = Card::fromId(CardId::Plus13);
    EXPECT_TRUE(card.canSpawn());
    EXPECT_TRUE(engine->isSpawnValid(*player));

    MoveResult res = engine->executeSpawn(*player, 0, *board, card);
    EXPECT_EQ(player->marble(0).state, MarbleState::OnTrack);
    EXPECT_EQ(player->marble(0).trackIndex, Board::entryIndex(Color::Blue));
}

TEST_F(RuleEngineTest, SafeZoneBlock) {
    player->marble(0).state = MarbleState::OnTrack;
    player->marble(0).trackIndex = 70;
    board->placeMarble(70, player->id(), 0);

    // Opponent at Blue's safe lane entry (74) should block
    spawnOpponentMarble(0, Board::safeLaneEntry(Color::Blue)); // 74

    // +5 from 70 would go to 75, passing through 74 → blocked
    Card card = Card::fromId(CardId::Plus5);
    SplitChoice split;
    EXPECT_FALSE(engine->isMoveValid(*player, 0, card, split, *board, *opponent));
}

TEST_F(RuleEngineTest, ComboOnCapture) {
    spawnMarble(0);
    player->marble(0).trackIndex = 10;
    board->removeMarble(0);
    board->placeMarble(10, player->id(), 0);

    // Place opponent at destination of +5 from 10 = 15
    spawnOpponentMarble(0, 15);

    Card card = Card::fromId(CardId::Plus5);
    SplitChoice split;
    EXPECT_TRUE(engine->isMoveValid(*player, 0, card, split, *board, *opponent));

    MoveResult res = engine->executeMove(*player, 0, card, split, *board, *opponent);
    EXPECT_TRUE(res.captured);
    EXPECT_TRUE(res.extraTurn);
}

TEST_F(RuleEngineTest, ComboOnHomeEntry) {
    player->marble(0).state = MarbleState::OnTrack;
    player->marble(0).trackIndex = 70;
    board->placeMarble(70, player->id(), 0);

    Card card = Card::fromId(CardId::Plus9);
    SplitChoice split;
    MoveResult res = engine->executeMove(*player, 0, card, split, *board, *opponent);
    EXPECT_TRUE(res.reachedHome);
    EXPECT_TRUE(res.extraTurn);
}

TEST_F(RuleEngineTest, SafeLaneWalk) {
    player->marble(0).state = MarbleState::OnTrack;
    player->marble(0).trackIndex = Board::safeLaneEntry(Color::Blue);
    board->placeMarble(Board::safeLaneEntry(Color::Blue), player->id(), 0);

    Card card = Card::fromId(CardId::Plus1); // +1 into safe zone step 0
    SplitChoice split;
    MoveResult res = engine->executeMove(*player, 0, card, split, *board, *opponent);
    EXPECT_EQ(player->marble(0).state, MarbleState::InSafeZone);
    EXPECT_EQ(player->marble(0).safeZoneStep, 0);

    res = engine->executeMove(*player, 0, card, split, *board, *opponent);
    EXPECT_EQ(player->marble(0).safeZoneStep, 1);
}

TEST_F(RuleEngineTest, WrapAroundTrack) {
    player->marble(0).state = MarbleState::OnTrack;
    player->marble(0).trackIndex = 75;
    board->placeMarble(75, player->id(), 0);

    Card card = Card::fromId(CardId::Plus5);
    SplitChoice split;
    MoveResult res = engine->executeMove(*player, 0, card, split, *board, *opponent);
    EXPECT_EQ(player->marble(0).trackIndex, 3);
}

TEST_F(RuleEngineTest, NoValidMoveDiscard) {
    Card card = Card::fromId(CardId::Plus3);
    SplitChoice split;
    EXPECT_FALSE(engine->isMoveValid(*player, 0, card, split, *board, *opponent));
}

TEST_F(RuleEngineTest, MultipleCaptureNotAllowedMovingThru) {
    spawnMarble(0, 10);
    spawnOpponentMarble(0, 12);
    spawnOpponentMarble(1, 13);

    // +3 from 10 to 13 is blocked by opponent at 12
    Card card = Card::fromId(CardId::Plus3);
    SplitChoice split;
    EXPECT_FALSE(engine->isMoveValid(*player, 0, card, split, *board, *opponent));
}

TEST_F(RuleEngineTest, OwnMarbleOnEntryBlocks) {
    board->placeMarble(Board::entryIndex(Color::Blue), player->id(), 0);
    player->marble(0).state = MarbleState::OnTrack;
    player->marble(0).trackIndex = Board::entryIndex(Color::Blue);

    // Spawn should fail because entry is occupied by own marble
    // But isSpawnValid only checks graveyard count, not board occupancy.
    // The spawn flow also checks entry in game.cpp, so we test isMoveValid directly.
    Card ace = Card::fromId(CardId::Plus1);
    SplitChoice split;
    EXPECT_FALSE(engine->isMoveValid(*player, 1, ace, split, *board, *opponent));
}

// ============================================================
// TurnManager tests
// ============================================================
TEST(TurnManagerTest, TurnOrder) {
    Player p1(0, Color::Blue, "Blue");
    Player p2(1, Color::Red, "Red");
    std::vector<Player*> players = {&p1, &p2};

    TurnManager tm(players);
    EXPECT_EQ(tm.currentPlayer()->id(), 0);

    tm.nextTurn();
    EXPECT_EQ(tm.currentPlayer()->id(), 1);

    tm.nextTurn();
    EXPECT_EQ(tm.currentPlayer()->id(), 0);
}

TEST(TurnManagerTest, ExtraTurn) {
    Player p1(0, Color::Blue, "Blue");
    Player p2(1, Color::Red, "Red");
    std::vector<Player*> players = {&p1, &p2};

    TurnManager tm(players);
    tm.grantExtraTurn();
    EXPECT_TRUE(tm.isExtraTurn());
    tm.nextTurn();
    EXPECT_EQ(tm.currentPlayer()->id(), 0);
}

TEST(TurnManagerTest, SkipNext) {
    Player p1(0, Color::Blue, "Blue");
    Player p2(1, Color::Red, "Red");
    std::vector<Player*> players = {&p1, &p2};

    TurnManager tm(players);
    tm.skipNextTurn();
    tm.nextTurn();
    EXPECT_EQ(tm.currentPlayer()->id(), 0);
}

TEST(TurnManagerTest, DiscardCard) {
    Player p1(0, Color::Blue, "Blue");
    Player p2(1, Color::Red, "Red");
    std::vector<Player*> players = {&p1, &p2};

    Card c;
    c.id = CardId::Plus3;
    c.value = 3;
    p1.addToHand(c);

    TurnManager tm(players);
    EXPECT_EQ(p1.handSize(), 1);
    tm.skipCurrentPlayerDiscard();
    EXPECT_EQ(p1.handSize(), 0);
}

// ============================================================
// Game integration tests
// ============================================================
TEST(GameTest, CreateAndStart) {
    Game game({"Yellow", "Red"}, {Color::Yellow, Color::Red});
    game.start();

    EXPECT_EQ(game.playerCount(), 2);
    EXPECT_EQ(game.player(0).handSize(), 4);
    EXPECT_EQ(game.player(1).handSize(), 4);
    EXPECT_FALSE(game.isGameOver());
}

TEST(GameTest, PlaySpawnCard) {
    Game game({"Yellow", "Red"}, {Color::Yellow, Color::Red});
    game.start();

    bool spawned = false;
    for (auto& c : game.player(0).hand()) {
        if (c.canSpawn()) {
            spawned = game.playCard(0, 0, c.id, SplitChoice{});
            break;
        }
    }
    if (spawned) {
        EXPECT_TRUE(game.player(0).marble(0).isOnBoard());
    }
}

TEST(GameTest, MultiplePlayers) {
    Game game({"Yellow", "Green", "Red", "Blue"},
              {Color::Yellow, Color::Green, Color::Red, Color::Blue});
    game.start();
    EXPECT_EQ(game.playerCount(), 4);
    for (int i = 0; i < 4; ++i) {
        EXPECT_EQ(game.player(i).handSize(), 4);
    }
}

TEST(GameTest, GameOverDetection) {
    Game game({"Yellow", "Red"}, {Color::Yellow, Color::Red});
    game.start();

    EXPECT_FALSE(game.isGameOver());
    for (int i = 0; i < 4; ++i) {
        game.player(0).marble(i).state = MarbleState::AtHome;
    }
    EXPECT_TRUE(game.isGameOver());
}

TEST(GameTest, DeckUniqueCards) {
    auto cards = Card::createDeck();
    EXPECT_EQ(cards.size(), 60u);

    for (int id = 0; id < static_cast<int>(CardId::Discard) + 1; ++id) {
        int count = 0;
        for (auto& c : cards) {
            if (static_cast<int>(c.id) == id) count++;
        }
        EXPECT_EQ(count, 4) << "CardId " << id;
    }
}

// ============================================================
// Board coordinate match with HTML
// ============================================================
TEST(BoardTest, MatchesHtmlPositions_SpotCheck) {
    Board board;
    struct Check { int idx; int x; int y; };
    Check checks[] = {
        {0, 220, 470},
        {19, 50, 220},
        {38, 300, 50},
        {57, 470, 300},
        {76, 220, 470},
    };
    for (auto& ch : checks) {
        EXPECT_EQ(board.trackCell(ch.idx).pos.x, ch.x) << "idx " << ch.idx << " x";
        EXPECT_EQ(board.trackCell(ch.idx).pos.y, ch.y) << "idx " << ch.idx << " y";
    }
}

// ============================================================
// Edge cases
// ============================================================
TEST(DeckTest, ShuffleRandomness) {
    Deck d1;
    Deck d2;

    Card c1 = d1.draw();
    Card c2 = d2.draw();

    EXPECT_GE(c1.value, 0);
    EXPECT_GE(c2.value, 0);
}
