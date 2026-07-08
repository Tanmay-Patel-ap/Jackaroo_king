function clickCard(idx) {
  if (!state || state.gameOver) return;
  if (phase === 'forceDiscard') {
    const p = state.players[forceDiscardTarget];
    if (idx < p.hand.length) {
      doForceDiscard(p.hand[idx].id);
    }
    return;
  }

  const g = state;
  const p = g.players[g.turn];

  if (phase === 'select') {
    selectedCardIdx = idx;
    selectedMarbleId = -1;
    phase = 'cardSelected';
    render();

    const c = p.hand[idx];

    if (c.id === CARD_IDS.Plus10) {
      showActions(`
        <button onclick="doPlus10Move()">Move +10</button>
        <button onclick="doPlus10ForceDiscard()" class="danger">Force Discard</button>
        <button onclick="cancelCard()" class="secondary">Cancel</button>
      `);
      setMsg('+10: Move or force discard?');
      return;
    }

    if (c.id === CARD_IDS.Discard) {
      showActions(`
        <button onclick="doDiscardForce()" class="danger">Force Discard</button>
        <button onclick="cancelCard()" class="secondary">Cancel</button>
      `);
      setMsg('Discard: force next player to discard a card');
      return;
    }

    if (c.id === CARD_IDS.Spawn) {
      for (let mi = 0; mi < 4; mi++) {
        if (p.marbles[mi].state === 'graveyard') {
          executeSpawn(g, g.turn, mi);
          finishTurn(false);
          return;
        }
      }
      setMsg('No marble to spawn!');
      return;
    }

    const count = viableCount(g, c);

    if (count === 0) {
      finishTurn(false);
      return;
    }

    if (count === 1) {
      autoPlay(g, c);
      return;
    }

    setMsg(`Click again or tap a marble to play ${CARD_NAMES[c.id]}`);
    showActions(`<button onclick="cancelCard()" class="secondary">Cancel</button>`);
    return;
  }

  if (phase === 'cardSelected') {
    if (idx !== selectedCardIdx) {
      selectedCardIdx = idx;
      selectedMarbleId = -1;
      phase = 'select';
      clickCard(idx);
      return;
    }

    phase = 'chooseMarble';
    const c = p.hand[idx];

    if (c.id === CARD_IDS.Swap) {
      setMsg('Select your marble to swap (click on board)');
      showActions(`<button onclick="cancelCard()" class="secondary">Cancel</button>`);
      render();
      return;
    }
    if (c.id === CARD_IDS.Split7) {
      setMsg('Select your first marble (click on board)');
      showActions(`<button onclick="cancelCard()" class="secondary">Cancel</button>`);
      render();
      return;
    }

    showActions(`<button onclick="cancelCard()" class="secondary">Cancel</button>`);
    setMsg(`Select a marble to move with ${CARD_NAMES[c.id]} (click on board)`);
    render();
    return;
  }
}

function cancelCard() {
  selectedCardIdx = -1;
  selectedMarbleId = -1;
  phase = 'select';
  showActions('');
  setMsg('');
  render();
}

function doPlus10Move() {
  const p = state.players[state.turn];
  const c = p.hand[selectedCardIdx];
  if (!c) return;
  phase = 'chooseMarble';
  setMsg('Select marble for +10 move');
  showActions(`<button onclick="cancelCard()" class="secondary">Cancel</button>`);
  render();
}

function doPlus10ForceDiscard() {
  const target = nextPlayerIdx(state);
  const tp = state.players[target];
  if (tp.hand.length === 0) {
    setMsg('Target has no cards to discard!');
    return;
  }
  phase = 'forceDiscard';
  forceDiscardTarget = target;
  const g = state;
  const p = g.players[g.turn];
  p.hand.splice(selectedCardIdx, 1);
  selectedCardIdx = -1;
  showActions('');
  const colorName = COLOR_NAMES[g.players[target].color];
  setMsg(`${colorName}: choose a card to discard`);
  const area = document.getElementById('handArea');
  let html = `<div style="width:100%;text-align:center;font-size:12px;opacity:.7;margin-bottom:4px">${colorName}'s hand — click card to discard</div>`;
  for (let i = 0; i < tp.hand.length; i++) {
    const c = tp.hand[i];
    const suitClass = c.red ? ' red' : ' black';
    html += `<div class="card${suitClass}" onclick="clickCard(${i})">
      <div class="value">${CARD_NAMES[c.id]}</div>
    </div>`;
  }
  area.innerHTML = html;
  drawTurnIndicator(g);
  drawBoard(g);
}

