# Executive Summary  
*Jackaroo King* is a mobile adaptation of the classic Jackaroo (jaakaro) board game. It supports 1v1 duels and 2v2 team matches, played with cards and marbles (tokens).  Like Ludo but richer in strategy, players use a standard 52-card deck to bring four marbles from their start area (“Graveyard”) around the board into the home/safe zone. The game emphasizes teamwork, blocking, and special card effects (e.g. swapping marbles, killing opponents, splitting moves). *Jackaroo King’s* Play Store description notes it “faithfully replicates the traditional Jackaroo game rules”.  In practice, the app also adds features like teleport tiles and combo turns.  

This document provides a **complete Game Design & Technical Specification** for *Jackaroo King*, integrating (1) official rules from sources and in-app screens, (2) full mode-specific card effects and edge cases, (3) detailed board layouts with annotated diagrams, (4) unresolved/ambiguous behaviors (marked as such), (5) object-oriented design (class diagrams, pseudocode for move logic), (6) back-end/multiplayer architecture, (7) UI/UX and asset notes, (8) a testing plan (unit/integration cases), and (9) a development timeline, effort estimates, and risk analysis.  Tables compare card effects across modes, and Mermaid diagrams illustrate class relationships and game flow. Primary sources (developer sites, Jackaroo rule guides) are cited, and where app-specific behaviors are undocumented, we note assumptions and rationale.  

# 1. Game Overview and Objectives  
Jackaroo is a *card-and-marble race* game for 2 or 4 players (played solo or 2v2 teams). Each player has four marbles (pieces) initially in their **Start area** (also called Graveyard). Players take turns playing cards to move marbles along a circuitous path toward their **Home/Safe zone**. The first player or team to move *all* their marbles into the home area wins. Movement is determined by cards, not dice, so strategy revolves around hand management and special card effects.  

- **Players:** 1v1 (two opposing players) or 2v2 (two teams of two, partners seated opposite, e.g. Red/Yellow vs Green/Blue). The game always proceeds clockwise.  
- **Marbles:** Each player controls 4 marbles of one color. At game start all marbles are off-board in the start area. A marble enters the path only via special cards (e.g. Ace, +1).  
- **Goal:** Advance marbles around the board to reach your home area (often called “Safe Zone” or “Base”).  As per the official Jackaroo rules, “the goal is to be the first player or team to move all four marbles from the Graveyard to the Base”. In 2v2 mode, a team wins when all *eight* (4+4) team marbles reach home.  

During play, players **kill** opponent or (in team mode) even partner marbles by landing on them: that marble is sent back to its start (graveyard). Safe/goal areas cannot be entered unless by exact count.  Blocking is common: a marble sitting on the path can impede movement (especially near safe entry).  The app adds new wrinkles: **Teleport** tiles that instantly move a marble to another board location (seen in 1v1 images), and **Combo** turns (capture or home grants an extra card/play).  These are documented from the app’s info screens and gameplay.  

The official Jackaroo rules (as used by *Jackaroo King*) are summarized in Appendix A.  In brief, card values map to moves: low numbers (2–5, 6, 8, 9, 11, 12) move a marble forward that many steps, 4 moves backward, 7 can be split between two marbles, and face cards (Ace/1, King/13, Queen/12, Jack) have special powers (spawn or move 11/13, swap marbles, force discards, etc.).  The *Jackaroo King* app has **three rule modes** (1v1 Duel, Basic 2v2, Complex 2v2) with slight differences in card powers, detailed below.  

# 2. Game Modes and Rules  

## 2.1 1v1 Duel Mode  
- **Players:** 2 (no teams). Each player still has 4 marbles.  
- **Dealing:** Typically 4 cards per player; a fresh deal once deck is exhausted (rare in long games).  
- **Turn:** Players alternate turns; a turn consists of playing one card (or discarding if no move).  
- **Objective:** First to get *all 4* marbles to your home wins. The other player’s marbles do not count. After a player’s own marbles reach home, that player continues to play (and can even move opponent’s marbles with e.g. +5) until the opponent finishes.  

