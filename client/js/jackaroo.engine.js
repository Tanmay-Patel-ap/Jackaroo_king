function createDeck() {
  const deck = [];
  for (let id = 0; id < 15; id++) {
    for (let c = 0; c < 4; c++) {
      deck.push({id, red: c < 2});
    }
  }
  return deck;
}
function shuffle(a) {
  for (let i = a.length-1; i > 0; i--) {
    const j = Math.floor(Math.random()*(i+1)); [a[i],a[j]]=[a[j],a[i]];
  }
  return a;
}

function createGame(numPlayers) {
  const deck = shuffle(createDeck());
  const players = [];
  const colorOrder = numPlayers === 2 ? [0, 2] : [0, 1, 2, 3];
  for (let i = 0; i < numPlayers; i++) {
    const ci = colorOrder[i];
    const hand = [{id: CARD_IDS.Spawn, red: false}];
    for (let j = 1; j < 4; j++) hand.push(deck.pop());
    players.push({
      id: i, color: ci,
      name: COLOR_NAMES[ci],
      marbles: Array(4).fill(null).map(() => ({state:'graveyard',track:-1,sz:-1})),
      hand,
    });
  }
  return {
    players,
    deck,
    discardPile: [],
    turn: 0,
    gameOver: false,
    winner: -1,
    board: Array(TRACK_SIZE).fill(null).map(() => ({player:-1,marble:-1})),
    extraTurn: false,
  };
}

function cloneState(g) {
  return JSON.parse(JSON.stringify(g));
}

function entryIndex(color) { return ENTRY[color]; }
function safeEntry(color) { return SAFE_ENTRY[color]; }

function nextTrack(from, steps) { return (from + steps) % TRACK_SIZE; }

function canSpawn(cardId) { return cardId===0||cardId===13||cardId===15; }
function canSplit(cardId) { return cardId===6; }
function canMoveAny(cardId) { return cardId===4; }
function isBackward(cardId) { return cardId===3; }
function canSwap(cardId) { return cardId===12; }

function cardValue(cardId) {
  if (cardId===12||cardId===14) return 0;
  if (cardId===3) return 4;
  return cardId+1;
}

function isBlocked(g, from, steps, playerIdx) {
  const p = g.players[playerIdx];
  const entry = safeEntry(p.color);
  for (let s = 1; s < steps; s++) {
    const idx = nextTrack(from, s);
    const cell = g.board[idx];
    if (idx === entry && s < steps) {
      if (cell.player >= 0) return true;
    }
    if (cell.player >= 0) return true;
  }
  return false;
}

function isValidMove(g, playerIdx, marbleId, cardId, split) {
  const p = g.players[playerIdx];
  const m = p.marbles[marbleId];
  if (m.state === 'graveyard') {
    if (!canSpawn(cardId)) return false;
    const eIdx = entryIndex(p.color);
    if (g.board[eIdx].player === playerIdx) return false;
    return true;
  }
  if (m.state !== 'track') return false;
  if (canSplit(cardId)) {
    if (split.steps1+split.steps2!==7||split.steps1<0||split.steps2<0) return false;
    if (split.steps1===0&&split.steps2===0) return false;
    const steps = split.steps1||split.steps2;
    if (isBackward(cardId)&&steps>0) return false;
    return true;
  }
  let steps = cardValue(cardId);
  if (isBackward(cardId)) steps = -steps;
  if (steps > 0) {
    if (isBlocked(g, m.track, steps, playerIdx)) return false;
    const entry = safeEntry(p.color);
    const dist = (entry - m.track + TRACK_SIZE) % TRACK_SIZE;
    const totalHome = dist + 4 + 1;
    if (steps > totalHome) return false;
  }
  return true;
}

function applyMove(g, playerIdx, marbleId, steps, capturePassed) {
  const p = g.players[playerIdx];
  const m = p.marbles[marbleId];
  const from = m.track;
  const entry = safeEntry(p.color);
  const dist = (entry - from + TRACK_SIZE) % TRACK_SIZE;

  if (steps <= dist) {
    const target = nextTrack(from, steps);
    if (capturePassed) {
      for (let s = 1; s <= steps; s++) {
        const idx = nextTrack(from, s);
        const cell = g.board[idx];
        if (cell.player >= 0 && cell.player !== playerIdx) {
          const vp = g.players[cell.player];
          const vm = vp.marbles[cell.marble];
          if (vm.state==='track' && vm.track===idx) {
            vm.state='graveyard'; vm.track=-1;
            g.board[idx] = {player:-1,marble:-1};
          }
        }
      }
    } else {
      g.board[from] = {player:-1,marble:-1};
    }
    if (g.board[target].player >= 0 && g.board[target].player !== playerIdx) {
      const vp = g.players[g.board[target].player];
      const vm = vp.marbles[g.board[target].marble];
      if (vm.state==='track' && vm.track===target) {
        vm.state='graveyard'; vm.track=-1;
      }
    }
    g.board[target] = {player:playerIdx, marble:marbleId};
    m.track = target;
    return {captured: false, home: false};
  } else {
    if (capturePassed) {
      for (let s = 1; s <= dist; s++) {
        const idx = nextTrack(from, s);
        const cell = g.board[idx];
        if (cell.player >= 0 && cell.player !== playerIdx) {
          const vp = g.players[cell.player];
          const vm = vp.marbles[cell.marble];
          if (vm.state==='track' && vm.track===idx) {
            vm.state='graveyard'; vm.track=-1;
            g.board[idx] = {player:-1,marble:-1};
          }
        }
      }
    }
    g.board[from] = {player:-1,marble:-1};
    const remaining = steps - dist;
    if (remaining <= 5) {
      m.state = 'safezone';
      m.track = -1;
      m.sz = remaining - 1;
      if (m.sz >= 4) { m.state='home'; m.sz=-1; return {captured:false,home:true}; }
    } else {
      m.state = 'home'; m.track=-1; m.sz=-1;
      return {captured:false,home:true};
    }
    return {captured:false,home:false};
  }
}