function doForceDiscard(victimCardId) {
  const g = state;
  const target = forceDiscardTarget;
  const tp = g.players[target];
  const idx = tp.hand.findIndex(c => c.id === victimCardId);
  if (idx < 0) return;
  tp.hand.splice(idx, 1);
  if (allHandsEmpty(g)) dealHands(g);
  advanceTurn(g, false);
  advanceTurn(g, false);
  phase = 'select';
  forceDiscardTarget = -1;
  selectedCardIdx = -1;
  showActions('');
  render();
}

function doDiscardForce() {
  const g = state;
  const p = g.players[g.turn];
  const c = p.hand[selectedCardIdx];
  if (!c || c.id !== CARD_IDS.Discard) return;
  const target = nextPlayerIdx(g);
  const tp = g.players[target];
  if (tp.hand.length === 0) {
    setMsg('Target has no cards to discard!');
    return;
  }
  p.hand.splice(selectedCardIdx, 1);
  selectedCardIdx = -1;
  phase = 'forceDiscard';
  forceDiscardTarget = target;
  showActions('');
  const targetName = COLOR_NAMES[g.players[target].color];
  setMsg(`${targetName}: choose a card to discard`);
  const area = document.getElementById('handArea');
  let html = `<div style="width:100%;text-align:center;font-size:12px;opacity:.7;margin-bottom:4px">${targetName}'s hand — click card to discard</div>`;
  for (let i = 0; i < tp.hand.length; i++) {
    const cc = tp.hand[i];
    const suitClass = cc.red ? ' red' : ' black';
    html += `<div class="card${suitClass}" onclick="clickCard(${i})">
      <div class="value">${CARD_NAMES[cc.id]}</div>
    </div>`;
  }
  area.innerHTML = html;
  drawTurnIndicator(g);
  drawBoard(g);
}

function canvasClick(e) {
  if (!state || state.gameOver || phase === 'forceDiscard') return;
  const rect = canvas.getBoundingClientRect();
  const mx = e.clientX - rect.left;
  const my = e.clientY - rect.top;
  const scaleX = 520 / rect.width;
  const scaleY = 520 / rect.height;
  const cx = mx * scaleX;
  const cy = my * scaleY;

  const g = state;
  const p = g.players[g.turn];

  for (let pi = 0; pi < g.players.length; pi++) {
    const pp = g.players[pi];
    for (let mi = 0; mi < 4; mi++) {
      const m = pp.marbles[mi];
      let px, py;
      if (m.state === 'track') {
        const pos = TRACK_POS[m.track];
        if (!pos) continue;
        px = pos.x; py = pos.y;
      } else if (m.state === 'safezone') {
        const pts = SAFE_LANE_POS[pi];
        if (m.sz < 0 || m.sz >= 4) continue;
        px = pts[m.sz].x; py = pts[m.sz].y;
      } else if (m.state === 'graveyard' || m.state === 'home') {
        const h = HOMES[pi];
        px = h.x + HOME_SLOTS[mi].dx; py = h.y + HOME_SLOTS[mi].dy;
      } else continue;
      const dx = cx - px, dy = cy - py;
      if (dx*dx + dy*dy < 100) {
        if ((phase === 'chooseMarble' || phase === 'swapTarget') && selectedCardIdx >= 0) {
          handleMarbleSelected(pi, mi);
          return;
        }
        if (phase === 'cardSelected' && selectedCardIdx >= 0) {
          phase = 'chooseMarble';
          handleMarbleSelected(pi, mi);
          return;
        }
        if (phase === 'splitMode') {
          handleSplitSecondMarble(pi, mi);
          return;
        }
      }
    }
  }
}