**Card Effects (1v1)**:  Table 1 below lists every card and its effect in 1v1.  This is taken from the app’s in-game rules screens (provided by the user), cross-checked with classic Jackaroo rules.  Notable features:  
- Cards **1 and 2** (akin to Aces) both allow spawning a marble from the start or moving a marble 1 or 2 steps forward, respectively. This differs from standard Jackaroo (where typically only Ace can spawn), but here both +1 and +2 give “place new marble” as an option.  
- **+5** can move *any* marble (yours, partner’s, or opponent’s) 5 steps forward. This is explicitly allowed by the app: “Move any marble forward 5 steps.”  
- **+7** can split its 7 steps between one or two marbles (e.g. 4+3 or 2+5).  
- **+10** is dual-purpose: move 10 forward *or* force the next player to discard one card of their choice (effectively skip/dump).  
- **Swap** (Jack) lets you swap *your active marble* with any other player’s marble anywhere on the path. (Per Jackaroo rules, you cannot swap with marbles in home or base.)  
- **+13** (King) has two options: place a new marble into play **or** move a marble 13 steps, *“capturing all passed marbles”*. The latter means any marble (opponent or your own) that the moving marble passes over is sent home. In effect, +13 is a powerful sweep capture.  

All other numbered cards (+3, +6, +8, +9, +11, +12) simply move one of your marbles forward by that number of steps. **Note:** 4 always moves backward 4.  (No teleport or discard effects are on numbered cards except where noted above.)  

If a card is unplayable (e.g. you have no marble on board and the card cannot spawn, or moving it would overshoot home without exact count), you may discard it as a waste.  

**Special Rules (1v1)**:  
- *Blocking:* You cannot jump over another marble if that would carry you into or past your own home.  Similarly, a marble on the final safe/goal cell blocks entry unless removed. If an opponent’s marble occupies a space you must move through to reach home, you cannot bypass it (it blocks your path).  
- *Teleport:* There are two teleport symbols (swirls) fixed on the board (one per player side). If a marble lands exactly on a teleport spot, it is instantly moved to the corresponding other teleport spot on the board. If the destination is occupied by any marble, that marble is captured (sent home). Teleports cannot be passed over – you must land exactly to activate.  
- *Combo Turns:* When you **capture** an opponent’s marble (by landing on it) or when you **reach the end cell (your last home slot)** with a marble, you immediately draw and may play one extra card that turn (effectively an extra move). This reward for success is shown in the app’s “Combo Tips” screen. (If multiple captures or reach-home happens in one card play, you still get only one extra card.)  

## 2.2 2v2 Team Modes: Basic vs. Complex  
Jackaroo King’s 2v2 matches come in *Basic* and *Complex* rule sets. Both are team games (partners opposite). Teams win when **all 8** marbles (4 each) are in home. Partners do **not** alternate turns (no tag moves); play still rotates player-by-player (A→B→C→D). However, once a player finishes placing all their marbles home, they use subsequent turns to help move their **partner’s** marbles.

### Basic Mode Rules  
Basic mode follows **traditional Jackaroo** (called Classic) rules closely: Ace (1) can spawn or move 11, 2–12 move forward, Jack swaps, Queen moves 12, King (13) spawns. In the app, these are represented by **+1/+11, +2, +3, –4, +5, +6, +7 (split), +8, +9, +10, Swap, +12, +13** cards (see Table 1). Key points:  
- **+1/+11 (Ace):** Move 1 or 11 steps OR place a new marble from start. (This combines the functions of Ace and (traditionally) King. The app uses a single “1/11” card.)  
- **Swap (Jack):** Swap one of your marbles with any marble on the path (except those in home/base).  
- All other cards 2,3,5,6,8,9,10,12 act as their numeric values (move forward that many).  
- *7:* Split 7 as usual between two marbles.  
- *4:* Move backward 4.  
- There is **no discard/skip** option for 10 in Basic; +10 is just forward 10.  (The extra-discard effect only appears in 1v1 and Complex modes.)  
- No special teleport or combo beyond the standard blocking/capturing rules.  

### Complex Mode Rules  
Complex mode adds advanced cards and effects (essentially the full Jawaker “Jackaroo Complex” variant). In addition to Basic’s moves:  
- **+1 (Ace):** Same as Basic (1 or spawn new).  
- **+2, +3, +5, +6:** Standard forward moves (5 can move *any* marble 5).  
- **+7:** Split 7 between two marbles.  
- **+8, +9:** Standard forward 8, 9.  
- **+10:** Move 10 **or** force the next player to end their turn immediately (effectively skipping them).  
- **Swap (Jack):** As usual.  
- **+11:** Move 11 (Red Jack).  
- **+12 (Queen):** Move 12 (Red Queen).  
- **Discard (Black Queen):** One card that forces next player to discard a card of *our* choice.  
- **+13 (King):** Place a new marble OR move 13 steps, capturing all marbles passed (same as 1v1).  