function executeSpawn(g, playerIdx, marbleId) {
  const p = g.players[playerIdx];
  const m = p.marbles[marbleId];
  const eIdx = entryIndex(p.color);
  m.state = 'track';
  m.track = eIdx;
  g.board[eIdx] = {player:playerIdx, marble:marbleId};
}

function executeSwap(g, playerIdx, myMarbleId, targetPlayerId, targetMarbleId) {
  const p = g.players[playerIdx];
  const tp = g.players[targetPlayerId];
  const mine = p.marbles[myMarbleId];
  const target = tp.marbles[targetMarbleId];
  const myIdx = mine.track;
  const tIdx = target.track;
  g.board[myIdx] = {player:-1,marble:-1};
  g.board[tIdx] = {player:-1,marble:-1};
  mine.track = tIdx;
  target.track = myIdx;
  g.board[tIdx] = {player:playerIdx, marble:myMarbleId};
  g.board[myIdx] = {player:targetPlayerId, marble:targetMarbleId};
}

function nextPlayerIdx(g) { return (g.turn + 1) % g.players.length; }

function advanceTurn(g, extra) {
  if (extra) return;
  g.turn = nextPlayerIdx(g);
}

function cardName(id) { return CARD_NAMES[id]; }

function allHandsEmpty(g) {
  for (const p of g.players) if (p.hand.length > 0) return false;
  return true;
}

function dealHands(g) {
  for (const p of g.players) {
    for (let i = 0; i < 4; i++) {
      if (g.deck.length === 0) {
        g.deck = shuffle(g.discardPile);
        g.discardPile = [];
      }
      if (g.deck.length > 0) p.hand.push(g.deck.pop());
    }
  }
}

function viableCount(g, c) {
  if (c.id === CARD_IDS.Swap || c.id === CARD_IDS.Split7) return -1;
  let count = 0;
  const p = g.players[g.turn];
  const canSpawnCard = canSpawn(c.id);
  const steps = cardValue(c.id);
  const backward = isBackward(c.id);
  const moveAny = canMoveAny(c.id);

  for (let mi = 0; mi < 4; mi++) {
    const m = p.marbles[mi];
    if (m.state === 'graveyard' && canSpawnCard) count++;
    if (m.state === 'track' && (backward || moveAny || !isBlocked(g, m.track, steps, g.turn))) {
      if (!backward && steps > 0) {
        const entry = safeEntry(p.color);
        const dist = (entry - m.track + TRACK_SIZE) % TRACK_SIZE;
        if (steps > dist + 5) continue;
      }
      count++;
    }
  }
  if (moveAny) {
    for (let pi = 0; pi < g.players.length; pi++) {
      if (pi === g.turn) continue;
      const opp = g.players[pi];
      for (let mi = 0; mi < 4; mi++) {
        const m = opp.marbles[mi];
        if (m.state === 'track') {
          if (steps > 0) {
            const entry = safeEntry(opp.color);
            const dist = (entry - m.track + TRACK_SIZE) % TRACK_SIZE;
            if (steps > dist + 5) continue;
          }
          count++;
        }
      }
    }
  }
  return count;
}

function autoPlay(g, c) {
  const p = g.players[g.turn];
  const steps = cardValue(c.id);
  const backward = isBackward(c.id);
  const moveAny = canMoveAny(c.id);
  const sweep = c.id === CARD_IDS.Plus13 && steps > 0;

  if (canSpawn(c.id)) {
    for (let mi = 0; mi < 4; mi++) {
      if (p.marbles[mi].state === 'graveyard') {
        executeSpawn(g, g.turn, mi);
        finishTurn(false);
        return;
      }
    }
  }
  for (let mi = 0; mi < 4; mi++) {
    const m = p.marbles[mi];
    if (m.state === 'track' && (backward || !isBlocked(g, m.track, steps, g.turn))) {
      if (backward) {
        const target = (m.track - steps + TRACK_SIZE) % TRACK_SIZE;
        g.board[m.track] = {player:-1,marble:-1};
        g.board[target] = {player:g.turn, marble:mi};
        m.track = target;
        finishTurn(false);
        return;
      }
      if (steps > 0) {
        const entry = safeEntry(p.color);
        const dist = (entry - m.track + TRACK_SIZE) % TRACK_SIZE;
        if (steps > dist + 5) continue;
      }
      const result = applyMove(g, g.turn, mi, steps, sweep);
      finishTurn(result.captured || result.home);
      return;
    }
  }
  if (moveAny) {
    for (let pi = 0; pi < g.players.length; pi++) {
      if (pi === g.turn) continue;
      for (let mi = 0; mi < 4; mi++) {
        const opp = g.players[pi];
        const m = opp.marbles[mi];
        if (m.state === 'track') {
          const entry = safeEntry(opp.color);
          const dist = (entry - m.track + TRACK_SIZE) % TRACK_SIZE;
          if (steps > 0 && steps > dist + 5) continue;
          if (!isBlocked(g, m.track, steps, pi)) {
            applyMove(g, pi, mi, steps, false);
            finishTurn(false);
            return;
          }
        }
      }
    }
  }
}
