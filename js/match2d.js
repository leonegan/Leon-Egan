// Gaffer: 2D canvas match view. Players move in shape, ball has height.
(function (root) {
  const E = root.Engine || require('./talk.js');
  const LINE = { GK: 5, DEF: 24, MID: 46, FWD: 66 };
  const MSHIFT = { defensive: -6, balanced: 0, attacking: 6 };

  // Pure: 11 spots for one side, 0-100 pitch coords. Side 1 is mirrored.
  function shape(formation, side, ballX, mentality) {
    const f = E.FORMATIONS[formation] || E.FORMATIONS['4-4-2'];
    const bx = side === 0 ? ballX : 100 - ballX;
    const out = [];
    for (const pos of ['GK', 'DEF', 'MID', 'FWD']) {
      const n = pos === 'GK' ? 1 : f[pos];
      for (let i = 0; i < n; i++) {
        let x = LINE[pos];
        if (pos !== 'GK') x += (MSHIFT[mentality] || 0) + (bx - 50) * 0.3;
        x = Math.max(2, Math.min(96, x));
        const y = pos === 'GK' ? 50 : 10 + (i + 1) / (n + 1) * 80;
        out.push({ pos, x: side === 0 ? x : 100 - x, y });
      }
    }
    return out;
  }

  const BASE = { 1: 1500, 2: 800, 4: 300 };
  const SIMX = { 1: 1, 2: 1.5, 4: 2.5 };
  const ACTION = ['goal', 'save', 'miss'];

  function create(canvas, state, m, opts) {
    opts = opts || {};
    const ctx = canvas && canvas.getContext ? canvas.getContext('2d') : null;
    const H = state.clubs[m.sides[0].cid], A = state.clubs[m.sides[1].cid];
    const hk = H.kit ? H.kit.home : { c1: H.colour, c2: '#ffffff' };
    const ak = H.kit && A.kit && E.awayKit ? E.awayKit(H, A) : { c1: A.colour === H.colour ? '#eeeeee' : A.colour, c2: '#222222' };
    const grassy = (c) => { const n = parseInt(String(c).slice(1), 16); const r = n >> 16, g = (n >> 8) & 255, b = n & 255; return g > r + 25 && g > b + 15; };
    const kits = [hk, ak].map((k) => (grassy(k.c1) ? { c1: grassy(k.c2) ? '#f2f2f2' : k.c2, c2: k.c1 } : k));
    const r0 = E.seeded ? E.seeded(m.fx.h * 31 + m.fx.a * 7 + (state.round || 0))() : Math.random();
    const weather = opts.weather || (r0 < 0.25 ? 'rain' : r0 < 0.5 ? 'night' : 'clear');
    const v = {
      mode: 'extended', speed: 2, paused: false, frames: 0, weather,
      sprites: [], ghosts: [], ball: { x: 50, y: 50, h: 0, px: 50, py: 50, ph: 0 },
      holder: null, flight: null, script: [], hold: 0, want: 0, hist: [], replaying: null,
      banner: null, ripple: 0, raf: 0, acc: 0, last: 0, t: 0
    };
    const P = (id) => state.players[id];

    function sync() {
      const live = new Set();
      m.sides.forEach((side, si) => side.xi.forEach((id) => {
        live.add(id);
        if (!v.sprites.some((s) => s.id === id)) {
          const fromBench = v.sprites.length >= 22 || v.ghosts.length || m.min > 0;
          const s = { id, si, x: 50, y: fromBench ? 101 : 50, px: 50, py: 50, n: (P(id).num || (id % 30) + 1) };
          v.sprites.push(s);
        }
      }));
      v.sprites = v.sprites.filter((s) => {
        if (live.has(s.id)) return true;
        v.ghosts.push(Object.assign({}, s, { life: 25 }));
        if (v.holder === s) v.holder = null;
        return false;
      });
      place(true);
    }
    // targets from the team shape
    function place(snap) {
      m.sides.forEach((side, si) => {
        const spots = shape(side.formation, si, v.ball.x, side.mentality);
        const mine = v.sprites.filter((s) => s.si === si);
        const order = { GK: 0, DEF: 1, MID: 2, FWD: 3 };
        mine.sort((a, b) => order[P(a.id).pos] - order[P(b.id).pos] || a.id - b.id);
        const used = new Set();
        mine.forEach((s) => {
          let best = null, bd = 1e9;
          spots.forEach((sp, i) => { if (used.has(i)) return; const d = (order[sp.pos] - order[P(s.id).pos]) * 1000 + i; if (Math.abs(d) < bd) { bd = Math.abs(d); best = i; } });
          if (best == null) return;
          used.add(best);
          s.hx = spots[best].x; s.hy = spots[best].y;
          if (snap && m.min === 0) { s.x = s.px = s.hx; s.y = s.py = s.hy; }
        });
      });
    }
    function near(si, x, y, not) {
      let b = null, bd = 1e9;
      v.sprites.forEach((s) => { if (s.si !== si || s === not) return; const d = Math.hypot(s.x - x, s.y - y); if (d < bd) { bd = d; b = s; } });
      return b;
    }
    function kick(to, h, ticks, then) {
      v.flight = { fx: v.ball.x, fy: v.ball.y, tx: to.x, ty: to.y, h, n: ticks, i: 0, then };
      v.holder = null;
    }
    function gk(si) { return v.sprites.find((s) => s.si === si && P(s.id).pos === 'GK'); }

    // queue a scripted chance for an event
    function chance(e) {
      const si = e.side, dir = si === 0 ? 1 : -1, gx = si === 0 ? 100 : 0;
      const shooter = v.sprites.find((s) => s.id === e.pid) || near(si, gx, 50);
      const mid = near(si, 50, 50) || shooter;
      if (!shooter) return;
      const wide = Math.random() < 0.4;
      v.script.push(() => { v.holder = mid; v.hold = 6; });
      v.script.push(() => {
        const wing = near(si, gx - dir * 22, wide ? 12 : 40, null) || mid;
        if (wide) { wing.tx = gx - dir * 14; wing.ty = Math.random() < 0.5 ? 8 : 92; }
        kick({ x: wide ? wing.tx : gx - dir * 28, y: wide ? wing.ty : 45 }, wide ? 4 : 0, 9, () => { v.holder = wing; v.hold = 5; });
      });
      v.script.push(() => {
        shooter.tx = gx - dir * 13; shooter.ty = 42 + Math.random() * 16;
        kick({ x: shooter.tx, y: shooter.ty }, wide ? 9 : 1, wide ? 12 : 8, () => { v.holder = shooter; v.hold = 3; });
      });
      v.script.push(() => {
        const k = gk(1 - si);
        if (e.type === 'goal') {
          kick({ x: gx + dir * 1.5, y: 45 + Math.random() * 10 }, 2 + Math.random() * 3, 7, () => {
            v.ripple = 12; v.banner = { text: 'GOAL!', sub: state.clubs[m.sides[si].cid].name, life: 30, big: true };
            v.ball.h = 0; v.cele = { si, until: 20, s: shooter };
            if (opts.autoReplay !== false && v.mode !== 'full' && v.speed < 4) v.script.unshift(() => replay());
            v.script.push(() => { v.cele = null; v.ball.x = 50; v.ball.y = 50; v.holder = near(1 - si, 50, 50); v.hold = 8; });
          });
        } else if (e.type === 'save') {
          const ty = 44 + Math.random() * 12;
          if (k) { k.tx = gx - dir * 1.5; k.ty = ty; }
          kick({ x: gx - dir * 1.5, y: ty }, 2, 7, () => {
            v.banner = { text: 'SAVE', sub: k ? P(k.id).name : '', life: 18 };
            if (Math.random() < 0.35) {
              v.script.unshift(() => { const tk = near(si, gx - dir * 2, 2); v.ball.x = gx - dir * 0.5; v.ball.y = 1; v.holder = tk; v.hold = 10; v.banner = { text: 'Corner', life: 14 }; },
                () => kick({ x: gx - dir * 9, y: 50 }, 10, 14, () => { v.holder = near(1 - si, gx - dir * 9, 50); v.hold = 4; }));
            } else { v.holder = k; v.hold = 10; }
          });
        } else {
          kick({ x: gx + dir * 3, y: Math.random() < 0.5 ? 40 : 60 }, 8, 9, () => {
            v.banner = { text: 'Wide', sub: P(shooter.id).name, life: 14 }; v.holder = k; v.hold = 14;
          });
        }
      });
    }

    function onMinute(evs) {
      v.want = m.poss[0] >= m.poss[1] ? 0 : 1;
      evs.forEach((e) => {
        if (ACTION.includes(e.type)) chance(e);
        else if (e.type === 'yellow' || e.type === 'red') v.banner = { text: e.type === 'red' ? 'RED CARD' : 'Yellow card', sub: P(e.pid).name, life: 22, card: e.type };
        else if (e.type === 'sub') v.banner = { text: 'Substitution', sub: state.clubs[m.sides[e.side].cid].short || '', life: 18 };
      });
      sync();
    }

    function snapshot() {
      v.hist.push({ s: v.sprites.map((s) => [s.si, s.x, s.y, s.n]), b: [v.ball.x, v.ball.y, v.ball.h] });
      if (v.hist.length > 90) v.hist.shift();
    }
    function step() {
      v.t++;
      if (v.replaying) { v.replaying.i++; if (v.replaying.i >= v.replaying.f.length) v.replaying = null; return; }
      v.sprites.forEach((s) => { s.px = s.x; s.py = s.y; });
      v.ball.px = v.ball.x; v.ball.py = v.ball.y; v.ball.ph = v.ball.h;
      place(false);
      // ball
      if (v.flight) {
        const f = v.flight; f.i++;
        const k = f.i / f.n;
        v.ball.x = f.fx + (f.tx - f.fx) * k; v.ball.y = f.fy + (f.ty - f.fy) * k; v.ball.h = f.h * Math.sin(Math.PI * Math.min(1, k));
        if (f.i >= f.n) { v.flight = null; v.ball.h = 0; if (f.then) f.then(); }
      } else if (v.holder) {
        const dir = v.holder.si === 0 ? 1 : -1;
        v.ball.x = v.holder.x + dir * 0.9; v.ball.y = v.holder.y + 0.4;
        if (--v.hold <= 0) {
          if (v.script.length) v.script.shift()();
          else ambient();
        }
      } else if (v.script.length) v.script.shift()();
      else { v.holder = near(v.want, v.ball.x, v.ball.y); v.hold = 4; }
      // players
      v.sprites.forEach((s) => {
        let tx = s.tx != null ? s.tx : s.hx, ty = s.ty != null ? s.ty : s.hy;
        if (v.cele && s.si === v.cele.si) { const c = v.cele.s; tx = (s.si === 0 ? 96 : 4) - (s === c ? 0 : (s.si === 0 ? 4 : -4)); ty = s === c ? 3 : 6 + (s.id % 5); }
        tx += Math.sin(v.t / 13 + s.id) * 1.2; ty += Math.cos(v.t / 17 + s.id) * 1.2;
        if (v.holder === s) { tx = s.x + (s.si === 0 ? 1.2 : -1.2); ty = s.y; }
        const dx = tx - s.x, dy = ty - s.y, d = Math.hypot(dx, dy), sp = s.tx != null || v.cele ? 1.4 : 0.8;
        if (d > 0.05) { s.x += dx / d * Math.min(d, sp); s.y += dy / d * Math.min(d, sp); }
        if (s.tx != null && d < 1) { s.tx = s.ty = null; }
        s.x = Math.max(0, Math.min(100, s.x)); s.y = Math.max(-3, Math.min(103, s.y));
      });
      if (v.cele && --v.cele.until <= 0 && !v.script.length) v.cele = null;
      v.ghosts.forEach((g) => { g.y += g.y < 50 ? -2 : 2; g.life--; });
      v.ghosts = v.ghosts.filter((g) => g.life > 0);
      if (v.banner && --v.banner.life <= 0) v.banner = null;
      if (v.ripple) v.ripple--;
      snapshot();
    }
    function ambient() {
      const h = v.holder, si = h.si, dir = si === 0 ? 1 : -1;
      const mates = v.sprites.filter((s) => s.si === si && s !== h && Math.hypot(s.x - h.x, s.y - h.y) < 38);
      if (!mates.length) { v.hold = 5; return; }
      const to = mates[Math.floor(Math.random() * mates.length)];
      mates.sort((a, b) => dir * (b.x - a.x));
      const t = Math.random() < 0.6 ? mates[0] : to;
      const d = Math.hypot(t.x - h.x, t.y - h.y);
      const lose = si !== v.want && Math.random() < 0.5;
      const out = !lose && d > 22 && Math.random() < 0.08;
      const tgt = out ? { x: t.x, y: t.y < 50 ? -1 : 101 } : { x: t.x, y: t.y };
      kick(tgt, d > 22 ? 5 : 0, Math.max(5, Math.round(d / 3)), () => {
        if (out) {
          const th = near(1 - si, tgt.x, tgt.y);
          v.ball.y = tgt.y < 50 ? 0 : 100; if (th) { th.tx = tgt.x; th.ty = v.ball.y; }
          v.holder = th; v.hold = 12; v.banner = { text: 'Throw-in', life: 10 };
        } else { v.holder = lose ? near(1 - si, tgt.x, tgt.y) : t; v.hold = 6 + Math.floor(Math.random() * 8); }
      });
    }

    function replay() {
      if (v.hist.length < 20) return;
      v.replaying = { f: v.hist.slice(-60), i: 0 };
    }

    // ---------- drawing ----------
    let W = 0, Hh = 0, bg = null;
    const PAD = { x: 0.04, top: 0.12, bot: 0.08 };
    function size() {
      if (!ctx) return;
      const dpr = Math.min(2, root.devicePixelRatio || 1);
      const w = canvas.clientWidth || 600, h = Math.round(w * 0.62);
      canvas.style.height = h + 'px';
      if (canvas.width !== Math.round(w * dpr)) { canvas.width = Math.round(w * dpr); canvas.height = Math.round(h * dpr); bg = null; }
      W = w; Hh = h; ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    }
    const PX = (x) => W * PAD.x + x / 100 * W * (1 - 2 * PAD.x);
    const PY = (y) => Hh * PAD.top + y / 100 * Hh * (1 - PAD.top - PAD.bot);
    function background() {
      const c = document.createElement('canvas'); c.width = canvas.width; c.height = canvas.height;
      const g = c.getContext('2d'); const dpr = canvas.width / W; g.setTransform(dpr, 0, 0, dpr, 0, 0);
      const night = weather === 'night';
      g.fillStyle = night ? '#070b12' : '#141b24'; g.fillRect(0, 0, W, Hh);
      const rnd = E.seeded ? E.seeded(m.fx.h * 97 + 5) : Math.random;
      const cols = [kits[0].c1, kits[0].c2, kits[1].c1, '#8a8f99', '#c9c2b5', '#3a4250'];
      for (let i = 0; i < 1400; i++) {
        const top = rnd() < 0.6, y = top ? rnd() * PY(-6) : PY(104) + rnd() * (Hh - PY(104));
        g.fillStyle = cols[Math.floor(rnd() * cols.length)]; g.globalAlpha = 0.35 + rnd() * 0.4;
        g.fillRect(rnd() * W, y, 2, 2);
      }
      g.globalAlpha = 1;
      // advertising boards
      const ads = ['GAFFER', 'EMERALD BANK', 'NORTHWIND', 'HALO MOBILE', 'KESTREL AIR'];
      g.font = `700 ${Math.max(7, W * 0.014)}px system-ui`; g.textBaseline = 'middle'; g.textAlign = 'center';
      const bw = W / 8;
      for (let i = 0; i < 8; i++) {
        g.fillStyle = i % 2 ? '#1d3a5c' : '#0e5a3a'; g.fillRect(i * bw, PY(-6), bw - 1, PY(-1.5) - PY(-6));
        g.fillStyle = '#e8eef5'; g.fillText(ads[i % ads.length], i * bw + bw / 2, (PY(-6) + PY(-1.5)) / 2);
      }
      // grass stripes
      for (let i = 0; i < 14; i++) { g.fillStyle = i % 2 ? '#2f7d3a' : '#348a40'; g.fillRect(PX(i * 100 / 14), PY(-1), PX(100 / 14) - PX(0) + 1, PY(101) - PY(-1)); }
      g.strokeStyle = 'rgba(255,255,255,.85)'; g.lineWidth = Math.max(1, W / 500);
      const rect = (x1, y1, x2, y2) => g.strokeRect(PX(x1), PY(y1), PX(x2) - PX(x1), PY(y2) - PY(y1));
      rect(0, 0, 100, 100); g.beginPath(); g.moveTo(PX(50), PY(0)); g.lineTo(PX(50), PY(100)); g.stroke();
      const rx = PX(8.7) - PX(0), ry = PY(13.5) - PY(0);
      g.beginPath(); g.ellipse(PX(50), PY(50), rx, ry, 0, 0, 7); g.stroke();
      [[0, 1], [100, -1]].forEach(([x, d]) => {
        rect(Math.min(x, x + d * 15.7), 20.4, Math.max(x, x + d * 15.7), 79.6);
        rect(Math.min(x, x + d * 5.2), 36.8, Math.max(x, x + d * 5.2), 63.2);
        g.fillStyle = '#fff'; g.beginPath(); g.arc(PX(x + d * 10.5), PY(50), 1.6, 0, 7); g.fill();
        g.beginPath(); g.ellipse(PX(x + d * 10.5), PY(50), rx, ry, 0, d > 0 ? -0.93 : Math.PI - 0.93, d > 0 ? 0.93 : Math.PI + 0.93); g.stroke();
      });
      g.beginPath(); g.arc(PX(50), PY(50), 1.6, 0, 7); g.fill();
      if (night) [[0, 0], [W, 0], [0, Hh], [W, Hh]].forEach(([x, y]) => {
        const gr = g.createRadialGradient(x, y, 0, x, y, W * 0.5); gr.addColorStop(0, 'rgba(255,250,220,.22)'); gr.addColorStop(1, 'rgba(255,250,220,0)');
        g.fillStyle = gr; g.fillRect(0, 0, W, Hh);
      });
      const vg = g.createRadialGradient(W / 2, Hh / 2, W * 0.2, W / 2, Hh / 2, W * 0.7); vg.addColorStop(0, 'rgba(0,0,0,0)'); vg.addColorStop(1, night ? 'rgba(0,0,0,.45)' : 'rgba(0,0,0,.25)');
      g.fillStyle = vg; g.fillRect(0, 0, W, Hh);
      bg = c;
    }
    function goals() {
      [[0, -1], [100, 1]].forEach(([x, d]) => {
        const bulge = v.ripple && ((x === 100 && v.ball.x > 99) || (x === 0 && v.ball.x < 1)) ? Math.sin(v.ripple) * 0.6 : 0;
        const x1 = PX(x), x2 = PX(x + d * (2.2 + bulge)), y1 = PY(44.6), y2 = PY(55.4);
        ctx.strokeStyle = 'rgba(255,255,255,.35)'; ctx.lineWidth = 0.6;
        for (let i = 0; i <= 6; i++) { const y = y1 + (y2 - y1) * i / 6; ctx.beginPath(); ctx.moveTo(x1, y); ctx.lineTo(x2, y); ctx.stroke(); }
        for (let i = 0; i <= 3; i++) { const xx = x1 + (x2 - x1) * i / 3; ctx.beginPath(); ctx.moveTo(xx, y1); ctx.lineTo(xx, y2); ctx.stroke(); }
        ctx.strokeStyle = '#fff'; ctx.lineWidth = 2; ctx.beginPath(); ctx.moveTo(x1, y1); ctx.lineTo(x2, y1); ctx.lineTo(x2, y2); ctx.lineTo(x1, y2); ctx.stroke();
      });
    }
    const contrast = (c) => (E.contrast ? E.contrast(c) : '#fff');
    function player(x, y, si, n, isGk, hold, alpha) {
      const r = Math.max(4.5, W * 0.0105);
      ctx.globalAlpha = alpha == null ? 1 : alpha;
      ctx.fillStyle = 'rgba(0,0,0,.35)'; ctx.beginPath(); ctx.ellipse(x + r * 0.35, y + r * 0.55, r, r * 0.55, 0, 0, 7); ctx.fill();
      const fill = isGk ? (si === 0 ? '#e3cf2b' : '#2bc4c4') : kits[si].c1;
      ctx.fillStyle = fill; ctx.strokeStyle = isGk ? '#222' : kits[si].c2; ctx.lineWidth = Math.max(1, r * 0.25);
      ctx.beginPath(); ctx.arc(x, y, r, 0, 7); ctx.fill(); ctx.stroke();
      if (hold) { ctx.strokeStyle = '#fff'; ctx.lineWidth = 1.2; ctx.beginPath(); ctx.arc(x, y, r + 3, 0, 7); ctx.stroke(); }
      if (r >= 6) { ctx.fillStyle = contrast(fill); ctx.font = `700 ${Math.round(r * 1.05)}px system-ui`; ctx.textAlign = 'center'; ctx.textBaseline = 'middle'; ctx.fillText(n, x, y + 0.5); }
      ctx.globalAlpha = 1;
    }
    function draw(a) {
      size();
      if (!bg) background();
      ctx.clearRect(0, 0, W, Hh);
      ctx.drawImage(bg, 0, 0, W, Hh);
      goals();
      const L = (p, c) => p + (c - p) * a;
      let bx, by, bh;
      if (v.replaying) {
        const f = v.replaying.f[Math.min(v.replaying.i, v.replaying.f.length - 1)];
        f.s.forEach(([si, x, y, n]) => player(PX(x), PY(y), si, n, false, false));
        [bx, by, bh] = f.b;
      } else {
        v.ghosts.forEach((g) => player(PX(g.x), PY(g.y), g.si, g.n, false, false, g.life / 25));
        v.sprites.forEach((s) => player(PX(L(s.px, s.x)), PY(L(s.py, s.y)), s.si, s.n, P(s.id).pos === 'GK', v.holder === s));
        bx = L(v.ball.px, v.ball.x); by = L(v.ball.py, v.ball.y); bh = L(v.ball.ph, v.ball.h);
      }
      const br = Math.max(2.5, W * 0.005) * (1 + bh / 20);
      ctx.fillStyle = 'rgba(0,0,0,.4)'; ctx.beginPath(); ctx.ellipse(PX(bx) + bh * 0.6, PY(by) + 1, br, br * 0.5, 0, 0, 7); ctx.fill();
      ctx.fillStyle = '#fff'; ctx.strokeStyle = '#222'; ctx.lineWidth = 0.8; ctx.beginPath(); ctx.arc(PX(bx), PY(by) - bh * 2, br, 0, 7); ctx.fill(); ctx.stroke();
      if (weather === 'rain') {
        ctx.strokeStyle = 'rgba(200,215,235,.35)'; ctx.lineWidth = 1; ctx.beginPath();
        for (let i = 0; i < 90; i++) { const x = (i * 97 + v.frames * 7) % W, y = (i * 53 + v.frames * 19) % Hh; ctx.moveTo(x, y); ctx.lineTo(x - 3, y + 9); }
        ctx.stroke(); ctx.fillStyle = 'rgba(40,55,75,.15)'; ctx.fillRect(0, 0, W, Hh);
      }
      if (v.replaying) {
        ctx.fillStyle = 'rgba(0,0,0,.55)'; ctx.fillRect(0, 0, W, Hh * 0.07); ctx.fillRect(0, Hh * 0.93, W, Hh * 0.07);
        ctx.fillStyle = '#ff4d4d'; ctx.font = `800 ${Math.max(10, W * 0.022)}px system-ui`; ctx.textAlign = 'left'; ctx.textBaseline = 'middle'; ctx.fillText('● REPLAY', 10, Hh * 0.035);
      }
      if (v.banner) {
        const b = v.banner, fs = Math.max(12, W * (b.big ? 0.06 : 0.028));
        ctx.font = `800 ${fs}px system-ui`; ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
        const w = ctx.measureText(b.text).width + 40;
        ctx.fillStyle = 'rgba(8,14,22,.78)'; ctx.fillRect(W / 2 - w / 2, Hh * 0.38, w, fs * (b.sub ? 2.4 : 1.6));
        if (b.card) { ctx.fillStyle = b.card === 'red' ? '#e23b3b' : '#f2cf1d'; ctx.fillRect(W / 2 - w / 2 + 10, Hh * 0.38 + 6, fs * 0.55, fs * 0.8); }
        ctx.fillStyle = b.big ? '#2fd28a' : '#fff'; ctx.fillText(b.text, W / 2, Hh * 0.38 + fs * 0.8);
        if (b.sub) { ctx.fillStyle = '#c8d3df'; ctx.font = `600 ${fs * 0.45}px system-ui`; ctx.fillText(b.sub, W / 2, Hh * 0.38 + fs * 1.75); }
      }
    }
    function loop(now) {
      v.raf = root.requestAnimationFrame(loop);
      v.frames++;
      const dt = Math.min(250, now - (v.last || now)); v.last = now;
      const tickMs = 100 / (SIMX[v.speed] || 1);
      if (!v.paused) { v.acc += v.replaying ? dt * (SIMX[v.speed] || 1) / 1 : dt; while (v.acc >= tickMs) { v.acc -= tickMs; step(); } }
      draw(Math.min(1, v.acc / tickMs));
    }

    sync();
    if (ctx && root.requestAnimationFrame) v.raf = root.requestAnimationFrame(loop);

    return {
      sync, onMinute, replay,
      spriteCount: (si) => v.sprites.filter((s) => s.si === si).length,
      has: (id) => v.sprites.some((s) => s.id === id),
      setMode(md) { if (['key', 'extended', 'full'].includes(md)) v.mode = md; },
      setSpeed(s) { v.speed = s; },
      pause(p) { v.paused = !!p; },
      get frames() { return v.frames; },
      get weather() { return weather; },
      minuteDelay(evs, speed) {
        const base = BASE[speed] || 800, mul = SIMX[speed] || 1;
        const act = evs.filter((e) => ACTION.includes(e.type));
        if (act.length) {
          const goal = act.some((e) => e.type === 'goal');
          let ms = act.length * 4200 / mul + (goal ? 2200 / mul : 0);
          if (goal && v.mode !== 'full' && speed < 4) ms += 6000;
          return Math.max(base, ms);
        }
        const other = evs.some((e) => e.type === 'red' || e.type === 'yellow' || e.type === 'sub');
        if (v.mode === 'full') return base;
        if (v.mode === 'extended') return other ? base : base * 0.45;
        return other ? base * 0.6 : base * 0.12;
      },
      destroy() { if (v.raf && root.cancelAnimationFrame) root.cancelAnimationFrame(v.raf); v.raf = 0; }
    };
  }

  const M2D = { shape, create };
  root.M2D = M2D;
  if (typeof module !== 'undefined' && module.exports) module.exports = M2D;
})(typeof window !== 'undefined' ? window : globalThis);