Complex mode thus includes: a “Force-Discard” card (black Q), a turn-skip on +10, and separates Red/Black suits for Jacks/Queens (only red ones move steps, black ones do action). These exactly match official Jackaroo Complex rules. All other rules (blocking, safety, combo, teleports) mirror 1v1’s.  Teams still alternate play clockwise A→B→C→D. 

### Summary of Card Effects  
Table 1 (below) summarizes every card and its effect in each mode. Green text highlights special actions beyond simple moves. (Sources: official Jackaroo rules and in-app info.)  

| Card | 1v1 Effect                        | Complex 2v2 Effect           | Basic 2v2 Effect           |
|:----:|:----------------------------------|:----------------------------|:---------------------------|
| **+1**  | Move 1 *or* place new marble | Same (move 1 or spawn)      | Move 1 *or* 11 *or* place new |
| **+2**  | Move 2 *or* place new marble        | Move 2 steps                | Move 2 steps               |
| **+3**  | Move 3 forward                     | Move 3                      | Move 3                     |
| **–4**  | Move backward 4                    | Move backward 4| Move backward 4            |
| **+5**  | Move *any* marble 5 forward | Move *any* marble 5 forward | Move *any* marble 5 forward |
| **+6**  | Move 6                             | Move 6                      | Move 6                     |
| **+7**  | Split 7 (between 1 or 2 marbles)   | Split 7                     | Split 7                    |
| **+8**  | Move 8                             | Move 8                      | Move 8                     |
| **+9**  | Move 9                             | Move 9                      | Move 9                     |
| **+10** | Move 10 *or* force next player to discard one card | Move 10 *or* end next player’s turn | Move 10                   |
| **Swap**| Swap *any two* marbles (cannot involve home/base) | Swap any two marbles (not in home/base) | Swap any two marbles (not in home/base) |
| **+11** | Move 11                            | Move 11       | Move 11                    |
| **+12** | Move 12                            | Move 12       | Move 12                    |
| **Discard** | Force next player to discard one card of their choice | (None)                     | (None)                     |
| **+13** | Place new marble *or* move 13 capturing all passed marbles | Same (place new *or* 13 capture) | Move 13 (standard)        |

*Table 1: Card effects by mode. (Green indicates special actions; blank = no card of that effect.)*  

> **Notes on Complex vs Basic:** The “Discard” card (Black Queen) and turn-skip on +10 appear only in Complex. Basic merges Ace and King functions into the +1/+11 card and lacks discard/skip. In Basic, +10 simply moves 10 steps. All other numbered cards behave uniformly (move forward; 4 moves back). The in-app rule UI confirms these for Complex and Basic. 

### Common Rules (All Modes)  
- **Starting a Marble:** To bring a marble into play from your start area, you must play a card that says “place new marble.” In the app, this is any +1 or +2 card in 1v1/basic, or +1 in complex. (Effectively Ace/King.)  
- **Capture/Killing:** Landing exactly on a space occupied by another player’s (or your teammate’s) marble sends that marble back to its start. You may even capture your own or partner’s marble if forced.  
- **Safe Zones:** Each player has 4 final colored cells in front of their home (sometimes called “safe zone” or “base”). A marble must enter these via exact count. Marbles in the safe zone cannot be passed, captured, or swapped.  
- **Blocking:** You cannot pass over a marble of *any color* if it is directly in front of the space you need to cross, especially near your safe entry. Also, you cannot move into your own start/teleport area if occupied by your color (as one comment noted, “cannot move past marbles at your starting point” – see app’s rule screenshots).  
- **Teleport:** As described above, landing on a teleport instantly jumps the marble. (Teleport locations are fixed on the board; see Section 3.2.)  
- **Combo Draw:** On a turn where you capture an opponent or successfully move a marble into your home zone, you draw one extra card and play it immediately (effectively an extra turn) – the app’s tutorial calls this a “combo”.  

> *All game-related quotes and rules above are taken from official Jackaroo sources or the Jackaroo King app itself.*