function handleMarbleSelected(pi, mi) {
  const g = state;
  const p = g.players[g.turn];
  const c = p.hand[selectedCardIdx];
  if (!c) return;

  if (pi !== g.turn && !canMoveAny(c.id) && c.id !== CARD_IDS.Swap) {
    setMsg('Not your marble!');
    return;
  }

  if (c.id === CARD_IDS.Swap) {
    if (phase === 'chooseMarble') {
      if (pi !== g.turn) { setMsg('Select your own marble first'); return; }
      selectedMarbleId = mi;
      phase = 'swapTarget';
      setMsg('Now click the opponent marble to swap with');
      showActions(`<button onclick="cancelCard()" class="secondary">Cancel</button>`);
      render();
      return;
    }
    if (phase === 'swapTarget') {
      if (pi === g.turn) { setMsg('Click an opponent\'s marble'); return; }
      const ownMarble = p.marbles[selectedMarbleId];
      const oppMarble = g.players[pi].marbles[mi];
      if (oppMarble.state !== 'track') { setMsg('Opponent marble must be on track'); return; }
      const ownTrack = ownMarble.track;
      const oppTrack = oppMarble.track;
      g.board[ownTrack] = {player: pi, marble: mi};
      g.board[oppTrack] = {player: g.turn, marble: selectedMarbleId};
      ownMarble.track = oppTrack;
      oppMarble.track = ownTrack;
      finishTurn(false);
      return;
    }
  }

  if (c.id === CARD_IDS.Split7) {
    if (phase === 'chooseMarble') {
      if (pi !== g.turn) { setMsg('Select your own marble'); return; }
      splitFirstMarble = mi;
      phase = 'splitMode';
      setMsg(`Marble ${mi+1} selected. Enter split steps (1-6):`);
      showActions(`
        <input type="number" id="splitInput" min="1" max="6" value="3" style="width:60px">
        <button onclick="doSplit()">Go</button>
        <button onclick="cancelCard()" class="secondary">Cancel</button>
      `);
      render();
      return;
    }
  }

  if (pi !== g.turn) {
    if (canMoveAny(c.id)) {
      const opp = g.players[pi];
      const m = opp.marbles[mi];
      if (m.state !== 'track') { setMsg('Opponent marble must be on track'); return; }
      const steps = cardValue(c.id);
      if (steps > 0) {
        const entry = safeEntry(opp.color);
        const dist = (entry - m.track + TRACK_SIZE) % TRACK_SIZE;
        if (steps > dist + 5) { setMsg('Card overshoots home'); return; }
      }
      if (isBlocked(g, m.track, steps, pi)) { setMsg('Path blocked'); return; }
      applyMove(g, pi, mi, steps, false);
      finishTurn(false);
      return;
    }
    setMsg('Not your marble');
    return;
  }

  const m = p.marbles[mi];
  const steps = cardValue(c.id);
  const isBack = isBackward(c.id);

  if (m.state === 'graveyard') {
    if (!canSpawn(c.id)) { setMsg('Cannot spawn with this card'); return; }
    executeSpawn(g, g.turn, mi);
    finishTurn(false);
    return;
  }

  if (m.state !== 'track') { setMsg('Marble not on track'); return; }

  if (isBack && isBackward(c.id)) {
    const target = (m.track - steps + TRACK_SIZE) % TRACK_SIZE;
    g.board[m.track] = {player:-1,marble:-1};
    g.board[target] = {player:g.turn, marble:mi};
    m.track = target;
    finishTurn(false);
    return;
  }

  if (steps > 0) {
    const entry = safeEntry(g.players[g.turn].color);
    const dist = (entry - m.track + TRACK_SIZE) % TRACK_SIZE;
    if (steps > dist + 5) { setMsg('Card overshoots home'); return; }
  }

  if (isBlocked(g, m.track, steps, g.turn)) { setMsg('Path blocked!'); return; }

  const sweep = c.id === CARD_IDS.Plus13 && steps > 0;
  const result = applyMove(g, g.turn, mi, steps, sweep);
  finishTurn(result.captured || result.home);
}

