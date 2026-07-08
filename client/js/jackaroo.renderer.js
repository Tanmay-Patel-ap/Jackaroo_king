function render() {
  if (!state) return;
  const g = state;
  drawBoard(g);
  drawHand(g);
  drawTurnIndicator(g);
}

function drawBoard(g) {
  const W=520, H=520;
  ctx.clearRect(0,0,W,H);

  ctx.fillStyle='#2d5a27';
  ctx.fillRect(0,0,W,H);

  for (let i = 0; i < TRACK_SIZE; i++) {
    const p = TRACK_POS[i];
    let color = '#7a5c30';
    let radius = 5;
    if (SAFE_ENTRY.includes(i)) {
      const ci = SAFE_ENTRY.indexOf(i);
      color = COLOR_HEX[ci];
      radius = 6;
    }
    ctx.beginPath();
    ctx.arc(p.x, p.y, radius, 0, Math.PI*2);
    ctx.fillStyle = color;
    ctx.fill();
    ctx.strokeStyle = 'rgba(0,0,0,.3)';
    ctx.lineWidth = 1;
    ctx.stroke();
  }

  const slColors = [COLOR_HEX[0], COLOR_HEX[1], COLOR_HEX[2], COLOR_HEX[3]];
  for (let ci = 0; ci < 4; ci++) {
    const pts = SAFE_LANE_POS[ci];
    for (let s = 0; s < 4; s++) {
      ctx.beginPath();
      ctx.arc(pts[s].x, pts[s].y, 5, 0, Math.PI*2);
      ctx.fillStyle = slColors[ci];
      ctx.fill();
      ctx.strokeStyle = 'rgba(0,0,0,.3)';
      ctx.lineWidth = 1;
      ctx.stroke();
    }
  }

  for (let ci = 0; ci < g.players.length; ci++) {
    const col = g.players[ci].color;
    const h = HOMES[col];
    const isTurn = ci === g.turn;
    ctx.fillStyle = slColors[col] + '30';
    ctx.fillRect(h.x-24, h.y-24, 48, 48);
    ctx.strokeStyle = isTurn ? '#ffd700' : slColors[col];
    ctx.lineWidth = isTurn ? 3 : 1.5;
    ctx.strokeRect(h.x-24, h.y-24, 48, 48);
    ctx.fillStyle = isTurn ? '#ffd700' : '#fff';
    ctx.font = 'bold 11px sans-serif';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'bottom';
    ctx.fillText(COLOR_NAMES[col], h.x, h.y - 26);
  }

  for (let pi = 0; pi < g.players.length; pi++) {
    const p = g.players[pi];
    const col = p.color;
    for (let mi = 0; mi < 4; mi++) {
      const m = p.marbles[mi];
      let x, y;
      if (m.state === 'track') {
        const pos = TRACK_POS[m.track];
        if (!pos) continue;
        x = pos.x; y = pos.y;
      } else if (m.state === 'safezone') {
        const pts = SAFE_LANE_POS[col];
        if (m.sz < 0 || m.sz >= 4) continue;
        x = pts[m.sz].x; y = pts[m.sz].y;
      } else if (m.state === 'home' || m.state === 'graveyard') {
        const h = HOMES[col];
        x = h.x + HOME_SLOTS[mi].dx; y = h.y + HOME_SLOTS[mi].dy;
      } else continue;
      const isGrav = m.state === 'graveyard';
      ctx.beginPath();
      ctx.arc(x, y, 7, 0, Math.PI*2);
      ctx.fillStyle = isGrav ? COLOR_HEX[col] + '80' : COLOR_HEX[col];
      ctx.fill();
      ctx.strokeStyle = isGrav ? 'rgba(255,255,255,0.3)' : (pi === g.turn ? '#ffd700' : 'rgba(0,0,0,.4)');
      ctx.lineWidth = isGrav ? 1 : (pi === g.turn ? 2 : 1);
      ctx.stroke();
      ctx.fillStyle = isGrav ? 'rgba(255,255,255,0.5)' : '#fff';
      ctx.font = 'bold 8px sans-serif';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.fillText(mi+1, x, y);
    }
  }
}

function drawHand(g) {
  const p = g.players[g.turn];
  const area = document.getElementById('handArea');
  if (g.gameOver) { area.innerHTML = ''; return; }
  let html = '';
  for (let i = 0; i < p.hand.length; i++) {
    const c = p.hand[i];
    const sel = i === selectedCardIdx ? ' selected' : '';
    const suitClass = c.red ? ' red' : ' black';
    const name = CARD_NAMES[c.id];
    html += `<div class="card${sel}${suitClass}" onclick="clickCard(${i})">
      <div class="value">${name}</div>
    </div>`;
  }
  area.innerHTML = html;
}

function drawTurnIndicator(g) {
  document.getElementById('turnIndicator').textContent = `Turn: ${COLOR_NAMES[g.players[g.turn].color]}`;
}

function setMsg(m) { document.getElementById('msg').textContent = m; }
function showActions(html) { document.getElementById('actions').innerHTML = html; document.getElementById('actions').style.display = html ? '' : 'none'; }