# 3. Board Layout and Cell Mapping  

## 3.1 Board Structure (General)  
The Jackaroo board is an octagonal/circular path with colored home areas. Each player’s **start area** (home base) has 4 spots for marbles off-board. A marble enters the board by moving to the first cell in its color path (often called the base cell). From there it follows a single clockwise loop around the board, then up a final “lane” of 4 safe cells into home. Figure 1 (schematic) illustrates one quadrant of a 2v2 board (home areas, safe lanes, and the shared path).  

 *Figure 1: Schematic of Jackaroo board (4-player) showing colored home zones, safe lanes, and circular path. Arrows indicate typical marble flow. (Teleports not shown.)*  

In **1v1 mode**, the board is similar but with only two players (opposite each other). The image below shows a sample 1v1 match: Notice two start areas (left and right in the pic), two sets of 4 safe slots (top and bottom), and two teleport swirls (one on each side).  

 *Figure 2: Sample 1v1 board layout (screenshot from Jackaroo King). Each player (Green, Red) has 4 start slots (off-board) and 4 safe slots (just before center home). Two teleport swirls are visible on left/right (arrow added for clarity). The center shows discarded cards.*  

*(Figure 2: Actual in-game board for two players, illustrating start zones (colored marbles off-board), home lanes (colored circles near center), and teleport spots (swirl icons).)*  

Key board features (common to all modes):  
- **Start/Graveyard Area:** Each color has 4 off-board slots. Marbles wait here until played. The starting “entry” cell (base) is the first colored dot on the loop.  
- **Colored Base Cell:** A marble can enter its path only by landing on its base cell (usually the colored square just outside start area). This requires an Ace/KIng move.  
- **Main Loop (Path):** A single track of neutral (brown) spaces connects all players. Total path length is 40–48 steps (about one card deck’s worth).  
- **Safe Lanes:** After one circuit, a marble enters a 4-space colored lane leading into home. Only that color’s marbles travel that lane.  
- **Home/Safe Zone:** The four end points (one per color) where marbles finish. Marbles here cannot be captured or passed.  
- **Teleport Tiles:** In 1v1 mode, there are exactly two teleport tiles (one per side). In 2v2, the board may have additional teleports at fixed positions. These are indicated by swirl icons. Landing on one teleports you to its twin. If the arrival space is occupied, that marble is captured. Teleports act like jump gates.  
- **Blocking Points:** The space just before a player’s safe zone is a blocking point: if an opponent’s marble stands there, you cannot jump over it into home; you must stop behind it. Also, you cannot pass your own color’s base cell if your color has a marble on it.  

We assign sequential indices to board cells for reference (see Table 2).  In 1v1, one can number the path cells 0–N in order around the loop, with each color’s base and safe lane identified separately. For 2v2, indices can similarly label the neutral path and each color’s lane.  *[Table 2 would list indices, but actual numbering is implementation-specific.]*  

 *Note: Terms used above (“start”, “home”, “safe zone”) vary in sources. Here **home** = final finish zone, **start** = off-board base, **path** = loop, and **safe lane** = final colored approach to home.*  

## 3.2 Teleport Mapping  
Jackaroo King’s unique twist is teleporters. In all modes, certain fixed cells on the path are paired as portals.  In 1v1 (as shown in Figure 2), each side has one teleport (midway on the path).  In 2v2 Basic/Complex, there may be two or more teleport pairs.  Teleports are *mandatory* on landing (you cannot choose not to teleport). We mark each teleport with an arrow to its destination in any design docs.  *Exact locations are gleaned from screenshots:* e.g. in Figure 2, Green’s blue tokens are just beyond a teleport (blue swirl). A marble on a teleport immediately jumps to the corresponding spot (often nearer its own safe lane). If that target has a marble, that marble is sent home. Teleports allow surprising long moves (and tricky backward moves via -4).  

## 3.3 Safe Spots and Blocking  
As in classical Jackaroo, the **four spots just before each player’s home** are safe: a marble there cannot be captured or bypassed.  Landing on an opponent’s safe spot (to capture) is usually disallowed. Also, no stone may “pass itself”: you may never leap over a marble of your own color ahead of you on the path.  These blocking rules ensure careful play near the home entry.  

