/* Gaffer — user interface */
(function () {
  'use strict';
  const E = window.Engine;
  const KEY = 'gaffer-save-v2';
  let S = null;
  const UI = {
    view: 'home', squadTab: 'overview', sort: { k: 'pos', d: 1 }, comp: null, compTab: 'table',
    mk: { pos: 'ALL', league: 'ALL', age: 40, min: 0, price: 0, short: false, q: '', sort: 'ovr' },
    inboxSel: null, newsLg: 'ALL', startLg: 'IRL', trainSort: 'pos'
  };
  const app = document.getElementById('app');
  const modalRoot = document.getElementById('modal');

  // ---------- Helpers ----------
  const esc = (s) => String(s == null ? '' : s).replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
  function eur(n) {
    const s = n < 0 ? '-' : ''; n = Math.abs(n);
    if (n >= 1e6) return s + '€' + (n / 1e6).toFixed(n >= 1e7 ? 1 : 2) + 'M';
    if (n >= 1e3) return s + '€' + Math.round(n / 1e3) + 'K';
    return s + '€' + Math.round(n);
  }
  const me = () => S.clubs[S.userClub];
  const P = (id) => S.players[id];
  const lgOf = (c) => E.LEAGUES.find((l) => l.id === c.league);
  const ovr = (p) => E.ovr(p);
  const ovrCls = (o) => (o >= 75 ? 'great' : o >= 65 ? 'good' : o >= 55 ? 'ok' : 'low');
  const ovrB = (o) => `<span class="ovr ${ovrCls(o)}">${o}</span>`;
  const posB = (pos) => `<span class="pos pos-${pos}">${pos}</span>`;
  const av = (v) => `<span class="av a${v >= 80 ? 4 : v >= 68 ? 3 : v >= 55 ? 2 : v >= 40 ? 1 : 0}">${v}</span>`;
  const crest = (c, size) => `<span class="crest svgc ${size || ''}" title="${esc(c.name)}">${E.crestSVG(c)}</span>`;
  const FA_CREST = '<span class="crest svgc lg"><svg viewBox="0 0 40 46"><path d="M4 4h32v18c0 12-8 18-16 22C12 40 4 34 4 22z" fill="#42566c" stroke="#8aa0b6" stroke-width="2"/><text x="20" y="28" text-anchor="middle" font-size="12" font-weight="800" fill="#fff">FA</text></svg></span>';
  const face = (p, md, cls) => `<span class="face ${cls || ''}">${E.faceSVG(p, md || E.mood(p))}</span>`;
  function stadiumOf(c) {
    const r = E.seeded(c.id * 131 + 7);
    const names = ['Park', 'Road', 'Arena', 'Stadium', 'Ground', 'Lane'];
    const short = c.name.replace(/^(FC|AC|AS|CD|SC|US|SV|RC)\s+|\s+(FC|AFC|United|City|Rovers|Athletic|Town)$/g, '');
    return { name: `${short} ${names[Math.floor(r() * names.length)]}`, cap: Math.round((3000 + Math.pow(c.rep, 2) * 6 + r() * 4000) / 100) * 100, built: 1890 + Math.floor(r() * 120) };
  }
  const clubL = (c, size) => `<span class="cl">${crest(c, size || 'sm')}${esc(c.name)}</span>`;
  const formB = (arr) => `<span class="form">${arr.map((x) => `<span class="${x}">${x}</span>`).join('')}</span>`;
  const fitB = (f) => `<span class="fit" title="Fitness ${f}%"><i style="width:${f}%;background:${f >= 85 ? '#2fd28a' : f >= 65 ? '#e8c04a' : '#ef5b5b'}"></i></span>`;
  const rCls = (r) => (r >= 7 ? 'hi' : r >= 6 ? 'md' : 'lo');
  const moraleTxt = (m) => (m >= 85 ? 'Superb' : m >= 70 ? 'Good' : m >= 55 ? 'Okay' : m >= 40 ? 'Poor' : 'Very poor');
  const stars = (v) => { const n = Math.round(v / 20 * 2) / 2; return '★'.repeat(Math.floor(n)) + (n % 1 ? '½' : '') ; };
  function save() { try { localStorage.setItem(KEY, JSON.stringify(S)); } catch (e) { toast('Could not save: browser storage is full.'); } }
  function loadSave() { try { const s = JSON.parse(localStorage.getItem(KEY)); return s && s.version === 2 ? s : null; } catch (e) { return null; } }
  function commit() { save(); render(); }
  let toastT = null;
  function toast(t, undoFn) {
    const el = document.getElementById('toast');
    el.innerHTML = `<span>${esc(t)}</span>${undoFn ? ' <button class="btn sm" data-act="undo">Undo</button>' : ''}`;
    UI.undo = undoFn || null;
    el.hidden = false; el.classList.remove('show'); void el.offsetWidth; el.classList.add('show');
    clearTimeout(toastT); toastT = setTimeout(() => { el.hidden = true; UI.undo = null; }, undoFn ? 5000 : 3200);
  }
  // Snapshot part of the save, run a change, and offer Undo.
  function withUndo(label, keys, change) {
    const snap = keys.map((k) => JSON.stringify(k.get()));
    change();
    commit();
    toast(label, () => { keys.forEach((k, i) => k.set(JSON.parse(snap[i]))); commit(); toast('Undone.'); });
  }
  const reduceMotion = () => window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  function countUps() {
    document.querySelectorAll('[data-count]').forEach((el) => {
      const to = +el.dataset.count, from = +(el.dataset.from || to);
      if (from === to || reduceMotion()) { el.textContent = eur(to); return; }
      const t0 = performance.now(), dur = 650;
      const step = (now) => { const k = Math.min(1, (now - t0) / dur); const e = 1 - Math.pow(1 - k, 3); el.textContent = eur(Math.round(from + (to - from) * e)); if (k < 1) requestAnimationFrame(step); };
      requestAnimationFrame(step);
    });
  }
  // FM-style processing overlay: dates tick forward to match day.
  function processing(done) {
    const end = E.dateOf(S);
    const start = new Date(end); start.setDate(start.getDate() - 13);
    const ov = document.createElement('div');
    ov.className = 'processing';
    ov.innerHTML = `<div class="proc-box"><small>Processing</small><b id="proc-date"></b><div class="bar"><i id="proc-bar"></i></div><small id="proc-note">Training, scouting and news…</small><small class="muted">Tap to skip</small></div>`;
    document.body.appendChild(ov);
    const dur = reduceMotion() ? 150 : 1100, t0 = performance.now();
    const notes = ['Training sessions', 'Scouting reports', 'Medical updates', 'Media requests', 'Match preparation'];
    let finished = false;
    const finish = () => { if (finished) return; finished = true; ov.remove(); done(); };
    ov.addEventListener('click', finish);
    const step = (now) => {
      if (finished) return;
      const k = Math.min(1, (now - t0) / dur);
      const d = new Date(start); d.setDate(start.getDate() + Math.round(13 * k));
      document.getElementById('proc-date').textContent = E.dateText(d);
      document.getElementById('proc-bar').style.width = (k * 100) + '%';
      document.getElementById('proc-note').textContent = notes[Math.min(notes.length - 1, Math.floor(k * notes.length))] + '…';
      if (k < 1) requestAnimationFrame(step); else setTimeout(finish, 120);
    };
    requestAnimationFrame(step);
  }
  function openModal(html, wide) { modalRoot.innerHTML = `<div class="modal ${wide ? 'wide' : ''}">${html}</div>`; modalRoot.hidden = false; }
  function ask(text, yes, fn) {
    UI.pending = fn;
    openModal(`<div class="modal-head"><h2>Are you sure?</h2><button class="x" data-act="close">×</button></div><p>${esc(text)}</p><div class="row"><button class="btn primary" data-act="askyes">${esc(yes)}</button><button class="btn" data-act="close">Cancel</button></div>`);
  }
  function closeModal() { modalRoot.hidden = true; modalRoot.innerHTML = ''; }
  function status(p) {
    const out = [];
    if (p.inj > 0) out.push(`<span class="status inj">INJ ${p.inj * 2}w</span>`);
    if (p.ban > 0) out.push(`<span class="status ban">BAN ${p.ban}</span>`);
    if (p.club === S.userClub) {
      if (S.tactics.xi.includes(p.id)) out.push('<span class="status xi">XI</span>');
      else if (S.tactics.bench.includes(p.id)) out.push('<span class="status sub">SUB</span>');
      if (p.listed) out.push('<span class="status list">LISTED</span>');
    }
    return out.join(' ');
  }
  const posName = { GK: 'Goalkeeper', DEF: 'Defender', MID: 'Midfielder', FWD: 'Forward' };

  // ---------- Start screen ----------
  function renderStart() {
    const saved = loadSave();
    const lg = E.LEAGUES.find((l) => l.id === UI.startLg);
    const li = E.LEAGUES.indexOf(lg);
    app.innerHTML = `<div class="start">
      <div class="logo">Gaff<span>er</span></div>
      <p class="muted" style="font-size:1.1rem">Football management. Six leagues, 60 clubs, 1,300+ players. All made up — all yours to manage.</p>
      ${saved ? `<div class="panel" style="margin:18px 0"><div class="spread"><div><h2>Continue career</h2><small>${esc(saved.manager)} · ${esc(saved.clubs[saved.userClub].name)} · Season ${saved.season}/${String(saved.season + 1).slice(2)} · Round ${saved.round + 1}</small></div><button class="btn primary" data-act="load">Continue ▸</button></div></div>` : ''}
      <div class="panel" style="margin-top:18px">
        <h2>New career</h2>
        <p><label>Manager name<br><input id="mgr" maxlength="30" placeholder="Your name" style="width:260px"></label></p>
        <h3>Choose a league</h3>
        <div class="lg-pick">${E.LEAGUES.map((l) => `<button class="btn ${l.id === UI.startLg ? 'on' : ''}" data-act="startlg" data-lg="${l.id}">${l.flag} ${esc(l.name)}</button>`).join('')}</div>
        <h3>Choose a club</h3>
        <p class="muted">Top clubs have money and big targets. Small clubs are a real challenge.</p>
        <div class="club-grid">${lg.clubs.map((name, i) => {
          const rep = Math.round(lg.strength + 12 - i * 2.5);
          const target = i === 0 ? 'Win the league' : `Top ${Math.min(10, i + 2)}`;
          return `<button class="club-pick" data-act="newgame" data-lg="${lg.id}" data-i="${i}"><span class="crest lg" style="background:${['#1f7a3a', '#9b1c1c', '#c0392b', '#2c3e91', '#16a085', '#8e44ad', '#d35400', '#2980b9', '#b7950b', '#117864', '#6d214f', '#34495e'][(i + li * 3) % 12]}">${esc(name.replace(/^(FC|AC|AS|CD|CF|SD|UD|US|SC|SV|TSV|VfB|RC|1\. FC|SpVgg|Real|Club|Racing|Unión|Atlético|Deportivo|Sporting|Virtus|Unione|Polisportiva|Olympique|Stade|Étoile|Eintracht|Fortuna|Viktoria|Atletico)\s+/i, '').slice(0, 3).toUpperCase())}</span><span><b>${esc(name)}</b><small>Reputation ${stars(rep - 30)} </small><small>Budget ${eur(E.startMoney(li, i))} · ${target}</small></span></button>`;
        }).join('')}</div>
      </div></div>`;
  }

  // ---------- Shell ----------
  const ICON = {
    home: 'M3 11 12 4l9 7v9h-6v-6H9v6H3z', inbox: 'M3 6h18v12H3zM3 6l9 7 9-7', squad: 'M9 11a3 3 0 1 0 0-6 3 3 0 0 0 0 6zm8 1a2.5 2.5 0 1 0 0-5M3 20c0-4 3-6 6-6s6 2 6 6M15 14c3 0 6 1.5 6 5',
    tactics: 'M4 3h16v18H4zM4 12h16M12 3v4M12 17v4M9 12a3 3 0 0 1 6 0', training: 'M6 8v8M18 8v8M3 10v4M21 10v4M6 12h12',
    matches: 'M4 5h16v15H4zM4 10h16M9 3v4M15 3v4', comps: 'M8 4h8v5a4 4 0 0 1-8 0zM5 5H3a3 3 0 0 0 5 3M19 5h2a3 3 0 0 1-5 3M12 13v4M8 20h8M10 17h4',
    transfers: 'M4 8h14l-4-4M20 16H6l4 4', analysis: 'M4 20V10M10 20V4M16 20v-8M22 20H2', news: 'M4 5h13v14H6a2 2 0 0 1-2-2zM17 9h3v8a2 2 0 0 1-2 2M7 9h7M7 13h7',
    club: 'M3 20h18M5 20V9l7-5 7 5v11M9 20v-5h6v5'
  };
  const icon = (k) => `<svg viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="${ICON[k]}"/></svg>`;
  const NAV = [
    ['home', 'Home'], ['inbox', 'Inbox'], ['squad', 'Squad'], ['tactics', 'Tactics'],
    ['training', 'Training'], ['matches', 'Matches'], ['comps', 'Competitions'],
    ['transfers', 'Transfers'], ['analysis', 'Analysis'], ['news', 'News'], ['club', 'Club']
  ];
  const TITLE = { home: 'Home', inbox: 'Inbox', squad: 'Squad', tactics: 'Tactics', training: 'Training', matches: 'Matches', comps: 'Competitions', transfers: 'Transfer Market', analysis: 'Analysis', news: 'News', club: 'Club & Board' };

  function render() {
    if (!S) return renderStart();
    E.ensure(S);
    const c = me();
    const unread = S.inbox.filter((m) => !m.read).length;
    const contLabel = S.sacked ? 'Job offers' : S.seasonOver ? 'Next season' : 'Continue';
    app.innerHTML = `<div class="shell">
      <aside class="side">
        <div class="side-club">${crest(c, 'lg')}<div><b>${esc(c.name)}</b><small>${lgOf(c).flag} ${esc(lgOf(c).name)}</small></div></div>
        <nav>${NAV.map(([k, l]) => `<button class="nav ${UI.view === k ? 'on' : ''}" data-act="view" data-v="${k}" aria-label="${l}"${UI.view === k ? ' aria-current="page"' : ''}><span class="ic">${icon(k)}</span>${l}${k === 'inbox' && unread ? `<span class="badge">${unread}</span>` : ''}</button>`).join('')}</nav>
        <div class="side-foot"><small>${esc(S.manager)}</small><button class="link" data-act="menu">Main menu</button></div>
      </aside>
      <div class="mainwrap">
        <header class="topbar">
          <div class="crumbs"><h1>${TITLE[UI.view]}</h1><small>${esc(c.name)} · Season ${S.season}/${String(S.season + 1).slice(2)}</small></div>
          <div class="tb-info">
            <div><small>Date</small><b>${E.dateText(E.dateOf(S))}</b></div>
            <div><small>Bank</small><b class="${c.money < 0 ? 'neg' : ''}" data-count="${c.money}" data-from="${UI.prevMoney == null ? c.money : UI.prevMoney}">${eur(UI.prevMoney == null ? c.money : UI.prevMoney)}</b></div>
            <div><small>Transfers</small><b class="${E.windowOpen(S) ? 'pos-c' : ''}">${E.windowOpen(S) ? 'Window open' : 'Closed'}</b></div>
          </div>
          <button class="continue" data-act="continue">${contLabel} ▸</button>
        </header>
        <main class="content ${UI.lastView !== UI.view ? 'enter' : ''}">${VIEWS[UI.view]()}</main>
      </div></div>`;
    UI.lastView = UI.view;
    countUps();
    UI.prevMoney = c.money;
  }

  // ---------- Home ----------
  function vHome() {
    const c = me();
    const fx = E.userFixture(S);
    const t = E.leagueTable(S, c.league);
    const myIdx = t.findIndex((r) => r.id === c.id);
    let next;
    if (S.sacked) next = `<div class="warnbox">You have been sacked. Press <b>Job offers</b> to find a new club.</div>`;
    else if (S.seasonOver) {
      const h = S.history[S.history.length - 1];
      next = `<h2>Season ${h.season}/${String(h.season + 1).slice(2)} is over</h2><p>Champions: <b>${esc(S.clubs[h.champions[c.league]].name)}</b>. You finished <b>${E.ordinal(h.pos)}</b> (target ${E.ordinal(h.target)}).</p><p>${h.pos <= h.target ? '✅ The board is happy.' : '⚠️ The board expected more.'} Prize money: <b>${eur(h.prize)}</b>.</p><button class="btn primary" data-act="continue">Start next season ▸</button>`;
    } else {
      const home = fx.h === c.id;
      const opp = S.clubs[home ? fx.a : fx.h];
      const oRow = t.find((r) => r.id === opp.id);
      const H = home ? c : opp, A = home ? opp : c;
      const hRow = t.find((r) => r.id === H.id), aRow = t.find((r) => r.id === A.id);
      next = `<div class="spread"><h3>Next match</h3><small>${lgOf(c).name} · Round ${S.round + 1} of ${E.totalRounds(S)}</small></div>
        <div class="nextmatch">
          <div class="team-big">${crest(H, 'xl')}<b>${esc(H.name)}</b><small>${E.ordinal(t.indexOf(hRow) + 1)} · ${formB(hRow.form.slice(-5))}</small></div>
          <div><div class="vs">VS</div><small>${E.dateText(E.dateOf(S))}<br>15:00</small></div>
          <div class="team-big">${crest(A, 'xl')}<b>${esc(A.name)}</b><small>${E.ordinal(t.indexOf(aRow) + 1)} · ${formB(aRow.form.slice(-5))}</small></div>
        </div>
        <div class="row" style="justify-content:center;margin-top:6px"><button class="btn primary" data-act="continue">Go to match day ▸</button><button class="btn" data-act="view" data-v="tactics">Tactics</button><button class="btn" data-act="view" data-v="analysis">Scout ${esc(opp.name)}</button></div>
        <p class="muted" style="text-align:center;margin:8px 0 0">Opponent manager: ${esc(opp.manager)} · usual shape ${esc(opp.formation)} · ${oRow.pts} pts</p>`;
    }
    const around = t.slice(Math.max(0, Math.min(myIdx - 3, t.length - 7)), Math.max(7, Math.min(t.length, myIdx + 4)));
    const squad = E.squadOf(S, c);
    const injured = squad.filter((p) => p.inj > 0), banned = squad.filter((p) => p.ban > 0), tired = squad.filter((p) => p.fit < 70 && p.inj === 0);
    const needReply = S.inbox.filter((m) => m.scenario && m.choices && !m.done).length + S.offers.length;
    const lastLogs = S.userLog.filter((l) => l.season === S.season).slice(-5);
    return `<div class="grid g3">
      <div class="panel span2">${next}</div>
      <div class="panel"><h3>Board & fans</h3>
        ${meter('Board', S.board.conf)}${meter('Fans', S.board.fans)}
        <p class="muted" style="margin:6px 0 0">Target: <b style="color:var(--text)">${E.targetText(E.boardTarget(S, c))}</b></p>
        ${needReply ? `<div class="warnbox" style="margin-top:10px">${needReply} item${needReply > 1 ? 's' : ''} need your answer. <button class="link" data-act="view" data-v="inbox">Open inbox</button></div>` : ''}
      </div>
      <div class="panel"><div class="panel-head"><h3>League</h3><button class="link" data-act="view" data-v="comps">Full table</button></div>${miniTable(t, around)}</div>
      <div class="panel"><div class="panel-head"><h3>Inbox</h3><button class="link" data-act="view" data-v="inbox">All</button></div>
        ${S.inbox.slice(0, 4).map((m) => `<div class="feed-item click" data-act="openmsg" data-id="${m.id}" style="cursor:pointer"><b>${esc(m.title)}</b><small>${m.scenario && m.choices && !m.done ? '<span style="color:var(--warn)">Needs reply · </span>' : ''}${esc(m.body.split('\n')[0]).slice(0, 90)}</small></div>`).join('')}
      </div>
      <div class="panel"><div class="panel-head"><h3>Latest news</h3><button class="link" data-act="view" data-v="news">All news</button></div>
        ${S.news.slice(0, 5).map(newsItem).join('')}
      </div>
      <div class="panel"><h3>Squad status</h3>
        <p>🩹 Injured: <b>${injured.length}</b> ${injured.slice(0, 3).map((p) => esc(p.name) + ` (${p.inj * 2}w)`).join(', ')}</p>
        <p>🟥 Suspended: <b>${banned.length}</b> ${banned.slice(0, 3).map((p) => esc(p.name)).join(', ')}</p>
        <p>🔋 Low fitness: <b>${tired.length}</b> ${tired.slice(0, 3).map((p) => esc(p.name) + ` (${p.fit}%)`).join(', ')}</p>
        <p>Training: <b>${E.TRAINING_FOCUS[S.training.focus].label}</b>, ${E.INTENSITY[S.training.intensity].label.toLowerCase()} intensity</p>
      </div>
      <div class="panel"><h3>Recent results</h3>
        ${lastLogs.length ? lastLogs.slice().reverse().map((l) => `<div class="spread feed-item click" data-act="report" data-i="${S.userLog.indexOf(l)}" style="cursor:pointer"><span>${formB([l.gf > l.ga ? 'W' : l.gf < l.ga ? 'L' : 'D'])} ${l.home ? 'vs' : '@'} ${esc(S.clubs[l.opp].name)}</span><b>${l.gf}-${l.ga}</b></div>`).join('') : '<p class="muted">No matches yet this season.</p>'}
      </div>
      <div class="panel"><h3>Top performers</h3>
        ${squad.filter((p) => p.rn).sort((a, b) => E.avgRating(b) - E.avgRating(a)).slice(0, 5).map((p) => `<div class="rt click" data-act="player" data-id="${p.id}" style="cursor:pointer">${posB(p.pos)}<span>${esc(p.name)} <small>${p.goals}G ${p.assists}A</small></span><span class="r ${rCls(E.avgRating(p))}">${E.avgRating(p).toFixed(2)}</span></div>`).join('') || '<p class="muted">Play a match first.</p>'}
      </div>
    </div>`;
  }
  function meter(label, v) {
    const col = v >= 65 ? 'var(--accent)' : v >= 40 ? 'var(--warn)' : 'var(--bad)';
    return `<div class="meter"><span>${label}</span><div class="bar"><i style="width:${v}%;background:${col}"></i></div><small style="color:${col};font-weight:700">${E.boardMood(v)}</small></div>`;
  }
  function miniTable(t, rows) {
    return `<table class="t"><thead><tr><th>#</th><th>Club</th><th class="num">P</th><th class="num">GD</th><th class="num">Pts</th></tr></thead><tbody>${rows.map((r) => `<tr class="${r.id === S.userClub ? 'me' : ''}"><td>${t.indexOf(r) + 1}</td><td>${clubL(S.clubs[r.id])}</td><td class="num">${r.p}</td><td class="num">${r.gf - r.ga}</td><td class="num"><b>${r.pts}</b></td></tr>`).join('')}</tbody></table>`;
  }
  function newsItem(n) {
    const d = new Date(n.date).toLocaleDateString('en-IE', { day: 'numeric', month: 'short' });
    return `<div class="feed-item"><div class="row" style="gap:6px"><span class="tag ${esc(n.tag)}">${esc(n.tag)}</span><small>${d}${n.league ? ' · ' + E.LEAGUES.find((l) => l.id === n.league).flag : ''}</small></div><b>${esc(n.headline)}</b>${n.body ? `<small>${esc(n.body)}</small>` : ''}</div>`;
  }

  // ---------- Inbox ----------
  function vInbox() {
    if (UI.inboxSel == null && S.inbox[0]) UI.inboxSel = S.inbox[0].id;
    const m = S.inbox.find((x) => x.id === UI.inboxSel);
    if (m && !m.read) { m.read = true; save(); }
    let body = '<p class="muted">No messages.</p>';
    if (m) {
      const offer = m.offer != null ? S.offers.find((o) => o.id === m.offer) : null;
      const d = E.dateText(E.dateOf(Object.assign({}, S, { season: m.season }), m.round));
      body = `<small>${d}</small><h2 style="margin:4px 0 14px;font-size:1.3rem">${esc(m.title)}</h2><div class="msg-body">${esc(m.body)}</div>
        ${m.pid != null && P(m.pid) ? `<p><button class="link" data-act="player" data-id="${m.pid}">View ${esc(P(m.pid).name)}'s profile</button></p>` : ''}
        ${m.choices && !m.done ? `<div class="choices">${m.choices.map(([k, l]) => `<button class="btn" data-act="choice" data-id="${m.id}" data-k="${k}">${esc(l)}</button>`).join('')}</div>` : ''}
        ${m.convo ? `<div class="chat">${m.convo.map((c) => c.who === 'you' ? `<div class="bubble you"><p>${esc(c.text)}</p></div>` : `<div class="bubble him">${m.pid != null && P(m.pid) ? face(P(m.pid), m.face, 'sm') : ''}<div><p>${esc(c.text)}</p>${c.body ? `<small>${esc(c.body)}</small>` : ''}</div></div>`).join('')}</div>` : ''}
        ${m.reply && !m.convo ? `<div class="reply">${esc(m.reply)}</div>` : ''}
        ${offer ? `<div class="choices"><button class="btn primary" data-act="acceptoffer" data-id="${offer.id}">Accept ${eur(offer.fee)}</button><button class="btn danger" data-act="rejectoffer" data-id="${offer.id}">Reject bid</button></div>` : (m.offer != null ? '<div class="reply">This bid is closed.</div>' : '')}`;
    }
    return `<div class="inbox"><div class="panel msg-list">${S.inbox.map((x) => `<div class="msg ${x.read ? '' : 'unread'} ${x.id === UI.inboxSel ? 'sel' : ''}" data-act="openmsg" data-id="${x.id}"><b>${esc(x.title)}</b>${(x.choices && !x.done) || (x.offer != null && S.offers.some((o) => o.id === x.offer)) ? '<div class="need">NEEDS YOUR REPLY</div>' : ''}<small>${esc(x.body.split('\n')[0]).slice(0, 70)}</small></div>`).join('')}</div>
      <div class="panel">${body}</div></div>`;
  }

  // ---------- Squad ----------
  const SQUAD_TABS = { overview: 'Overview', attributes: 'Attributes', stats: 'Season stats', contracts: 'Contracts & value' };
  function sortPlayers(list) {
    const k = UI.sort.k, d = UI.sort.d;
    const val = (p) => ({ pos: E.POSITIONS.indexOf(p.pos) * 1000 - ovr(p), name: p.name, age: p.age, ovr: ovr(p), pot: p.pot, fit: p.fit, morale: p.morale, apps: p.apps, goals: p.goals, assists: p.assists, rating: E.avgRating(p), value: E.valueOf(p), wage: p.wage, contract: p.contract }[k] ?? p.a[k]);
    return list.sort((a, b) => { const x = val(a), y = val(b); return (x > y ? 1 : x < y ? -1 : 0) * d; });
  }
  function th(k, label, num) { return `<th class="sortable ${num ? 'num' : ''} ${UI.sort.k === k ? 'sorted' : ''}" data-act="sort" data-k="${k}">${label}${UI.sort.k === k ? (UI.sort.d > 0 ? ' ▲' : ' ▼') : ''}</th>`; }
  function vSquad() {
    const list = sortPlayers(E.squadOf(S, me()));
    const tab = UI.squadTab;
    let head, row;
    if (tab === 'overview') {
      head = th('pos', 'Pos') + th('name', 'Name') + '<th>Status</th>' + th('age', 'Age', 1) + th('ovr', 'Ability', 1) + th('pot', 'Potential') + th('fit', 'Fitness') + th('morale', 'Morale') + th('rating', 'Avg', 1);
      row = (p) => `<td>${posB(p.pos)}</td><td class="name">${esc(p.name)}</td><td>${status(p)}</td><td class="num">${p.age}</td><td class="num">${ovrB(ovr(p))}</td><td><span style="color:var(--gold)">${stars(p.pot - 25)}</span></td><td>${fitB(p.fit)} <small>${p.fit}%</small></td><td>${moraleTxt(p.morale)}</td><td class="num">${p.rn ? `<span class="r ${rCls(E.avgRating(p))}" style="padding:1px 5px;border-radius:4px">${E.avgRating(p).toFixed(2)}</span>` : '-'}</td>`;
    } else if (tab === 'attributes') {
      head = th('pos', 'Pos') + th('name', 'Name') + th('ovr', 'Abl', 1) + E.ATTRS.map((k) => th(k, E.ATTR_LABEL[k].slice(0, 4), 1)).join('');
      row = (p) => `<td>${posB(p.pos)}</td><td class="name">${esc(p.name)}</td><td class="num">${ovrB(ovr(p))}</td>${E.ATTRS.map((k) => `<td class="num">${av(p.a[k])}</td>`).join('')}`;
    } else if (tab === 'stats') {
      head = th('pos', 'Pos') + th('name', 'Name') + th('apps', 'Apps', 1) + th('goals', 'Goals', 1) + th('assists', 'Assists', 1) + th('rating', 'Avg rating', 1) + '<th class="num">Yellows</th>';
      row = (p) => `<td>${posB(p.pos)}</td><td class="name">${esc(p.name)}</td><td class="num">${p.apps}</td><td class="num">${p.goals}</td><td class="num">${p.assists}</td><td class="num">${p.rn ? E.avgRating(p).toFixed(2) : '-'}</td><td class="num">${p.yc}</td>`;
    } else {
      head = th('pos', 'Pos') + th('name', 'Name') + th('age', 'Age', 1) + th('value', 'Value', 1) + th('wage', 'Wage /wk', 1) + th('contract', 'Contract', 1) + '<th>Status</th>';
      row = (p) => `<td>${posB(p.pos)}</td><td class="name">${esc(p.name)}</td><td class="num">${p.age}</td><td class="num">${eur(E.valueOf(p))}</td><td class="num">${eur(p.wage)}</td><td class="num ${p.contract <= 1 ? 'neg' : ''}">${S.season + p.contract}</td><td>${status(p)}</td>`;
    }
    const wages = list.reduce((s, p) => s + p.wage, 0);
    return `<div class="panel"><div class="panel-head"><div class="seg">${Object.entries(SQUAD_TABS).map(([k, l]) => `<button class="${tab === k ? 'on' : ''}" data-act="squadtab" data-t="${k}">${l}</button>`).join('')}</div>
      <small>${list.length} players · wages ${eur(wages)}/wk · click a player for profile</small></div>
      <div class="tw"><table class="t"><thead><tr>${head}</tr></thead><tbody>${list.map((p) => `<tr class="click" data-act="player" data-id="${p.id}">${row(p)}</tr>`).join('')}</tbody></table></div></div>`;
  }

  // ---------- Player profile ----------
  function showPlayer(id) {
    const p = P(id);
    if (!p) return toast('Player not found.');
    const mine = p.club === S.userClub;
    const club = p.club != null ? S.clubs[p.club] : null;
    const last = S.userLog.slice(-8).map((l) => (l.ratings.find((r) => r[0] === p.id) || [])[1]).filter((x) => x != null);
    const ask = club && !mine ? E.askingPrice(S, p) : 0;
    const short = S.shortlist.includes(p.id);
    let actions = '';
    if (mine) {
      const inXI = S.tactics.xi.includes(p.id), onBench = S.tactics.bench.includes(p.id);
      actions = `<div class="row">
        <button class="btn" data-act="setsel" data-id="${p.id}" data-to="${inXI ? 'none' : 'xi'}">${inXI ? 'Drop from XI' : 'Put in starting XI'}</button>
        <button class="btn" data-act="setsel" data-id="${p.id}" data-to="${onBench ? 'none' : 'sub'}">${onBench ? 'Remove from bench' : 'Put on bench'}</button>
        <button class="btn" data-act="renew" data-id="${p.id}">Renew contract (${eur(E.renewDemand(p))}/wk)</button>
        <button class="btn" data-act="listtoggle" data-id="${p.id}">${p.listed ? 'Remove from transfer list' : 'Transfer list'}</button>
        <button class="btn" data-act="findbuyer" data-id="${p.id}">Find a buyer</button>
        <button class="btn danger" data-act="release" data-id="${p.id}">Release (${eur(p.wage * 4)})</button></div>
        <p style="margin-top:12px"><label>Individual training: <select data-act="pfocus" data-id="${p.id}"><option value="">Follow team plan</option>${E.ATTRS.filter((k) => k !== 'keeping' || p.pos === 'GK').map((k) => `<option value="${k}" ${p.focus === k ? 'selected' : ''}>${E.ATTR_LABEL[k]}</option>`).join('')}</select></label></p>`;
    } else {
      actions = `<div class="row"><button class="btn primary" data-act="bidopen" data-id="${p.id}">${club ? 'Make a bid' : 'Sign free agent'}</button><button class="btn" data-act="shortlist" data-id="${p.id}">${short ? '★ On shortlist' : '☆ Add to shortlist'}</button></div>
        ${club && !E.wantsToJoin(S, p) ? '<div class="warnbox">He is not interested in joining a smaller club.</div>' : ''}`;
    }
    openModal(`<div class="modal-head"><div class="row">${face(p, null, 'lg')}${club ? crest(club, 'lg') : FA_CREST}<div><h2 style="font-size:1.4rem">${esc(p.name)}</h2><small>${posName[p.pos]} · ${p.age} years · ${club ? esc(club.name) : 'Free agent'} ${p.club != null ? '· ' + E.LEAGUES.find((l) => l.id === club.league).flag : ''}</small><div style="margin-top:4px">${status(p)} <span class="chip">Personality: <b>${esc(E.personality(p))}</b></span></div></div></div><button class="x" data-act="close">×</button></div>
      <div class="grid g2">
        <div><h3>Attributes</h3>${E.ATTRS.map((k) => `<div class="attr"><span>${E.ATTR_LABEL[k]}</span><div class="bar"><i style="width:${p.a[k]}%;background:${p.a[k] >= 75 ? '#2fd28a' : p.a[k] >= 55 ? '#8bd450' : p.a[k] >= 40 ? '#e8c04a' : '#5c6f84'}"></i></div>${av(p.a[k])}</div>`).join('')}
          ${mine && p.prog ? `<small>Training progress shows in weekly reports.</small>` : ''}</div>
        <div><h3>Profile</h3>
          <table class="t"><tbody>
            <tr><td>Current ability</td><td class="num">${ovrB(ovr(p))}</td></tr>
            <tr><td>Potential</td><td class="num" style="color:var(--gold)">${mine ? p.pot + ' · ' : ''}${stars(p.pot - 25)}</td></tr>
            <tr><td>Value</td><td class="num">${eur(E.valueOf(p))}</td></tr>
            ${club && !mine ? `<tr><td>Asking price</td><td class="num"><b>${eur(ask)}</b>${E.isKeyPlayer(S, p) ? ' <small>(key player)</small>' : ''}</td></tr>` : ''}
            <tr><td>Wage</td><td class="num">${eur(p.wage)}/wk</td></tr>
            <tr><td>Contract until</td><td class="num">${p.club != null ? 'June ' + (S.season + (p.contract || 1)) : '-'}</td></tr>
            <tr><td>Fitness · Morale</td><td class="num">${p.fit}% · ${moraleTxt(p.morale)}</td></tr>
            <tr><td>Season</td><td class="num">${p.apps} apps · ${p.goals} G · ${p.assists} A · ${p.rn ? E.avgRating(p).toFixed(2) : '-'} avg</td></tr>
          </tbody></table>
          ${mine && last.length ? `<p><small>Last ratings:</small> ${last.map((r) => `<span class="r ${rCls(r)}" style="padding:1px 5px;border-radius:4px;margin-right:3px">${r.toFixed(1)}</span>`).join('')}</p>` : ''}
        </div>
      </div><div style="margin-top:14px">${actions}</div>`);
  }

  function showBid(id) {
    const p = P(id);
    const club = p.club != null ? S.clubs[p.club] : null;
    const ask = club ? E.askingPrice(S, p) : 0;
    const val = E.valueOf(p);
    if (!club) {
      openModal(`<div class="modal-head"><h2>Sign ${esc(p.name)}</h2><button class="x" data-act="close">×</button></div>
        <p>${esc(p.name)} is a free agent. No transfer fee.</p><p>Wage demand: <b>${eur(E.wageOf(p))}/wk</b> on a 2-year deal.</p>
        <div class="row"><button class="btn primary" data-act="bid" data-id="${p.id}" data-fee="0">Sign him</button><button class="btn" data-act="close">Cancel</button></div>`);
      return;
    }
    openModal(`<div class="modal-head"><div><h2>Bid for ${esc(p.name)}</h2><small>${esc(club.name)} · value ${eur(val)}</small></div><button class="x" data-act="close">×</button></div>
      ${E.windowOpen(S) ? '' : '<div class="warnbox">The transfer window is closed. It opens in August and January.</div>'}
      <p>Your bank: <b>${eur(me().money)}</b>. Clubs usually want more than the value for key players.</p>
      <p><label>Your offer (€)<br><input id="bidfee" type="number" step="5000" min="0" value="${Math.round(val / 5000) * 5000}" style="width:220px"></label></p>
      <div class="row"><button class="btn primary" data-act="bid" data-id="${p.id}">Submit bid</button><button class="btn" data-act="close">Cancel</button></div>
      <p class="muted" id="bidmsg"></p>`);
    void ask;
  }

  // ---------- Tactics ----------
  function slotPositions(formation) {
    const f = E.FORMATIONS[formation];
    const rows = [['FWD', f.FWD, 16], ['MID', f.MID, 42], ['DEF', f.DEF, 68], ['GK', 1, 88]];
    const out = [];
    rows.forEach(([pos, n, y]) => { for (let i = 0; i < n; i++) out.push({ pos, x: (i + 1) / (n + 1) * 100, y }); });
    return out;
  }
  function vTactics() {
    const c = me();
    const t = S.tactics;
    const counts = E.xiCounts(S, t.xi);
    const f = E.FORMATIONS[t.formation];
    const need = { GK: 1, DEF: f.DEF, MID: f.MID, FWD: f.FWD };
    const ok = t.xi.length === 11 && E.POSITIONS.every((k) => counts[k] === need[k]);
    // place XI players on slots
    const slots = slotPositions(t.formation);
    const left = t.xi.map(P).filter(Boolean);
    slots.forEach((s) => { const i = left.findIndex((p) => p.pos === s.pos); if (i >= 0) { s.p = left[i]; left.splice(i, 1); } });
    slots.forEach((s) => { if (!s.p && left.length) { s.p = left.shift(); s.oop = true; } });
    const prof = E.clubProfile(S, c);
    const squad = sortPlayers(E.squadOf(S, c).slice());
    return `<div class="grid g3">
      <div class="panel"><div class="panel-head"><h3>Team shape</h3><button class="btn sm noprint" onclick="window.print()">Print team sheet</button></div>
        <div class="pitch"><div class="box top"></div><div class="box bot"></div>
          ${slots.map((s) => `<div class="slot ${s.p ? '' : 'empty'}" style="left:${s.x}%;top:${s.y}%" ${s.p ? `data-act="player" data-id="${s.p.id}"` : ''}><div class="shirt">${E.kitSVG(c.kit.home, s.p ? ovr(s.p) : '')}</div><div class="nm">${s.p ? esc(s.p.name.split(' ').slice(-1)[0]) + (s.oop ? ' ⚠' : '') : s.pos}</div></div>`).join('')}
        </div>
        <h3 style="margin-top:14px">Bench (${t.bench.length}/${E.BENCH})</h3>
        <p>${t.bench.map((id) => P(id)).filter(Boolean).map((p) => `${posB(p.pos)} ${esc(p.name)}`).join('<br>') || '<span class="muted">No subs picked.</span>'}</p>
      </div>
      <div class="panel span2">
        <div class="spread"><div><h3>Formation</h3><div class="seg" style="margin-top:6px">${Object.keys(E.FORMATIONS).map((k) => `<button class="${t.formation === k ? 'on' : ''}" data-act="formation" data-f="${k}">${k}</button>`).join('')}</div></div>
          <div><h3>Mentality</h3><div class="seg" style="margin-top:6px">${Object.entries(E.MENTALITY).map(([k, m]) => `<button class="${t.mentality === k ? 'on' : ''}" data-act="mentality" data-m="${k}">${m.label}</button>`).join('')}</div></div></div>
        <div class="row" style="margin-top:12px"><button class="btn blue" data-act="autopick">Auto-pick best team</button><button class="btn" data-act="clearxi">Clear</button>
          <small>XI: GK ${counts.GK}/1 · DEF ${counts.DEF}/${f.DEF} · MID ${counts.MID}/${f.MID} · FWD ${counts.FWD}/${f.FWD}</small></div>
        ${ok ? '<div class="okbox">Team sheet is ready.</div>' : `<div class="warnbox">Team sheet does not match ${t.formation}. Missing players are picked for you on match day, and players out of position play worse.</div>`}
        <div class="grid g3" style="margin:8px 0 12px">
          <div class="stat"><small>Attack</small><b>${prof.att}</b></div><div class="stat"><small>Midfield</small><b>${prof.mid}</b></div><div class="stat"><small>Defence</small><b>${prof.def}</b></div>
        </div>
        <div class="tw" style="max-height:60vh;overflow-y:auto"><table class="t"><thead><tr><th>Pick</th>${th('pos', 'Pos')}${th('name', 'Name')}${th('ovr', 'Ability', 1)}${th('fit', 'Fitness')}<th>Status</th>${th('rating', 'Avg', 1)}</tr></thead><tbody>
          ${squad.map((p) => { const inXI = t.xi.includes(p.id), sub = t.bench.includes(p.id); return `<tr><td><button class="pick ${inXI ? 'xi' : sub ? 'sub' : ''}" data-act="cycle" data-id="${p.id}">${inXI ? 'XI' : sub ? 'SUB' : '—'}</button></td><td>${posB(p.pos)}</td><td class="name click" data-act="player" data-id="${p.id}" style="cursor:pointer">${esc(p.name)}</td><td class="num">${ovrB(ovr(p))}</td><td>${fitB(p.fit)} <small>${p.fit}%</small></td><td>${p.inj ? `<span class="status inj">INJ ${p.inj * 2}w</span>` : ''}${p.ban ? '<span class="status ban">BAN</span>' : ''}</td><td class="num">${p.rn ? E.avgRating(p).toFixed(2) : '-'}</td></tr>`; }).join('')}
        </tbody></table></div>
        <small>Tap the Pick button to cycle: XI → SUB → out.</small>
      </div></div>`;
  }

  // ---------- Training ----------
  function vTraining() {
    const c = me();
    const tr = S.training;
    const report = S.inbox.find((m) => m.title === 'Training report');
    const list = E.squadOf(S, c).sort((a, b) => E.POSITIONS.indexOf(a.pos) - E.POSITIONS.indexOf(b.pos) || ovr(b) - ovr(a));
    const desc = { balanced: 'Small gains in every area.', attacking: 'Shooting and pace.', defending: 'Tackling and positioning.', passing: 'Passing and control.', fitness: 'Stamina and pace.', goalkeeping: 'Keepers only.', recovery: 'No gains. Faster fitness recovery.' };
    return `<div class="grid g2">
      <div class="panel span2"><h3>Team focus</h3>
        <div class="cards">${Object.entries(E.TRAINING_FOCUS).map(([k, f]) => `<button class="cardopt ${tr.focus === k ? 'on' : ''}" data-act="tfocus" data-k="${k}"><b>${f.label}</b><small>${desc[k]}</small></button>`).join('')}</div>
        <h3 style="margin-top:16px">Intensity</h3>
        <div class="cards">${Object.entries(E.INTENSITY).map(([k, it]) => `<button class="cardopt ${tr.intensity === k ? 'on' : ''}" data-act="tint" data-k="${k}"><b>${it.label}</b><small>Gains ×${it.gain} · recovery +${it.recover}% · injury risk ${it.injury ? (it.injury * 100).toFixed(1) + '%' : 'none'}</small></button>`).join('')}</div>
        <p class="muted">Young players with high potential improve fastest. Players over 30 barely improve. Training runs between every match.</p>
      </div>
      <div class="panel"><h3>Latest training report</h3><div class="msg-body">${report ? esc(report.body) : '<span class="muted">No report yet. Play a match to see progress.</span>'}</div></div>
      <div class="panel"><h3>Individual plans</h3>
        <div class="tw" style="max-height:55vh;overflow-y:auto"><table class="t"><thead><tr><th>Pos</th><th>Name</th><th class="num">Age</th><th class="num">Abl</th><th>Pot</th><th>Plan</th></tr></thead><tbody>
        ${list.map((p) => `<tr><td>${posB(p.pos)}</td><td class="name click" data-act="player" data-id="${p.id}" style="cursor:pointer">${esc(p.name)}</td><td class="num">${p.age}</td><td class="num">${ovrB(ovr(p))}</td><td style="color:var(--gold)">${stars(p.pot - 25)}</td><td><select data-act="pfocus" data-id="${p.id}"><option value="">Team plan</option>${E.ATTRS.filter((k) => k !== 'keeping' || p.pos === 'GK').map((k) => `<option value="${k}" ${p.focus === k ? 'selected' : ''}>${E.ATTR_LABEL[k]}</option>`).join('')}</select></td></tr>`).join('')}
        </tbody></table></div></div></div>`;
  }

  // ---------- Matches ----------
  function vMatches() {
    const c = me();
    const fixtures = S.fixtures[c.league];
    return `<div class="panel"><div class="panel-head"><h3>${esc(lgOf(c).name)} · ${S.season}/${String(S.season + 1).slice(2)}</h3><small>Click a played match for the report</small></div>
      <div class="tw"><table class="t"><thead><tr><th>Date</th><th>Rd</th><th>Venue</th><th>Opponent</th><th class="num">Score</th><th>Result</th><th>Man of the match</th></tr></thead><tbody>
      ${fixtures.map((rd, i) => {
        const fx = rd.find((m) => m.h === c.id || m.a === c.id);
        const home = fx.h === c.id; const opp = S.clubs[home ? fx.a : fx.h];
        const played = fx.hg != null;
        const gf = home ? fx.hg : fx.ag, ga = home ? fx.ag : fx.hg;
        const logI = S.userLog.findIndex((l) => l.season === S.season && l.round === i + 1);
        return `<tr class="${played ? 'click' : ''} ${i === S.round && !S.seasonOver ? 'me' : ''}" ${played && logI >= 0 ? `data-act="report" data-i="${logI}"` : ''}><td>${E.dateText(E.dateOf(S, i))}</td><td>${i + 1}</td><td>${home ? 'Home' : 'Away'}</td><td>${clubL(opp)}</td><td class="num"><b>${played ? `${fx.hg} - ${fx.ag}` : '-'}</b></td><td>${played ? formB([gf > ga ? 'W' : gf < ga ? 'L' : 'D']) : i === S.round ? '<small>Next</small>' : ''}</td><td>${fx.motm && P(fx.motm) ? esc(P(fx.motm).name) : ''}</td></tr>`;
      }).join('')}</tbody></table></div></div>`;
  }
  function showReport(i) {
    const l = S.userLog[i];
    if (!l) return;
    const c = me();
    const opp = S.clubs[l.opp];
    const H = l.home ? c : opp, A = l.home ? opp : c;
    const hs = l.home ? l.gf : l.ga, as = l.home ? l.ga : l.gf;
    const st = (a, b, lab, fmt) => statBar(l.home ? a : b, l.home ? b : a, lab, fmt);
    openModal(`<div class="modal-head"><h2>Match report · Round ${l.round}</h2><button class="x" data-act="close">×</button></div>
      <div class="nextmatch"><div class="team-big">${crest(H, 'lg')}<b>${esc(H.name)}</b></div><div class="vs" style="color:var(--text);font-size:2.2rem">${hs} - ${as}</div><div class="team-big">${crest(A, 'lg')}<b>${esc(A.name)}</b></div></div>
      <div class="grid g2"><div>${st(l.poss, 100 - l.poss, 'Possession %')}${st(l.shots, l.shotsA, 'Shots')}${st(l.onT, l.onTA, 'On target')}${l.xg != null ? st(l.xg, l.xgA, 'Expected goals (xG)', (v) => v.toFixed(2)) : ''}
        <h3 style="margin-top:12px">Key moments</h3><ul class="comm">${l.events.map((e) => `<li class="${e.type} ${e.side === 'them' ? 'them' : ''}"><span class="m">${e.min}'</span>${esc(e.text)}</li>`).join('') || '<li>No goals.</li>'}</ul></div>
        <div><h3>Your ratings</h3>${l.ratings.slice().sort((a, b) => b[1] - a[1]).map(([id, r]) => P(id) ? `<div class="rt">${posB(P(id).pos)}<span>${esc(P(id).name)}${id === l.motm ? ' ⭐' : ''}</span><span class="r ${rCls(r)}">${r.toFixed(1)}</span></div>` : '').join('')}</div></div>`, true);
  }
  function statBar(a, b, lab, fmt) {
    fmt = fmt || ((v) => v);
    const tot = (a + b) || 1;
    return `<div class="sbar"><div class="lab">${lab}</div><b>${fmt(a)}</b><div class="two"><i style="width:${a / tot * 100}%"></i><i style="width:${b / tot * 100}%"></i></div><b style="text-align:right">${fmt(b)}</b></div>`;
  }

  // ---------- Competitions ----------
  function vComps() {
    const lgId = UI.comp || me().league;
    const lg = E.LEAGUES.find((l) => l.id === lgId);
    const t = E.leagueTable(S, lgId);
    const players = Object.values(S.players).filter((p) => p.club != null && S.clubs[p.club].league === lgId);
    const leaders = (fn, lab, fmt) => `<div class="panel"><h3>${lab}</h3>${players.filter((p) => fn(p) > 0).sort((a, b) => fn(b) - fn(a)).slice(0, 10).map((p, i) => `<div class="rt click" data-act="player" data-id="${p.id}" style="cursor:pointer;grid-template-columns:24px 1fr 50px"><small>${i + 1}</small><span>${esc(p.name)} <small>${esc(S.clubs[p.club].name)}</small></span><b style="text-align:right">${fmt ? fmt(fn(p)) : fn(p)}</b></div>`).join('') || '<p class="muted">No data yet.</p>'}</div>`;
    let body;
    if (UI.compTab === 'table') {
      body = `<div class="panel"><div class="tw"><table class="t"><thead><tr><th>#</th><th>Club</th><th class="num">P</th><th class="num">W</th><th class="num">D</th><th class="num">L</th><th class="num">GF</th><th class="num">GA</th><th class="num">GD</th><th class="num">Pts</th><th>Form</th><th>Manager</th></tr></thead><tbody>
        ${t.map((r, i) => `<tr class="${r.id === S.userClub ? 'me' : ''} ${i === 0 ? 'champ' : ''}"><td>${i + 1}</td><td>${clubL(S.clubs[r.id])}</td><td class="num">${r.p}</td><td class="num">${r.w}</td><td class="num">${r.d}</td><td class="num">${r.l}</td><td class="num">${r.gf}</td><td class="num">${r.ga}</td><td class="num">${r.gf - r.ga}</td><td class="num"><b>${r.pts}</b></td><td>${formB(r.form.slice(-5))}</td><td><small>${esc(S.clubs[r.id].manager || '')}</small></td></tr>`).join('')}
        </tbody></table></div></div>`;
    } else if (UI.compTab === 'results') {
      const rounds = S.fixtures[lgId];
      const shown = Math.min(S.round, rounds.length);
      body = `<div class="grid g3">${rounds.map((rd, i) => ({ rd, i })).filter((x) => x.i < shown).reverse().slice(0, 9).map(({ rd, i }) => `<div class="panel"><h3>Round ${i + 1} · ${E.dateText(E.dateOf(S, i))}</h3>${rd.map((m) => `<div class="spread" style="padding:4px 0"><span class="grow" style="text-align:right">${esc(S.clubs[m.h].name)}</span><b style="min-width:52px;text-align:center">${m.hg}-${m.ag}</b><span class="grow">${esc(S.clubs[m.a].name)}</span></div>`).join('')}</div>`).join('') || '<div class="panel muted">No results yet.</div>'}</div>`;
    } else {
      body = `<div class="grid g3">${leaders((p) => p.goals, 'Top scorers')}${leaders((p) => p.assists, 'Assists')}${leaders((p) => (p.rn >= 3 ? E.avgRating(p) : 0), 'Average rating (3+ apps)', (v) => v.toFixed(2))}</div>`;
    }
    return `<div class="row" style="margin-bottom:12px">${E.LEAGUES.map((l) => `<button class="btn ${l.id === lgId ? 'on' : ''}" data-act="comp" data-lg="${l.id}">${l.flag} ${esc(l.name)}</button>`).join('')}</div>
      <div class="tabs">${[['table', 'Table'], ['results', 'Results'], ['stats', 'Player stats']].map(([k, l]) => `<button class="${UI.compTab === k ? 'on' : ''}" data-act="comptab" data-t="${k}">${l}</button>`).join('')}</div>
      <p class="muted">${lg.country} · League strength ${stars(lg.strength - 30)}</p>${body}`;
  }

  // ---------- Transfers ----------
  function vTransfers() {
    const f = UI.mk;
    const u = me();
    let list = Object.values(S.players).filter((p) => p.club !== u.id);
    if (f.short) list = list.filter((p) => S.shortlist.includes(p.id));
    if (f.exp) list = list.filter((p) => p.club != null && p.contract <= 1);
    if (f.pos !== 'ALL') list = list.filter((p) => p.pos === f.pos);
    if (f.league === 'FREE') list = list.filter((p) => p.club == null);
    else if (f.league !== 'ALL') list = list.filter((p) => p.club != null && S.clubs[p.club].league === f.league);
    list = list.filter((p) => p.age <= f.age && ovr(p) >= f.min);
    if (f.price > 0) list = list.filter((p) => (p.club == null ? 0 : E.askingPrice(S, p)) <= f.price);
    if (f.q) { const q = f.q.toLowerCase(); list = list.filter((p) => p.name.toLowerCase().includes(q)); }
    const sorters = { ovr: (a, b) => ovr(b) - ovr(a), pot: (a, b) => b.pot - a.pot, age: (a, b) => a.age - b.age, value: (a, b) => E.valueOf(a) - E.valueOf(b) };
    list.sort(sorters[f.sort]);
    const total = list.length;
    list = list.slice(0, 80);
    const offers = S.offers;
    return `<div class="grid g4" style="margin-bottom:14px">
        <div class="stat"><small>Bank</small><b>${eur(u.money)}</b></div>
        <div class="stat"><small>Wage bill</small><b>${eur(E.squadOf(S, u).reduce((s, p) => s + p.wage, 0))}/wk</b></div>
        <div class="stat"><small>Squad size</small><b>${u.squad.length}/${E.MAX_SQUAD}</b></div>
        <div class="stat"><small>Window</small><b class="${E.windowOpen(S) ? 'pos-c' : ''}">${E.windowText(S)}</b></div>
      </div>
      ${offers.length ? `<div class="panel" style="margin-bottom:14px"><h3>Bids for your players</h3>${offers.map((o) => `<div class="spread feed-item"><span>${clubL(S.clubs[o.cid])} bid <b>${eur(o.fee)}</b> for <b>${esc(P(o.pid).name)}</b> (value ${eur(E.valueOf(P(o.pid)))})</span><span class="row"><button class="btn primary sm" data-act="acceptoffer" data-id="${o.id}">Accept</button><button class="btn danger sm" data-act="rejectoffer" data-id="${o.id}">Reject</button></span></div>`).join('')}</div>` : ''}
      <div class="panel">
        <div class="row" style="margin-bottom:12px">
          <input id="mkq" placeholder="Search name" value="${esc(f.q)}" style="width:170px">
          <select data-mk="pos">${['ALL', ...E.POSITIONS].map((x) => `<option ${f.pos === x ? 'selected' : ''} value="${x}">${x === 'ALL' ? 'All positions' : posName[x]}</option>`).join('')}</select>
          <select data-mk="league"><option value="ALL">All leagues</option><option value="FREE" ${f.league === 'FREE' ? 'selected' : ''}>Free agents</option>${E.LEAGUES.map((l) => `<option value="${l.id}" ${f.league === l.id ? 'selected' : ''}>${l.flag} ${esc(l.name)}</option>`).join('')}</select>
          <select data-mk="age">${[40, 30, 25, 21, 19].map((a) => `<option value="${a}" ${f.age === a ? 'selected' : ''}>${a === 40 ? 'Any age' : 'Age ≤ ' + a}</option>`).join('')}</select>
          <select data-mk="min">${[0, 50, 60, 65, 70, 75, 80].map((a) => `<option value="${a}" ${f.min === a ? 'selected' : ''}>${a ? 'Ability ≥ ' + a : 'Any ability'}</option>`).join('')}</select>
          <select data-mk="price">${[0, 250000, 500000, 1000000, 2000000, 5000000].map((a) => `<option value="${a}" ${f.price === a ? 'selected' : ''}>${a ? 'Price ≤ ' + eur(a) : 'Any price'}</option>`).join('')}</select>
          <select data-mk="sort">${[['ovr', 'Best ability'], ['pot', 'Best potential'], ['age', 'Youngest'], ['value', 'Cheapest']].map(([k, l]) => `<option value="${k}" ${f.sort === k ? 'selected' : ''}>${l}</option>`).join('')}</select>
          <label><input type="checkbox" data-mk="short" ${f.short ? 'checked' : ''}> Shortlist (${S.shortlist.length})</label>
          <label title="Players whose contracts end this season. Cheaper now, free next summer."><input type="checkbox" data-mk="exp" ${f.exp ? 'checked' : ''}> Contract hunter (${E.expiringContracts(S, { limit: 9999 }).length})</label>
        </div>
        <small>${total} players found${total > 80 ? ' · showing top 80' : ''}</small>
        <div class="tw"><table class="t"><thead><tr><th></th><th>Pos</th><th>Name</th><th class="num">Age</th><th>Club</th><th class="num">Ability</th><th>Potential</th><th class="num">Value</th><th class="num">Asking</th><th class="num">Wage</th><th></th></tr></thead><tbody>
        ${list.map((p) => { const c = p.club != null ? S.clubs[p.club] : null; return `<tr class="click" data-act="player" data-id="${p.id}"><td>${S.shortlist.includes(p.id) ? '★' : ''}</td><td>${posB(p.pos)}</td><td class="name">${esc(p.name)}</td><td class="num">${p.age}</td><td>${c ? clubL(c) : '<span class="tag">Free agent</span>'}</td><td class="num">${ovrB(ovr(p))}</td><td style="color:var(--gold)">${stars(p.pot - 25)}</td><td class="num">${eur(E.valueOf(p))}</td><td class="num"><b>${c ? eur(E.askingPrice(S, p)) : 'Free'}</b></td><td class="num">${eur(p.wage)}</td><td><button class="btn sm primary" data-act="bidopen" data-id="${p.id}">${c ? 'Bid' : 'Sign'}</button></td></tr>`; }).join('')}
        </tbody></table></div></div>`;
  }

  // ---------- Analysis ----------
  function vAnalysis() {
    const c = me();
    const fx = E.userFixture(S);
    const logs = S.userLog.filter((l) => l.season === S.season);
    let scout = '<p class="muted">No upcoming match.</p>';
    if (fx) {
      const opp = S.clubs[fx.h === c.id ? fx.a : fx.h];
      const a = E.clubProfile(S, c), b = E.clubProfile(S, opp);
      const t = E.leagueTable(S, c.league);
      const oRow = t.find((r) => r.id === opp.id);
      const oSquad = E.squadOf(S, opp);
      const key = oSquad.slice().sort((x, y) => ovr(y) - ovr(x)).slice(0, 3);
      const danger = oSquad.slice().sort((x, y) => y.goals - x.goals)[0];
      const cmp = (x, y, lab) => { const m = Math.max(x, y, 1); return `<div class="cmp"><b>${x}</b><div class="bar l"><i style="width:${x / m * 100}%;background:var(--accent2)"></i></div><span class="lab">${lab}</span><div class="bar"><i style="width:${y / m * 100}%;background:var(--bad)"></i></div><b>${y}</b></div>`; };
      const verdict = (a.att + a.mid + a.def) - (b.att + b.mid + b.def);
      scout = `<div class="spread"><span class="cl">${crest(c, 'sm')} <b>${esc(c.name)}</b></span><small>vs</small><span class="cl"><b>${esc(opp.name)}</b> ${crest(opp, 'sm')}</span></div>
        ${cmp(a.att, b.att, 'Attack')}${cmp(a.mid, b.mid, 'Midfield')}${cmp(a.def, b.def, 'Defence')}${cmp(a.gk, b.gk, 'Goalkeeper')}
        <p><b>Assistant:</b> ${verdict > 8 ? 'We are stronger. Go for it — attacking mentality could pay off.' : verdict < -8 ? 'They are stronger. Stay compact — a defensive approach could earn a point.' : 'Even game. Small details will decide it.'}
        ${b.mid > a.mid + 3 ? ' They will win the midfield battle unless we add a midfielder.' : ''}</p>
        <p>Shape: <b>${esc(b.formation)}</b> · Form ${formB(oRow.form.slice(-5))} · Scored ${oRow.gf}, conceded ${oRow.ga}</p>
        <p>Key players: ${key.map((p) => `<button class="link" data-act="player" data-id="${p.id}">${esc(p.name)}</button> (${p.pos} ${ovr(p)})`).join(', ')}</p>
        ${danger && danger.goals ? `<p>Danger man: <b>${esc(danger.name)}</b> — ${danger.goals} goals this season.</p>` : ''}`;
    }
    const sum = (k) => logs.reduce((s, l) => s + (l[k] || 0), 0);
    const n = logs.length || 1;
    const w = logs.filter((l) => l.gf > l.ga).length, d = logs.filter((l) => l.gf === l.ga).length, lo = logs.length - w - d;
    const squad = E.squadOf(S, c);
    const depth = E.POSITIONS.map((pos) => { const ps = squad.filter((p) => p.pos === pos).sort((a, b) => ovr(b) - ovr(a)); return { pos, n: ps.length, best: ps[0] ? ovr(ps[0]) : 0, avg: ps.length ? Math.round(ps.reduce((s, p) => s + ovr(p), 0) / ps.length) : 0 }; });
    const story = E.seasonStory(S), needs = E.squadNeeds(S);
    const tools = `<div class="grid g2" style="margin-bottom:14px">
      <div class="panel story"><h3>Season story</h3>${story.lines.length ? story.lines.map((l) => `<p>${esc(l)}</p>`).join('') : '<p class="muted">Play a match to start the story.</p>'}</div>
      <div class="panel planner"><h3>Squad planner</h3>${needs.length ? needs.slice(0, 8).map((n) => `<div class="need-row ${n.kind}"${n.pid != null ? ` data-act="player" data-id="${n.pid}" style="cursor:pointer"` : ''}>${posB(n.pos)} ${esc(n.text)}</div>`).join('') : '<p class="muted">No gaps. Squad looks balanced.</p>'}</div></div>`;
    return tools + `<div class="grid g4" style="margin-bottom:14px">
        <div class="stat"><small>Record</small><b>${w}W ${d}D ${lo}L</b></div>
        <div class="stat"><small>Goals for / against</small><b>${sum('gf')} / ${sum('ga')}</b></div>
        <div class="stat"><small>xG for / against</small><b>${sum('xg').toFixed(1)} / ${sum('xgA').toFixed(1)}</b></div>
        <div class="stat"><small>Avg possession</small><b>${logs.length ? Math.round(sum('poss') / n) : 0}%</b></div>
      </div>
      <div class="grid g2">
        <div class="panel"><h3>Next opponent report</h3>${scout}</div>
        <div class="panel"><h3>League position</h3>${posChart()}</div>
        <div class="panel"><h3>Goals vs expected goals (last 10)</h3>${xgChart(logs.slice(-10))}</div>
        <div class="panel"><h3>Squad depth</h3><table class="t"><thead><tr><th>Position</th><th class="num">Players</th><th class="num">Best</th><th class="num">Average</th><th>Verdict</th></tr></thead><tbody>
          ${depth.map((x) => `<tr><td>${posB(x.pos)}</td><td class="num">${x.n}</td><td class="num">${ovrB(x.best)}</td><td class="num">${ovrB(x.avg)}</td><td>${x.n < ({ GK: 2, DEF: 6, MID: 6, FWD: 4 })[x.pos] ? '<span class="neg">Too thin</span>' : x.avg < c.rep - 8 ? '<span style="color:var(--warn)">Needs quality</span>' : '<span class="pos-c">Good</span>'}</td></tr>`).join('')}
        </tbody></table>
          <p class="muted">Shots per game: ${(sum('shots') / n).toFixed(1)} for, ${(sum('shotsA') / n).toFixed(1)} against · On target: ${(sum('onT') / n).toFixed(1)} for, ${(sum('onTA') / n).toFixed(1)} against</p></div>
        <div class="panel span2"><h3>Player performance</h3><div class="tw"><table class="t"><thead><tr><th>Pos</th><th>Name</th><th class="num">Apps</th><th class="num">Goals</th><th class="num">Assists</th><th class="num">Avg rating</th><th>Last 5</th></tr></thead><tbody>
          ${squad.filter((p) => p.apps).sort((a, b) => E.avgRating(b) - E.avgRating(a)).map((p) => { const last = logs.slice(-5).map((l) => (l.ratings.find((r) => r[0] === p.id) || [])[1]); return `<tr class="click" data-act="player" data-id="${p.id}"><td>${posB(p.pos)}</td><td class="name">${esc(p.name)}</td><td class="num">${p.apps}</td><td class="num">${p.goals}</td><td class="num">${p.assists}</td><td class="num"><span class="r ${rCls(E.avgRating(p))}" style="padding:1px 6px;border-radius:4px">${E.avgRating(p).toFixed(2)}</span></td><td>${last.map((r) => (r == null ? '<small>–</small> ' : `<span class="r ${rCls(r)}" style="padding:0 4px;border-radius:3px;font-size:.78rem">${r.toFixed(1)}</span> `)).join('')}</td></tr>`; }).join('') || '<tr><td colspan="7" class="muted">Play some matches first.</td></tr>'}
        </tbody></table></div></div>
      </div>`;
  }
  function posChart() {
    const pts = S.posHistory.filter((p) => p.season === S.season);
    if (pts.length < 2) return '<p class="muted">Play at least two matches to see the chart.</p>';
    const W = 520, H = 200, pad = 28, N = E.totalRounds(S), teams = 10;
    const x = (r) => pad + (r - 1) / (N - 1) * (W - pad * 2);
    const y = (p) => pad / 2 + (p - 1) / (teams - 1) * (H - pad * 1.5);
    const path = pts.map((p, i) => `${i ? 'L' : 'M'}${x(p.round).toFixed(1)},${y(p.pos).toFixed(1)}`).join(' ');
    const grid = [1, 5, 10].map((p) => `<line x1="${pad}" x2="${W - pad}" y1="${y(p)}" y2="${y(p)}" stroke="#24364a"/><text x="4" y="${y(p) + 4}">${p}</text>`).join('');
    return `<svg class="chart" viewBox="0 0 ${W} ${H}">${grid}<path d="${path}" fill="none" stroke="#2fd28a" stroke-width="3" stroke-linejoin="round"/>${pts.map((p) => `<circle cx="${x(p.round)}" cy="${y(p.pos)}" r="3.5" fill="#2fd28a"/>`).join('')}<text x="${W - pad}" y="${H - 2}" text-anchor="end">Round</text></svg>`;
  }
  function xgChart(logs) {
    if (!logs.length) return '<p class="muted">No matches yet.</p>';
    const W = 520, H = 200, pad = 24;
    const max = Math.max(3, ...logs.map((l) => Math.max(l.gf, l.xg || 0)));
    const bw = (W - pad * 2) / logs.length;
    const yy = (v) => H - pad - v / max * (H - pad * 2);
    return `<svg class="chart" viewBox="0 0 ${W} ${H}"><line x1="${pad}" x2="${W - pad}" y1="${H - pad}" y2="${H - pad}" stroke="#24364a"/>
      ${logs.map((l, i) => { const x0 = pad + i * bw; return `<rect x="${x0 + bw * 0.15}" y="${yy(l.gf)}" width="${bw * 0.32}" height="${H - pad - yy(l.gf)}" fill="#3b8bff" rx="2"/><rect x="${x0 + bw * 0.5}" y="${yy(l.xg || 0)}" width="${bw * 0.32}" height="${H - pad - yy(l.xg || 0)}" fill="#e8c04a" rx="2"/><text x="${x0 + bw / 2}" y="${H - 6}" text-anchor="middle">${esc(S.clubs[l.opp].short)}</text>`; }).join('')}
      <rect x="${pad}" y="4" width="10" height="10" fill="#3b8bff"/><text x="${pad + 14}" y="13">Goals</text><rect x="${pad + 64}" y="4" width="10" height="10" fill="#e8c04a"/><text x="${pad + 78}" y="13">xG</text></svg>`;
  }

  // ---------- News ----------
  function vNews() {
    const list = S.news.filter((n) => UI.newsLg === 'ALL' || n.league === UI.newsLg);
    return `<div class="row" style="margin-bottom:12px"><button class="btn ${UI.newsLg === 'ALL' ? 'on' : ''}" data-act="newslg" data-lg="ALL">All</button>${E.LEAGUES.map((l) => `<button class="btn ${UI.newsLg === l.id ? 'on' : ''}" data-act="newslg" data-lg="${l.id}">${l.flag} ${esc(l.name)}</button>`).join('')}</div>
      <div class="panel">${list.map(newsItem).join('') || '<p class="muted">No news yet.</p>'}</div>`;
  }

  // ---------- Club ----------
  function vClub() {
    const c = me();
    const squad = E.squadOf(S, c);
    const wages = squad.reduce((s, p) => s + p.wage, 0);
    const gate = Math.round(c.rep * 1500 * Math.pow(lgOf(c).strength / 55, 2));
    const st = stadiumOf(c);
    return `<div class="panel stadium"><div class="stad-art"></div><div class="row">${crest(c, 'xl')}<div><h2 style="margin:0">${esc(st.name)}</h2><small>Home of ${esc(c.name)} · Built ${st.built}</small><div style="margin-top:6px">Capacity <b>${st.cap.toLocaleString('en-IE')}</b></div></div><div class="kits">${['home', 'away', 'third'].map((k) => `<div>${E.kitSVG(c.kit[k], '')}<small>${k}</small></div>`).join('')}</div></div></div>
    <div class="grid g3">
      <div class="panel"><h3>Board</h3>${meter('Board', S.board.conf)}${meter('Fans', S.board.fans)}
        <p>Season target: <b>${E.targetText(E.boardTarget(S, c))}</b></p><p>Current position: <b>${E.ordinal(E.userPos(S))}</b></p>
        <p class="muted">Win games and meet the target to keep the board happy. If confidence drops too low, you will be sacked.</p></div>
      <div class="panel"><h3>Finances</h3>
        <table class="t"><tbody>
          <tr><td>Bank balance</td><td class="num"><b class="${c.money < 0 ? 'neg' : ''}">${eur(c.money)}</b></td></tr>
          <tr><td>Wage bill</td><td class="num">${eur(wages)} / round</td></tr>
          <tr><td>Home gate (approx.)</td><td class="num">${eur(gate)} / home game</td></tr>
          <tr><td>Sponsor</td><td class="num">${S.sponsor.perWin && S.sponsor.season === S.season ? eur(S.sponsor.perWin) + ' per win' : 'Fixed deal'}</td></tr>
          <tr><td>Reputation</td><td class="num" style="color:var(--gold)">${stars(c.rep - 30)}</td></tr>
        </tbody></table>
        ${c.money < 0 ? '<div class="warnbox">You are in debt. Sell players or cut wages.</div>' : ''}</div>
      <div class="panel"><h3>Career</h3><p>Manager: <b>${esc(S.manager)}</b></p>
        <table class="t"><thead><tr><th>Season</th><th>Club league</th><th class="num">Pos</th><th class="num">Target</th></tr></thead><tbody>
        ${S.history.map((h) => `<tr><td>${h.season}/${String(h.season + 1).slice(2)}</td><td>${E.LEAGUES.find((l) => l.id === h.league).flag}</td><td class="num">${E.ordinal(h.pos)}${h.pos === 1 ? ' 🏆' : ''}</td><td class="num">${E.ordinal(h.target)}</td></tr>`).join('') || '<tr><td colspan="4" class="muted">First season in progress.</td></tr>'}
        </tbody></table>
        <div class="row" style="margin-top:12px"><button class="btn danger" data-act="reset">Delete save & start again</button></div></div>
      <div class="panel span3"><h3>Highest earners</h3><div class="tw"><table class="t"><thead><tr><th>Name</th><th>Pos</th><th class="num">Wage</th><th class="num">Contract</th><th class="num">Value</th></tr></thead><tbody>
        ${squad.sort((a, b) => b.wage - a.wage).slice(0, 8).map((p) => `<tr class="click" data-act="player" data-id="${p.id}"><td class="name">${esc(p.name)}</td><td>${posB(p.pos)}</td><td class="num">${eur(p.wage)}/wk</td><td class="num">${S.season + p.contract}</td><td class="num">${eur(E.valueOf(p))}</td></tr>`).join('')}
      </tbody></table></div></div></div>`;
  }

  const VIEWS = { home: vHome, inbox: vInbox, squad: vSquad, tactics: vTactics, training: vTraining, matches: vMatches, comps: vComps, transfers: vTransfers, analysis: vAnalysis, news: vNews, club: vClub };

  // ---------- Match day flow ----------
  function doContinue() {
    if (S.sacked) return showJobs();
    if (S.seasonOver) return showSeasonEnd();
    processing(showPress);
  }
  function showJobs() {
    const offers = E.jobOffers(S);
    openModal(`<div class="modal-head"><h2>Job offers</h2></div><p>These clubs want to interview you. Pick one to continue your career.</p>
      <div class="club-grid">${offers.map((c) => `<button class="club-pick" data-act="takejob" data-id="${c.id}">${crest(c, 'lg')}<span><b>${esc(c.name)}</b><small>${lgOf(c).flag} ${esc(lgOf(c).name)}</small><small>Bank ${eur(c.money)}</small></span></button>`).join('')}</div>`);
  }
  function showSeasonEnd() {
    const h = S.history[S.history.length - 1];
    const c = me();
    openModal(`<div class="modal-head"><h2>Season review ${h.season}/${String(h.season + 1).slice(2)}</h2><button class="x" data-act="close">×</button></div>
      <p>You finished <b>${E.ordinal(h.pos)}</b> in the ${esc(lgOf(c).name)}. The board wanted ${E.ordinal(h.target)} or better.</p>
      <p>${h.pos <= h.target ? '✅ Target met. The board is pleased.' : '⚠️ Target missed. The board is disappointed.'}</p>
      ${h.topScorer ? `<p>Your top scorer: <b>${esc(h.topScorer.name)}</b> (${h.topScorer.goals} goals)</p>` : ''}
      <h3>Champions</h3>${E.LEAGUES.map((l) => `<p>${l.flag} ${esc(l.name)}: <b>${esc(S.clubs[h.champions[l.id]].name)}</b></p>`).join('')}
      <p class="muted">Next: players age, youngsters develop, veterans retire, contracts end, and youth players join.</p>
      <button class="btn primary" data-act="newseason">Start ${h.season + 1}/${String(h.season + 2).slice(2)} season ▸</button>`);
  }
  function showPress() {
    const q = E.pressConference(S);
    if (!q) return;
    openModal(`<div class="modal-head"><div><h3>Pre-match press conference</h3><small>${esc(q.date)}</small></div><button class="x" data-act="close">×</button></div>
      <p class="journo muted">${q.journalist ? `<b>${esc(q.journalist.name)}</b> · ${esc(q.journalist.outlet)}` : 'Journalist:'}</p><p class="press-q">“${esc(q.q)}”</p>
      <div class="answers">${q.a.map(([k, l]) => `<button data-act="press" data-k="${k}">${esc(l)}</button>`).join('')}</div>
      <p style="margin-top:14px"><button class="link" data-act="prematch">Skip — send your assistant</button></p>`);
    UI.pressQ = q;
  }
  function showPreMatch(note) {
    const c = me();
    const fx = E.userFixture(S);
    const home = fx.h === c.id;
    const opp = S.clubs[home ? fx.a : fx.h];
    const myXI = E.topUp(S, c, S.tactics.xi, S.tactics.formation).map(P);
    const op = E.clubProfile(S, opp);
    const mp = E.clubProfile(S, c);
    const H = home ? c : opp, A = home ? opp : c;
    const list = (ps) => ps.sort((a, b) => E.POSITIONS.indexOf(a.pos) - E.POSITIONS.indexOf(b.pos)).map((p) => `<div class="rt">${posB(p.pos)}<span>${esc(p.name)}</span>${ovrB(ovr(p))}</div>`).join('');
    openModal(`<div class="modal-head"><div><h3>Match day</h3><small>${E.dateText(E.dateOf(S))} · ${esc(lgOf(c).name)} · Round ${S.round + 1}</small></div><button class="x" data-act="close">×</button></div>
      ${note ? `<div class="okbox">${esc(note)}</div>` : ''}
      <div class="nextmatch"><div class="team-big">${crest(H, 'lg')}<b>${esc(H.name)}</b></div><div class="vs">VS</div><div class="team-big">${crest(A, 'lg')}<b>${esc(A.name)}</b></div></div>
      <div class="grid g2"><div><h3>Your XI · ${esc(S.tactics.formation)} · ${E.MENTALITY[S.tactics.mentality].label}</h3>${list(myXI)}</div>
        <div><h3>${esc(opp.name)} expected XI · ${esc(op.formation)}</h3>${list(op.xi.map(P))}</div></div>
      <div style="margin:12px 0">${statBar(mp.att, op.att, 'Attack')}${statBar(mp.mid, op.mid, 'Midfield')}${statBar(mp.def, op.def, 'Defence')}</div>
      <div class="row"><button class="btn primary" data-act="live">▶ Watch match</button><button class="btn" data-act="quick">⏩ Instant result</button><button class="btn" data-act="totactics">Change tactics</button></div>`, true);
  }

  // ---------- Live match ----------
  let LM = null;
  function startLive() {
    closeModal();
    const m = E.startUserMatch(S);
    if (!m) return;
    const si = m.fx.h === S.userClub ? 0 : 1;
    m.sides[si].auto = false;
    LM = { m, si, speed: 2, paused: false, timer: null, ball: { x: 50, y: 50 }, lastPoss: [0, 0], htDone: false, finished: false };
    const H = S.clubs[m.sides[0].cid], A = S.clubs[m.sides[1].cid];
    const awayCol = A.colour === H.colour ? '#eeeeee' : A.colour;
    LM.cols = [H.colour, awayCol];
    const div = document.createElement('div');
    div.className = 'match'; div.id = 'match';
    div.innerHTML = `<div class="scoreboard"><div class="team">${crest(H, 'lg')}<span class="nm">${esc(H.name)}</span></div>
        <div class="score"><div class="big" id="lm-score">0 - 0</div><span class="clock" id="lm-clock">0'</span></div>
        <div class="team away"><span class="nm">${esc(A.name)}</span>${crest(A, 'lg')}</div></div>
      <div class="match-body">
        <div class="panel"><h3>Match stats</h3><div id="lm-stats"></div><h3 style="margin-top:12px">Ratings</h3><div id="lm-ratings"></div></div>
        <div><div class="m2d"><canvas id="lm-canvas" role="img" aria-label="Live match pitch view"></canvas></div>
          <div class="controls"><div class="seg" id="lm-mode">${[['key', 'Key'], ['extended', 'Extended'], ['full', 'Full']].map(([k, l]) => `<button data-act="lmmode" data-k="${k}" class="${k === 'extended' ? 'on' : ''}">${l}</button>`).join('')}</div><button class="btn" data-act="lmreplay">↺ Replay</button></div>
          <div class="controls"><button class="btn" data-act="lmpause" id="lm-pause">⏸ Pause</button>
            <div class="seg">${[1, 2, 4].map((s) => `<button class="${LM.speed === s ? 'on' : ''}" data-act="lmspeed" data-s="${s}">${s}x</button>`).join('')}</div>
            <button class="btn" data-act="lmskip">⏭ Skip to full time</button></div>
          <div class="panel"><div class="spread"><h3>Touchline</h3><small id="lm-subsleft"></small></div>
            <div class="row" style="margin-top:8px"><span>Mentality:</span><div class="seg" id="lm-ment">${Object.entries(E.MENTALITY).map(([k, mm]) => `<button data-act="lmment" data-m="${k}" class="${m.sides[si].mentality === k ? 'on' : ''}">${mm.label}</button>`).join('')}</div></div>
            <div class="row" style="margin-top:10px"><span>Formation:</span><div class="seg" id="lm-form">${Object.keys(E.FORMATIONS).map((k) => `<button data-act="lmform" data-f="${k}" class="${m.sides[si].formation === k ? 'on' : ''}">${k}</button>`).join('')}</div></div>
            <div class="row" style="margin-top:10px"><span>Shout:</span><div class="seg" id="lm-shout">${Object.entries(E.SHOUTS).map(([k, sh]) => `<button data-act="lmshout" data-k="${k}">${sh.label}</button>`).join('')}</div></div>
            <div class="row" style="margin-top:10px" id="lm-subs"></div>
            <div id="lm-talk"></div></div>
        </div>
        <div class="panel"><h3>Commentary</h3><ul class="comm" id="lm-comm" aria-live="polite"><li class="info"><span class="m">0'</span>Kick-off! ${esc(H.name)} v ${esc(A.name)}.</li></ul></div>
      </div>`;
    document.body.appendChild(div);
    LM.view = M2D.create(document.getElementById('lm-canvas'), S, m, {});
    LM.view.setSpeed(LM.speed);
    window.__m2d = LM.view;
    renderSubs(); updateStats();
    LM.timer = setTimeout(tick, 600);
  }
  const SPEEDS = { 1: 1500, 2: 800, 4: 300 };
  function tick() {
    if (!LM || LM.paused || LM.finished) return;
    const m = LM.m;
    const evs = E.stepMatch(S, m);
    for (const e of evs) {
      addComm(e);
      if (e.type === 'injury' && e.side === LM.si) toast('Injury! Consider a substitution.');
    }
    LM.view.onMinute(evs);
    updateStats();
    if (evs.some((e) => e.type === 'sub' || e.type === 'red')) renderSubs();
    if (m.min === 45 && !LM.htDone) { LM.htDone = true; halfTime(); return; }
    if (m.done) return fullTime();
    LM.timer = setTimeout(tick, LM.view.minuteDelay(evs, LM.speed));
  }
  function addComm(e) {
    const li = document.createElement('li');
    const ours = e.side === LM.si;
    li.className = `${e.type} ${e.type === 'goal' && !ours ? 'them' : ''}`;
    li.innerHTML = `<span class="m">${e.min}'</span>${esc(e.text)}`;
    const ul = document.getElementById('lm-comm');
    if (ul) ul.prepend(li);
  }
  function info(text) { addComm({ min: LM.m.min, type: 'info', side: -1, text }); }
  function updateStats() {
    const m = LM.m;
    document.getElementById('lm-score').textContent = `${m.score[0]} - ${m.score[1]}`;
    document.getElementById('lm-clock').textContent = m.done ? 'FT' : m.min + "'";
    const tot = m.poss[0] + m.poss[1] || 1;
    const pp = Math.round(m.poss[0] * 100 / tot);
    document.getElementById('lm-stats').innerHTML = statBar(pp, 100 - pp, 'Possession %') + statBar(m.shots[0], m.shots[1], 'Shots') + statBar(m.onT[0], m.onT[1], 'On target') + statBar(m.xg[0], m.xg[1], 'xG', (v) => v.toFixed(2));
    const rows = (side, si) => side.xi.map((id) => `<div class="rt">${posB(P(id).pos)}<span>${esc(P(id).name.split(' ').slice(-1)[0])} ${fitB(Math.round(side.mf[id]))}</span><span class="r ${rCls(m.pr[id])}">${m.pr[id].toFixed(1)}</span></div>`).join('');
    document.getElementById('lm-ratings').innerHTML = `<small>${esc(S.clubs[m.sides[LM.si].cid].name)}</small>${rows(m.sides[LM.si], LM.si)}`;
  }
  function renderSubs() {
    const side = LM.m.sides[LM.si];
    document.getElementById('lm-subsleft').textContent = `Subs left: ${side.subsLeft}`;
    const el = document.getElementById('lm-subs');
    if (side.subsLeft <= 0 || !side.bench.length) { el.innerHTML = '<small>No substitutions left.</small>'; return; }
    el.innerHTML = `<span>Sub:</span><select id="lm-out">${side.xi.map((id) => `<option value="${id}">OFF ${P(id).pos} ${esc(P(id).name)} (${Math.round(side.mf[id])}%${side.hurt.includes(id) ? ' INJ' : ''})</option>`).join('')}</select>
      <select id="lm-in">${side.bench.map((id) => `<option value="${id}">ON ${P(id).pos} ${esc(P(id).name)} (${ovr(P(id))})</option>`).join('')}</select><button class="btn sm blue" data-act="lmsub">Make sub</button>`;
  }
  function halfTime() {
    info('Half-time.');
    document.getElementById('lm-talk').innerHTML = `<div class="okbox" style="margin-top:10px"><b>Half-time team talk</b><div class="row" style="margin-top:8px">
      <button class="btn sm" data-act="talk" data-k="encourage">Encourage them</button><button class="btn sm" data-act="talk" data-k="demand">Demand more</button><button class="btn sm" data-act="talk" data-k="calm">Stay calm</button></div></div>`;
  }
  function teamTalk(k) {
    const m = LM.m, si = LM.si;
    const diff = m.score[si] - m.score[1 - si];
    const xi = m.sides[si].xi.map(P);
    let txt, d;
    if (k === 'encourage') { d = diff < 0 ? 4 : 2; txt = 'The players respond well to your encouragement.'; }
    else if (k === 'demand') { d = diff <= 0 ? 6 : -4; txt = diff <= 0 ? 'The players are fired up!' : 'The players feel you are being unfair.'; }
    else { d = diff > 0 ? 4 : 1; txt = 'The players look focused.'; }
    xi.forEach((p) => { p.morale = Math.max(20, Math.min(100, p.morale + d)); });
    document.getElementById('lm-talk').innerHTML = '';
    info(txt + ' Second half under way.');
    LM.timer = setTimeout(tick, SPEEDS[LM.speed]);
  }
  function fullTime() {
    if (LM.finished) return;
    LM.finished = true;
    clearTimeout(LM.timer);
    info('Full time!');
    updateStats();
    const out = E.finishRound(S, LM.m);
    save();
    setTimeout(() => showFullTime(out), 600);
  }
  function showFullTime(out) {
    const m = out.userMatch;
    const c = me();
    const si = m.sides.findIndex((s) => s.cid === c.id);
    const H = S.clubs[m.sides[0].cid], A = S.clubs[m.sides[1].cid];
    const res = out.log.gf > out.log.ga ? 'Victory' : out.log.gf < out.log.ga ? 'Defeat' : 'Draw';
    const motm = m.fx.motm != null ? P(m.fx.motm) : null;
    const others = out.results[c.league].filter((fx) => fx !== m.fx);
    const t = E.leagueTable(S, c.league);
    openModal(`<div class="modal-head"><div><h3>Full time · ${res}</h3><small>${esc(lgOf(c).name)}</small></div></div>
      <div class="nextmatch"><div class="team-big">${crest(H, 'lg')}<b>${esc(H.name)}</b></div><div class="vs" style="color:var(--text);font-size:2.4rem">${m.score[0]} - ${m.score[1]}</div><div class="team-big">${crest(A, 'lg')}<b>${esc(A.name)}</b></div></div>
      <div class="grid g2"><div>${statBar(m.fx.stats.poss, 100 - m.fx.stats.poss, 'Possession %')}${statBar(m.shots[0], m.shots[1], 'Shots')}${statBar(m.onT[0], m.onT[1], 'On target')}${statBar(m.xg[0], m.xg[1], 'xG', (v) => v.toFixed(2))}
        <p>${motm ? `⭐ Player of the match: <b>${esc(motm.name)}</b> (${esc(S.clubs[motm.club] ? S.clubs[motm.club].name : '')})` : ''}</p>
        <h3>Goals</h3>${m.events.filter((e) => e.type === 'goal').map((e) => `<div>${e.min}' ${esc(P(e.pid) ? P(e.pid).name : '')} <small>(${esc(S.clubs[m.sides[e.side].cid].short)})</small></div>`).join('') || '<small>No goals.</small>'}</div>
        <div><h3>Other results</h3>${others.map((fx) => `<div class="spread" style="padding:3px 0"><span class="grow" style="text-align:right">${esc(S.clubs[fx.h].name)}</span><b style="min-width:46px;text-align:center">${fx.hg}-${fx.ag}</b><span class="grow">${esc(S.clubs[fx.a].name)}</span></div>`).join('')}
          <h3 style="margin-top:12px">Table</h3>${miniTable(t, t.slice(0, 10))}</div></div>
      <div class="row" style="margin-top:12px"><button class="btn primary" data-act="ftdone">Continue ▸</button></div>`, true);
    void si;
  }

  // ---------- Actions ----------
  const ACT = {
    load() { S = loadSave(); render(); },
    startlg(d) { UI.startLg = d.lg; renderStart(); },
    newgame(d) {
      const name = (document.getElementById('mgr').value || '').trim() || 'The Gaffer';
      const go = () => { S = E.newGame(name, d.lg, +d.i); UI.view = 'home'; UI.inboxSel = null; UI.comp = null; closeModal(); commit(); };
      if (loadSave()) ask('Start a new career? Your saved game will be replaced.', 'Start new career', go); else go();
    },
    menu() { save(); S = null; renderStart(); },
    reset() { ask('Delete your saved career? This cannot be undone.', 'Delete save', () => { try { localStorage.removeItem(KEY); } catch (e) { /* ignore */ } S = null; closeModal(); renderStart(); }); },
    askyes() { const f = UI.pending; UI.pending = null; if (f) f(); },
    view(d) { UI.view = d.v; closeModal(); render(); window.scrollTo(0, 0); },
    continue: doContinue,
    close: closeModal,
    openmsg(d) { UI.inboxSel = +d.id; UI.view = 'inbox'; render(); },
    choice(d) { const r = E.respond(S, +d.id, d.k); toast(r); commit(); },
    acceptoffer(d) { const r = E.acceptOffer(S, +d.id); toast(r.text); commit(); },
    rejectoffer(d) { E.rejectOffer(S, +d.id); toast('Bid rejected.'); commit(); },
    player(d) { showPlayer(+d.id); },
    squadtab(d) { UI.squadTab = d.t; render(); },
    sort(d) { if (UI.sort.k === d.k) UI.sort.d *= -1; else UI.sort = { k: d.k, d: ['name', 'pos', 'age', 'contract'].includes(d.k) ? 1 : -1 }; render(); },
    setsel(d) { closeModal(); withUndo('Team sheet updated.', [TACT], () => setSel(+d.id, d.to)); },
    cycle(d) {
      const id = +d.id; const t = S.tactics;
      withUndo(`${P(id).name}: ${t.xi.includes(id) ? 'on the bench' : t.bench.includes(id) ? 'left out' : 'in the XI'}.`, [TACT], () => {
        if (t.xi.includes(id)) setSel(id, 'sub'); else if (t.bench.includes(id)) setSel(id, 'none'); else setSel(id, 'xi');
      });
    },
    undo() { const f = UI.undo; UI.undo = null; document.getElementById('toast').hidden = true; if (f) f(); },
    formation(d) { S.tactics.formation = d.f; commit(); },
    mentality(d) { S.tactics.mentality = d.m; commit(); },
    autopick() { E.autoPick(S); toast('Best available team picked.'); commit(); },
    clearxi() { S.tactics.xi = []; S.tactics.bench = []; commit(); },
    renew(d) { const p = P(+d.id); ask(`Offer ${p.name} a 3-year deal at ${eur(E.renewDemand(p))} a week?`, 'Offer deal', () => { E.renew(S, p.id, 3); toast('Contract signed.'); closeModal(); commit(); }); },
    listtoggle(d) {
      const p = P(+d.id); closeModal();
      const key = { get: () => ({ listed: p.listed, morale: p.morale }), set: (v) => { p.listed = v.listed; p.morale = v.morale; } };
      withUndo(p.listed ? 'Removed from the transfer list.' : 'Transfer listed. Bids may arrive in the window.', [key], () => { p.listed = !p.listed; p.morale = Math.max(20, p.morale - (p.listed ? 6 : 0)); });
    },
    findbuyer(d) {
      const o = E.findBuyer(S, +d.id); const p = P(+d.id);
      if (!o) return;
      if (o.error) return toast(o.error);
      const club = S.clubs[o.cid];
      openModal(`<div class="modal-head"><h2>Offer for ${esc(p.name)}</h2><button class="x" data-act="close">×</button></div><p>${clubL(club, 'lg')}</p><p>${esc(club.name)} offer <b>${eur(o.fee)}</b>. His value is ${eur(E.valueOf(p))}.</p>
        <div class="row"><button class="btn primary" data-act="dosell" data-id="${p.id}" data-c="${o.cid}" data-fee="${o.fee}">Accept</button><button class="btn" data-act="close">Reject</button></div>`);
    },
    dosell(d) { if (E.sell(S, +d.id, +d.c, +d.fee)) toast('Player sold.'); else toast('Sale failed.'); closeModal(); commit(); },
    release(d) { const p = P(+d.id); ask(`Release ${p.name}? You pay ${eur(p.wage * 4)}.`, 'Release', () => { if (E.release(S, p.id)) toast('Player released.'); else toast(`You need more than ${E.MIN_SQUAD} players.`); closeModal(); commit(); }); },
    pfocus() { },
    shortlist(d) { const id = +d.id; S.shortlist = S.shortlist.includes(id) ? S.shortlist.filter((x) => x !== id) : S.shortlist.concat(id); save(); showPlayer(id); if (UI.view === 'transfers') render(); },
    bidopen(d) { showBid(+d.id); },
    bid(d) {
      const p = P(+d.id);
      const fee = d.fee != null ? +d.fee : Math.max(0, Math.round(+document.getElementById('bidfee').value || 0));
      const r = E.bid(S, p.id, fee);
      if (r.ok) { toast(r.text); closeModal(); commit(); }
      else { const el = document.getElementById('bidmsg'); if (el) { el.textContent = r.text; el.style.color = 'var(--warn)'; } else toast(r.text); if (r.ask && document.getElementById('bidfee')) document.getElementById('bidfee').value = r.ask; }
    },
    tfocus(d) { S.training.focus = d.k; commit(); },
    tint(d) { S.training.intensity = d.k; commit(); },
    report(d) { showReport(+d.i); },
    comp(d) { UI.comp = d.lg; render(); },
    comptab(d) { UI.compTab = d.t; render(); },
    newslg(d) { UI.newsLg = d.lg; render(); },
    takejob(d) { E.takeJob(S, +d.id); closeModal(); UI.view = 'home'; commit(); },
    newseason() { E.newSeason(S); closeModal(); UI.view = 'home'; commit(); toast(`Welcome to the ${S.season}/${String(S.season + 1).slice(2)} season!`); },
    press(d) { const txt = E.applyPress(S, UI.pressQ, d.k); save(); showPreMatch(txt); },
    prematch() { showPreMatch(); },
    totactics() { closeModal(); UI.view = 'tactics'; render(); },
    live: startLive,
    quick() { closeModal(); const m = E.startUserMatch(S); E.runMatch(S, m); const out = E.finishRound(S, m); save(); render(); showFullTime(out); },
    ftdone() { closeModal(); if (LM && LM.view) LM.view.destroy(); const el = document.getElementById('match'); if (el) el.remove(); LM = null; UI.view = 'home'; render(); },
    lmpause() { LM.paused = !LM.paused; LM.view.pause(LM.paused); document.getElementById('lm-pause').textContent = LM.paused ? '▶ Resume' : '⏸ Pause'; if (!LM.paused && !document.getElementById('lm-talk').innerHTML) tick(); else clearTimeout(LM.timer); },
    lmspeed(d) { LM.speed = +d.s; LM.view.setSpeed(LM.speed); document.querySelectorAll('[data-act="lmspeed"]').forEach((b) => b.classList.toggle('on', b.dataset.s === d.s)); },
    lmskip() { clearTimeout(LM.timer); LM.view.pause(true); LM.paused = false; document.getElementById('lm-talk').innerHTML = ''; while (!LM.m.done) { const evs = E.stepMatch(S, LM.m); evs.forEach(addComm); } updateStats(); fullTime(); },
    lmmode(d) { LM.view.setMode(d.k); document.querySelectorAll('#lm-mode button').forEach((b) => b.classList.toggle('on', b.dataset.k === d.k)); },
    lmreplay() { LM.view.replay(); },
    lmshout(d) { const cur = LM.m.sides[LM.si].shout === d.k ? null : d.k; E.setShout(LM.m, LM.si, cur); document.querySelectorAll('#lm-shout button').forEach((b) => b.classList.toggle('on', b.dataset.k === cur)); info(cur ? `Shout: ${E.SHOUTS[cur].label}!` : 'Shout cleared.'); },
    lmment(d) { E.setMentality(LM.m, LM.si, d.m); document.querySelectorAll('#lm-ment button').forEach((b) => b.classList.toggle('on', b.dataset.m === d.m)); info(`Mentality changed to ${E.MENTALITY[d.m].label}.`); },
    lmform(d) { E.setFormation(LM.m, LM.si, d.f); document.querySelectorAll('#lm-form button').forEach((b) => b.classList.toggle('on', b.dataset.f === d.f)); info(`Formation changed to ${d.f}.`); },
    lmsub() { const out = +document.getElementById('lm-out').value, inn = +document.getElementById('lm-in').value; if (E.makeSub(S, LM.m, LM.si, out, inn)) { addComm(LM.m.events[LM.m.events.length - 1]); LM.view.sync(); renderSubs(); updateStats(); } },
    talk(d) { teamTalk(d.k); }
  };

  const TACT = { get: () => S.tactics, set: (v) => { S.tactics = v; } };
  function setSel(id, to) {
    const t = S.tactics;
    const p = P(id);
    t.xi = t.xi.filter((x) => x !== id);
    t.bench = t.bench.filter((x) => x !== id);
    if (to === 'xi') {
      if (t.xi.length >= 11) { toast('Your XI is full. Moved to the bench instead.'); to = 'sub'; }
      else if (!E.canPlay(p)) { toast(`${p.name} is not available.`); return; }
      else { t.xi.push(id); return; }
    }
    if (to === 'sub') {
      if (t.bench.length >= E.BENCH) { toast('The bench is full.'); return; }
      t.bench.push(id);
    }
  }

  document.addEventListener('click', (e) => {
    const t = e.target.closest('[data-act]');
    if (!t || t.tagName === 'SELECT') return;
    const fn = ACT[t.dataset.act];
    if (fn) { e.preventDefault(); e.stopPropagation(); fn(t.dataset, t); }
  });
  modalRoot.addEventListener('click', (e) => { if (e.target === modalRoot && !LM && !S?.sacked) closeModal(); });
  document.addEventListener('change', (e) => {
    const t = e.target;
    if (t.dataset.act === 'pfocus') { const p = P(+t.dataset.id); p.focus = t.value || null; save(); toast(p.focus ? `${p.name} now trains ${E.ATTR_LABEL[p.focus]}.` : `${p.name} follows the team plan.`); return; }
    if (t.dataset.mk) {
      const k = t.dataset.mk;
      UI.mk[k] = k === 'short' || k === 'exp' ? t.checked : ['age', 'min', 'price'].includes(k) ? +t.value : t.value;
      render();
    }
  });
  let qT = null;
  document.addEventListener('input', (e) => {
    if (e.target.id === 'mkq') {
      clearTimeout(qT);
      const v = e.target.value;
      qT = setTimeout(() => { UI.mk.q = v; render(); const el = document.getElementById('mkq'); if (el) { el.focus(); el.setSelectionRange(v.length, v.length); } }, 300);
    }
  });

  window.__gaffer = () => S; // for automated tests
  S = loadSave();
  render();
})();