function finishTurn(extra) {
  const g = state;
  const p = g.players[g.turn];
  if (selectedCardIdx >= 0 && selectedCardIdx < p.hand.length) {
    p.hand.splice(selectedCardIdx, 1);
  }
  selectedCardIdx = -1;
  selectedMarbleId = -1;
  phase = 'select';
  showActions('');

  if (allHandsEmpty(g)) dealHands(g);

  if (p.marbles.every(m => m.state === 'home')) {
    g.gameOver = true;
    g.winner = g.turn;
    setMsg(`${COLOR_NAMES[g.players[g.turn].color]} WINS!`);
    showActions(`<button onclick="startGame(${g.players.length})">Play Again</button>`);
    render();
    return;
  }

  advanceTurn(g, extra);
  if (g.deck.length === 0) { g.deck = shuffle(g.discardPile); g.discardPile = []; }
  render();
  if (extra) setMsg('Combo! Extra turn');
  else setMsg('');
}

function doSplit() {
  const inp = document.getElementById('splitInput');
  if (!inp) return;
  const val = parseInt(inp.value) || 3;
  if (val < 1 || val > 6) { setMsg('Split must be 1-6'); return; }
  const g = state;
  const p = g.players[g.turn];
  const m = p.marbles[splitFirstMarble];

  applyMove(g, g.turn, splitFirstMarble, val, false);
  const others = p.marbles.map((m,i)=>i).filter(i=>i!==splitFirstMarble && p.marbles[i].state==='track');
  if (others.length > 0) {
    applyMove(g, g.turn, others[0], 7-val, false);
  }
  splitFirstMarble = -1;
  finishTurn(false);
}

function handleSplitSecondMarble(pi, mi) {
  if (pi !== state.turn) { setMsg('Select your own marble'); return; }
  const g = state;
  const p = g.players[g.turn];
  if (mi === splitFirstMarble) { setMsg('Pick a different marble'); return; }
  const m = p.marbles[mi];
  if (m.state !== 'track') { setMsg('Marble must be on track'); return; }

  showActions(`
    Steps for marble ${splitFirstMarble+1}: <input type="number" id="split1" min="1" max="6" value="3" style="width:50px">
    Steps for marble ${mi+1}: <span id="split2show">4</span>
    <button onclick="execSplit(${mi})">Go</button>
    <button onclick="cancelCard()" class="secondary">Cancel</button>
  `);
  document.getElementById('split1').addEventListener('input', function() {
    const s1 = parseInt(this.value) || 3;
    const s2 = 7 - s1;
    document.getElementById('split2show').textContent = s2 >= 0 ? s2 : 'invalid';
  });
  phase = 'splitMode';
}

function execSplit(secondMi) {
  const s1 = parseInt(document.getElementById('split1').value) || 3;
  const s2 = 7 - s1;
  if (s1 < 1 || s1 > 6 || s2 < 1 || s2 > 6) { setMsg('Invalid split'); return; }
  const g = state;
  const p = g.players[g.turn];
  if (p.marbles[splitFirstMarble].state === 'track') {
    applyMove(g, g.turn, splitFirstMarble, s1, false);
  }
  if (p.marbles[secondMi].state === 'track') {
    applyMove(g, g.turn, secondMi, s2, false);
  }
  splitFirstMarble = -1;
  finishTurn(false);
}

function startGame(numPlayers) {
  document.getElementById('modeSelect').style.display = 'none';
  document.getElementById('lobby').style.display = 'none';
  document.getElementById('backToLobby').style.display = 'none';
  canvas = document.getElementById('boardCanvas');
  canvas.style.display = 'block';
  canvas.onclick = canvasClick;
  ctx = canvas.getContext('2d');
  document.getElementById('turnIndicator').style.display = '';
  document.getElementById('handArea').style.display = 'flex';
  document.getElementById('actions').style.display = '';

  state = createGame(numPlayers);
  selectedCardIdx = -1;
  selectedMarbleId = -1;
  phase = 'select';
  forceDiscardTarget = -1;
  splitFirstMarble = -1;
  render();
  setMsg(`${COLOR_NAMES[state.players[0].color]}'s turn - click a card to play`);
}