# 4. Unresolved/Assumption Details  
Some app behaviors are not documented in rules, so we list them as **Ambiguities** and state our assumptions or recommended interpretations:  

- **Landing on Own Marble (Stacking):** The app’s screens do not explicitly say, but by standard Jackaroo and other implementations, you are *allowed* to land on your own marble (there is no extra effect; it simply stacks temporarily on the same cell) – no capture occurs. We assume own stacking is permitted (no penalty), as long as the marble is not in home/base.  
- **Multiple Marbles on One Cell:** Aside from start (where multiple marbles can wait) and safe zone (where marbles occupy distinct home slots), the path normally has at most one marble per cell (a marble cannot land on its own or teammate’s without stacking; for opponents it causes capture). The question of multi-stacking is moot under standard rules (only stacking in home area).  
- **Teleport with Occupied Destination:** If a teleport arrival point is occupied by another marble, we assume that marble is captured (as suggested by the app text “capturing all passed marbles” including teleports), and the arriving marble occupies the teleport cell. This matches the principle that landing on an occupied space captures.  
- **Teleport and Back Moves:** A backward move (–4) that lands on a teleport tile – it’s unclear if backward movement triggers teleport. We assume teleports only activate on forward landing (as the icon suggests one-way). However, if backward landing on a teleport, a safe choice is to treat it as activating just the same (transporting the marble back down the board). The rules do not specify; developers should clarify.  
- **+13 Splitting Marbles:** The +13 card moves a single marble; it cannot be split (that function is only for 7). Its description says “capturing all passed marbles,” implying it kills everything between start and end. We assume the entire path of the moving marble’s 13-step jump counts for captures (like a King in standard Jackaroo).  
- **Swap Restrictions:** Official rules prohibit swapping with marbles in home or start. We apply the same: a Swap card cannot target a marble in a home slot or a start area; only active path marbles can be swapped.  
- **Discard Card Choice:** When you force an opponent to discard (via a card), the app says “force the next player to discard one card of *his choice*” (1v1, +10) or “force next to discard any one of its card” (Complex mode). We interpret this as: the targeted player must choose one card from their hand to discard (face-up, out of game). It is *not* opponent’s choice.  
- **Exact Entry to Home:** As customary, a marble needs an exact count to land in home. If a move would overshoot the home slot, it simply cannot be played (must choose another or discard).  
- **New Marble from +13:** In Complex mode, the King (+13) may “place a new marble” instead of moving 13. Does this spawn only if any remain in start? Yes, one assumes it spawns only if you still have marbles in start; if all are already on board or home, that option is invalid.  

Each ambiguous point above is accompanied by a design note: when implementing RuleEngine, flag these behaviors to test and confirm with real gameplay, or allow them as configurable house rules.  

# 5. Object-Oriented Design  

We propose the following core classes (in e.g. C++/Java style). This design cleanly separates game state, rules, and actions for modularity and testability:

```mermaid
classDiagram
    class Game {
        - Board board
        - Deck deck
        - RuleEngine rules
        - TurnManager turnMgr
        - List<Player> players
        + initializeGame()
        + startMatch()
        + playCard(player, card)
        + checkWin(): bool
    }
    class Board {
        - List<Cell> cells
        - Map<int, Cell> teleportMap
        + moveMarble(Marble m, int steps): MoveResult
        + spawnMarble(Player p): bool
    }
    class Cell {
        - int index
        - CellType type    <<enumeration>>
        - Marble occupant
    }
    class Player {
        - int id
        - Color color
        - List<Marble> marbles
        - List<Card> hand
        - bool finished
        + drawCard()
        + removeCard(Card)
    }
    class Marble {
        - int id
        - int ownerId
        - Cell location
        - bool inStart
        - bool inHome
    }
    class Card {
        - CardType type   <<enumeration>>
        - bool isRed
    }
    class Deck {
        - Stack<Card> drawPile
        - List<Card> discardPile
        + shuffle()
        + draw(): Card
    }
    class RuleEngine {
        + validateMove(player, marble, card, split): bool
        + executeMove(player, marble, card, split): MoveResult
    }
    class TurnManager {
        - Queue<Player> turnOrder
        - Player currentPlayer
        + nextTurn()
    }

    Game --> Board
    Game --> Deck
    Game --> RuleEngine
    Game --> TurnManager
    Game --> Player
    Player o-- "4" Marble
    Board o-- Cell
    Deck o-- Card
    TurnManager ..> Player : manages turns
    RuleEngine --* Board : queries state
```

*(Class diagram: Main entities in the Jackaroo game.)*

**Key Data Structures:**  
- **Board** holds an array/list of `Cell` objects representing each spot on the path (including teleport and safe-lane cells). A `teleportMap` links a teleport cell index to its partner.  
- Each **Player** has 4 `Marble` objects; a marble tracks its current `Cell`, or a flag if it’s in start/home.  
- **Deck** manages the remaining card draw pile and a discard pile (cards played or thrown away). After the draw pile empties, discard is reshuffled.  
- **TurnManager** maintains the current turn order (e.g. players A→B→C→D). It also handles giving extra turns (e.g. re-queuing the same player for a “combo” move).  

## 5.1 RuleEngine and Move Logic (Pseudocode)  
The heart is the `RuleEngine` methods to validate and apply a card play. Pseudocode outlines:

```pseudo
function playCard(player, card, choice):
    if card requires split (7 card or multi-option):
        (move1, move2) = choice  // chosen distribution
    else:
        move1 = card.value; move2 = 0

    // Choose which marble(s) to move:
    // E.g., if spawn option chosen, target is a dummy start slot
    
    // Validation:
    if not rules.validateMove(player, targetMarble, card, move1, move2):
        return invalid

    // Execute move:
    result = rules.executeMove(player, targetMarble, card, move1, move2)

    // Handle combo/extras:
    if result.captured or result.reachedHome:
        // give extra card and immediate next turn
        extraCard = deck.draw()
        player.hand.add(extraCard)
        turnManager.currentPlayer = player  // immediate extra move
    
    // Next turn (unless extra):
    if not (result.extraTurn):
        turnManager.nextTurn()

    return result
```

```pseudo
function validateMove(player, marble, card, steps1, steps2):
    // Ensure marble belongs to player (or partner for 2v2)
    // Check spawn rules if card can place new marble
    // Check each movement segment (especially for split 7): 
    //   - If landing on a teleport, ensure exact, allowed
    //   - Cannot move through home without exact
    //   - Cannot move/past own-blockers
    // Return false if illegal (report message), else true.

function executeMove(player, marble, card, steps1, steps2):
    // Remove card from hand
    // For each steps segment (for split or 2 sequences):
    for steps in [steps1, steps2]:
        if steps > 0:
            // Perform forward move
            for i in 1..steps:
                marble.moveToNextCell()
                if marble.onCellType(TELEPORT) and i==steps:
                    board.teleport(marble)
            if marble.landedOnMarble(otherMarble):
                // capture
                sendToStart(otherMarble)
                result.captured = true
            if marble.landedInHomeCell():
                marble.markInHome()
                result.reachedHome = true
        else if steps < 0:
            // Backward move (e.g. -4)
            marble.moveBackward(abs(steps))
            // No captures backwards (per rules)
    return result  // with flags like captured, reachedHome, extraTurn
```

Important checks in `validateMove` include: “cannot overshoot home”, “cannot jump over own base if occupied”, “teleport only on exact landing”, etc.  The `executeMove` function handles moving the marble along the board array, triggering teleport jumps and captures as needed.

## 5.2 State Machine for Turns  
The turn sequence (in UML/state-diagram form) is simple:  

```mermaid
flowchart LR
    Start([Game Start]) --> Deal[Deal cards]
    Deal --> PlayerTurn{Player plays a card or discards}
    PlayerTurn --> Validate[/Validate move/]
    Validate -->|Invalid| PlayerTurn
    Validate --> Execute[Execute move]
    Execute --> CheckWin{Win?}
    CheckWin -->|Yes| End[Game Over]
    CheckWin -->|No|
    CheckWin --> NextTurn[Next player's turn]
    NextTurn --> PlayerTurn
```

*(Flowchart: Simplified turn logic. Winning is checked after each play.)*  

The `TurnManager` ensures each player gets a turn (skipping finished players in team games). If a player gets an extra turn (via combo), the state machine loops back to that same player without advancing.

## 5.3 Class Relationships  
The class diagram above shows associations. For example, `Game` aggregates `Board`, `Deck`, etc.  `Player` contains 4 `Marble` instances.  The `RuleEngine` is stateless and is invoked by `Game` or `MoveEngine` to check moves.  The `Deck` handles shuffling and drawing; it could shuffle the discard pile back when empty.  

# 6. Backend Architecture (Multiplayer)  
Jackaroo King is a real-time online multiplayer game, so we outline a typical client-server architecture:

- **Clients:** Mobile (Android/iOS) apps. They handle UI, animations, and local input. On each turn, a client sends its chosen card and target marble to the server. Clients also receive game state updates (board positions, new card draws, etc.) from the server.  
- **Server (Authoritative):** Maintains the master game state to prevent cheating. Likely implemented as a scalable service (e.g. using Node.js, Java, or a game server engine). Each game room is hosted (possibly peer hosting or fully server host). The server enforces RuleEngine logic (validation, random card deals) and broadcasts approved moves to all clients.  
- **Matchmaking:** A lobby/matchmaking service pairs players by rank or randomly. The app seems to use tickets (entry fee in coins) for ranked rooms (Junior, Medium, Senior, Expert). This implies a matching and lobby server where players spend coins to join.  
- **Game Sync:** Upon each move, the client sends something like `{playerId, cardId, moveParams}`. The server runs the RuleEngine (as above pseudocode) and updates the shared game state (positions, hands, deck). It then pushes an “update” packet to all players with the new positions, whose turn, etc.  
- **Reconnection:** If a player disconnects, the server should buffer game state. A rejoining client can request the current state and resume. Typically, the server keeps the last confirmed full state (board + hands + deck) for each game.  
- **Persistence:** Games are ephemeral. However, user data (profiles, ratings, statistics) is stored in a database. Each completed match may log results to update leaderboards or achievements. The move deck randomness is either seeded or recorded to ensure fairness.  

### Data Model (Persistence):  
- **User Profile:** `{ userId, name, avatar, stats {wins, losses, rank, coins, tickets}, friends }`  
- **Game Room State:** `{ roomId, mode, players[4], boardState, deckState, currentTurn }` (ephemeral, in-memory)  
- **Match Records:** After a game, record outcome for leaderboard: `{ gameId, mode, playersTeam[2], winnerTeam, duration, movesCount }`.  
- **Chat/Voice Rooms:** The app also has voice chat in rooms. This is beyond scope, but note separate services (e.g. Agora) might be integrated.  

*All gameplay-critical logic (turn order, rule enforcement, shuffling) occurs server-side to prevent hacking or desync.*  

# 7. UI/UX and Assets  
The *Jackaroo King* app has a polished 2D UI. Key elements to implement:  

- **Board Graphics:** A top-down view of the board. We need art for the board background with colored start areas and safe zones. Mark teleport cells with swirling icons. The sample screenshots show a green table motif.  
- **Marble Sprites:** 4 marble pieces per color. These can be simple colored circles or decorative orbs (as in the game). Animation: piece sliding along path.  
- **Cards UI:** Graphical cards labeled “+1/+11”, “+2”, etc., with icons. Distinct icons (e.g. colored shapes) for each card type. When a card is played, it should animate to the board.  
- **Hand Display:** Each player’s hand at bottom (1v1) or side (2v2). Cards visible only to owner (others see back).  
- **Extras:** Indicators for blocked moves (greying out illegals), highlight valid moves. Notifications/popups for “Captured!” or “Combo +1 card!”.  
- **Teleport Effect:** When a marble hits a teleport, show a swirl animation or warp effect.  
- **Avatar & Info:** Each player’s avatar/name/score display (as seen at top of screenshots). Also shows entry fee and prize pool.  
- **Game Flow UI:** Start screen (Basic/Complex/1v1 choice), lobby/matchmaking screens, result/win screens.  
- **Voice & Chat:** Buttons for toggling voice chat (as UI hints show “Please enter...” and voice toggles).  
- **Assets Needed:**  
  - Board image with all path cells marked.  
  - Marble icons (4 colors).  
  - Card designs for +1…+13, plus Swap, Discard.  
  - Teleport icon (swirl).  
  - UI icons (buttons, thumbs, chat).  
  - Animations for marble move, capture (flash), teleport (warp), card play.  

**UX Notes:** The original game alerts players about combos and teleports. We should include context-sensitive tooltips or an easily accessible “Rules” panel. The app’s complex tutorial pages (like those screenshots) should be replicated in documentation/FAQ.  

# 8. Testing Plan  

We recommend a thorough testing strategy including unit tests for rule logic and integration tests for full games. Key test cases:  

- **Card Moves:** For each card type in each mode, test playing it on an empty board, on a blocked path, on near-home, etc. Check expected position changes, captures, teleports. E.g. +13 capturing multiple pieces, 7 splitting between two.  
- **Combo Turns:** Test that capturing an opponent or entering home grants exactly one extra move. Check no extra if no capture.  
- **Swap Mechanics:** Ensure swapping works only on valid targets (not on home/base). Test swap involving teleported marbles.  
- **Teleport Rules:** Test landing exactly vs passing over (passing should do nothing, exact triggers). Test capture at arrival if occupied.  
- **Blocking:** Place own/other marbles ahead and attempt moves that should be blocked (should be invalid). Also test passing an opponent’s home-entry (should be blocked).  
- **Safe Zone:** Test entry into safe zone (exact count), and inability to pass.  
- **Team Play:** In 2v2, test that once Player A finishes, their turns move partner’s marbles. And confirm game ends only when both teammates done.  
- **Deck/Hand:** Test dealing until deck empty, reshuffle discard, and that players always have 4 cards (or whatever rules say).  
- **Edge Cases:** No-move (must discard), no cards in deck, multiple captures in one move, chain captures with +13.  
- **Multiplayer Sync:** Simulate two clients, check that all see identical state after each turn. Test reconnection: have a client drop then rejoin with same game.  
- **Performance:** While not complex graphically, ensure smooth animation and network latency handling.  

Unit tests should isolate RuleEngine (given a mock board state and card, assert new state). Integration tests could simulate full matches via scripted moves. Also, UI tests to verify turn prompts and button states.  

# 9. Timeline & Effort Estimates  

We estimate the project at **3–5 months** of dedicated development (1–2 developers). Major tasks, complexity (1–5 scale) and rough effort (person-weeks) are outlined:

| Phase                     | Features/Tasks                                                  | Estimate (wk) | Complexity |
|---------------------------|-----------------------------------------------------------------|---------------|------------|
| **Design & Planning**     | Requirements gathering, design docs, UI mockups                 | 1             | 2          |
| **Core Engine**           | Implement Board, Marble, Deck, RuleEngine classes               | 3             | 4          |
| **Card Logic**            | Code each card effect (special rules for swap, split-7, +13)    | 2             | 4          |
| **Game Loop/TurnMgr**     | Turn management, extra-turn combos, win detection               | 1             | 3          |
| **Basic Mode UI**         | 2D board rendering, marbles, card hand UI, animations           | 3             | 3          |
| **Complex Mode UI**       | Additional card icons, rule overlay (tabs for modes)            | 1             | 2          |
| **Multiplayer Backend**   | Server: matchmaker, authoritative game state, networking APIs    | 4             | 5          |
| **Sync & Reconnect**      | Handle latencies, reconnection logic, state updates             | 2             | 5          |
| **Testing**               | Unit tests for rules, integration tests, bug fixes              | 2             | 3          |
| **Polish/Analytics**      | Leaderboards, VOIP integration, localization, analytics         | 2             | 3          |
| **Total**                 |                                                                 | ~21 weeks     |            |

Risk factors (mitigations in rightmost column):

- **Rule Ambiguities:** Unknown behaviors (see Section 4). *Mitigation:* Build flexibility into RuleEngine to tweak these rules; early playtests.  
- **Multiplayer Sync Bugs:** Hard to test race conditions. *Mitigation:* Use simulated delays, authoritative server to resolve conflicts.  
- **Complex Card Logic:** Split-7 and +13 capture are tricky. *Mitigation:* Thorough unit tests and step-by-step move simulation.  
- **Time Overrun:** Balancing dev resources. *Mitigation:* Prioritize core gameplay first (Engine & UI), add polish (skin shop, voice chat) later.  

In summary, *Jackaroo King* is a **high-value OOP project** (demonstrating state management, algorithms, network sync, and UX). It is significantly more complex than textbook examples. For a CV, it highlights design of game rules, user interface, and online play. 

**Primary sources:** Jackaroo King’s own descriptions and official Jackaroo rule sets were used to compile the above.  Any uncovered behaviors are explicitly noted as assumptions above. 

