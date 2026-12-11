/* Gaffer — the living world: calendar, board, fans, press, news, contracts, player talks. */
(function (root) {
  'use strict';
  const E = root.Engine || require('./engine.js');
  const { rnd, pick, clamp, round5k, msg, ovr, valueOf, wageOf, squadOf, LEAGUES } = E;
  const eur = (n) => '€' + Math.round(n).toLocaleString('en-IE');
  const MGR_F = ['Paddy', 'Stephen', 'Declan', 'Martin', 'Gary', 'Brian', 'Luis', 'Carlo', 'Jürgen', 'Didier', 'Hans', 'Rafa', 'Pep', 'Mick', 'Roy', 'Marco', 'Thierry', 'Sergio'];
  const MGR_L = ['Byrne', 'Doyle', 'Kenny', 'Walsh', 'Hargreaves', 'Ortega', 'Bellini', 'Kramer', 'Laurent', 'Vogel', 'Marín', 'Costa', 'Delaney', 'Brennan', 'Ferraro', 'Dubois', 'Navarro'];
  const mgrName = () => pick(MGR_F) + ' ' + pick(MGR_L);

  // ---------- Calendar ----------
  function seasonStart(season) {
    const d = new Date(season, 7, 7);
    while (d.getDay() !== 6) d.setDate(d.getDate() + 1); // first Saturday from 7 Aug
    return d;
  }
  function dateOf(state, round) {
    const d = seasonStart(state.season);
    d.setDate(d.getDate() + 14 * (round == null ? state.round : round));
    return d;
  }
  function dateText(d) {
    return d.toLocaleDateString('en-IE', { weekday: 'short', day: 'numeric', month: 'short', year: 'numeric' });
  }
  function windowOpen(state) {
    if (state.seasonOver) return true;
    const m = dateOf(state).getMonth();
    return m === 7 || m === 0; // August and January
  }
  function windowText(state) {
    if (windowOpen(state)) return state.seasonOver ? 'Pre-season window open' : 'Transfer window open';
    return 'Window closed · free agents only';
  }

  // ---------- News feed ----------
  function news(state, tag, headline, body, league) {
    state.news.unshift({ id: state.msgId++, season: state.season, round: state.round, date: dateOf(state).toISOString(), tag, headline, body: body || '', league: league || null });
    if (state.news.length > 120) state.news.length = 120;
  }
  function choiceMsg(state, title, body, scenario, choices, data) {
    msg(state, title, body, Object.assign({ scenario, choices, done: false }, data || {}));
  }

  // ---------- Setup ----------
  function ensure(state) {
    if (!state.news) state.news = [];
    if (!state.board) state.board = { conf: 62, fans: 60, warned: false, bonusSeason: null };
    if (!state.press) state.press = null;
    if (!state.sponsor) state.sponsor = { perWin: 0, season: null };
    state.clubs.forEach((c) => { if (!c.manager) c.manager = mgrName(); });
    Object.values(state.players).forEach((p) => {
      if (p.contract == null) p.contract = p.age <= 17 ? 3 : p.age <= 21 ? rnd(2, 4) : rnd(1, 4);
    });
    const u = state.clubs[state.userClub];
    u.manager = state.manager;
    if (E.ensurePeople) E.ensurePeople(state);
  }

  function init(state) {
    ensure(state);
    const u = state.clubs[state.userClub];
    const lg = E.leagueOf(state, u);
    news(state, 'Appointment', `${u.name} appoint ${state.manager} as manager`, `The ${lg.name} club confirmed the appointment on a two-year deal. The board wants ${E.targetText(E.boardTarget(state, u))}.`, u.league);
    LEAGUES.forEach((l) => {
      const fav = state.clubs.filter((c) => c.league === l.id).sort((a, b) => b.rep - a.rep)[0];
      news(state, 'Preview', `${l.name}: ${fav.name} are title favourites`, `Pundits tip ${fav.name} and manager ${fav.manager} to win the ${l.name} this season.`, l.id);
    });
  }

  // ---------- Board and fans ----------
  function boardMood(v) {
    return v >= 80 ? 'Delighted' : v >= 65 ? 'Pleased' : v >= 45 ? 'Satisfied' : v >= 30 ? 'Concerned' : v >= 15 ? 'Unhappy' : 'Furious';
  }
  function userPos(state) {
    const u = state.clubs[state.userClub];
    return E.leagueTable(state, u.league).findIndex((r) => r.id === u.id) + 1;
  }

  // ---------- After each round ----------
  function afterRound(state, out) {
    ensure(state);
    const u = state.clubs[state.userClub];
    const log = out.log;
    const res = log.gf > log.ga ? 1 : log.gf < log.ga ? -1 : 0;
    const pos = userPos(state);
    const target = E.boardTarget(state, u);
    const b = state.board;

    // board + fans
    b.conf = clamp(b.conf + res * 3 + (pos <= target ? 1 : -Math.min(3, (pos - target) / 2)), 0, 100);
    const big = Math.abs(log.gf - log.ga) >= 3;
    b.fans = clamp(b.fans + res * (log.home ? 4 : 3) + (big ? res * 3 : 0), 0, 100);

    // press stance payoff
    if (state.press && state.press.round === state.round - 1) {
      const st = state.press.stance;
      if (st === 'bold') { b.fans = clamp(b.fans + res * 3, 0, 100); squadOf(state, u).forEach((p) => { p.morale = clamp(p.morale + res * 3, 20, 100); }); }
    }
    // sponsor bonus
    if (res === 1 && state.sponsor.perWin && state.sponsor.season === state.season) {
      u.money += state.sponsor.perWin;
    }

    if (!state.seasonOver && b.conf < 30 && !b.warned) {
      b.warned = true;
      msg(state, 'Board: results must improve', `The chairman has called you in. "We are ${pos}${pos === 1 ? 'st' : 'th'}. That is not good enough. Things must change quickly."`);
    }
    if (b.conf >= 45) b.warned = false;
    if (!state.seasonOver && b.conf <= 8 && state.round >= 6) return sack(state, 'The board has lost faith after a run of poor results.');

    if (b.fans < 25 && Math.random() < 0.35) news(state, 'Fans', `${u.name} fans protest after another poor display`, `Banners calling for change were seen at the ground. Supporter mood: ${boardMood(b.fans).toLowerCase()}.`, u.league);

    worldEvents(state, out);
    userEvents(state, out, pos);
    if (state.seasonOver) seasonReview(state);
  }

  function sack(state, why) {
    const u = state.clubs[state.userClub];
    state.sacked = true;
    news(state, 'Sacked', `${u.name} sack ${state.manager}`, why, u.league);
    msg(state, 'You have been sacked', `${why}\nThank you for your work. Look at the job offers to carry on your career.`);
  }
  function jobOffers(state) {
    const u = state.clubs[state.userClub];
    const pool = state.clubs.filter((c) => c.id !== u.id && c.rep <= u.rep + 1);
    const out = [];
    while (out.length < 4 && pool.length) out.push(pool.splice(rnd(0, pool.length - 1), 1)[0]);
    return out.sort((a, b) => b.rep - a.rep);
  }
  function takeJob(state, cid) {
    const old = state.clubs[state.userClub];
    old.manager = mgrName();
    state.userClub = cid;
    const c = state.clubs[cid];
    c.manager = state.manager;
    state.sacked = false;
    state.board = { conf: 60, fans: 55, warned: false, bonusSeason: null };
    state.tactics.formation = c.formation;
    state.offers = [];
    state.shortlist = [];
    E.autoPick(state);
    news(state, 'Appointment', `${c.name} appoint ${state.manager}`, `${state.manager} takes over at ${c.name} and replaces ${old.name === c.name ? 'the old boss' : 'the outgoing manager'}.`, c.league);
    msg(state, 'Welcome to ' + c.name, `The board expects ${E.targetText(E.boardTarget(state, c))}. Good luck.`);
  }

  // ---------- World news ----------
  function worldEvents(state, out) {
    const u = state.clubs[state.userClub];
    const r = state.round;
    for (const lg of LEAGUES) {
      const table = E.leagueTable(state, lg.id);
      // manager sackings at struggling clubs
      if (r >= 5 && !state.seasonOver) {
        const bottom = table.slice(-3).map((row) => state.clubs[row.id]).filter((c) => c.id !== u.id);
        for (const c of bottom) {
          const form = table.find((row) => row.id === c.id).form.slice(-4);
          if (form.filter((x) => x === 'L').length >= 3 && Math.random() < 0.12) {
            const old = c.manager;
            c.manager = mgrName();
            c.formation = pick(Object.keys(E.FORMATIONS));
            squadOf(state, c).forEach((p) => { p.morale = clamp(p.morale + 8, 20, 100); });
            news(state, 'Sacked', `${c.name} sack ${old}`, `${c.name} have parted ways with ${old} after a poor run. ${c.manager} is the new manager and switches to ${c.formation}.`, lg.id);
          }
        }
      }
      // player of the month (every 2 rounds = about a month)
      if (r > 0 && r % 2 === 0 && (lg.id === u.league || Math.random() < 0.3)) {
        const best = Object.values(state.players).filter((p) => p.club != null && state.clubs[p.club].league === lg.id && p.rn >= Math.min(3, r))
          .sort((a, b) => E.avgRating(b) - E.avgRating(a) || b.goals - a.goals)[0];
        if (best) {
          const c = state.clubs[best.club];
          const month = dateOf(state, r - 1).toLocaleDateString('en-IE', { month: 'long' });
          news(state, 'Award', `${best.name} wins ${lg.name} Player of the Month`, `The ${c.name} ${best.pos === 'GK' ? 'keeper' : best.pos === 'DEF' ? 'defender' : best.pos === 'MID' ? 'midfielder' : 'forward'} takes the ${month} award: ${best.goals} goals, avg rating ${E.avgRating(best).toFixed(2)}.`, lg.id);
          if (c.id === u.id) { best.morale = clamp(best.morale + 10, 20, 100); msg(state, 'Award for ' + best.name, `${best.name} is ${lg.name} Player of the Month. His morale is sky high.`); }
        }
      }
      // title race / relegation storylines
      if (r >= 10 && r % 3 === 1 && table.length > 1 && !state.seasonOver && (lg.id === u.league || Math.random() < 0.25)) {
        const gap = table[0].pts - table[1].pts;
        const a = state.clubs[table[0].id], b2 = state.clubs[table[1].id];
        news(state, 'Title race', gap <= 3 ? `Title race heats up: ${a.name} and ${b2.name} split by ${gap} point${gap === 1 ? '' : 's'}` : `${a.name} open ${gap}-point lead at the top`, `${E.totalRounds(state) - r} rounds left in the ${lg.name}.`, lg.id);
      }
    }
    // takeovers and money trouble
    if (Math.random() < 0.025) {
      const c = pick(state.clubs.filter((x) => x.id !== u.id));
      const cash = round5k(c.rep * c.rep * 500 * Math.pow(E.leagueOf(state, c).strength / 55, 2));
      c.money += cash; c.rep = clamp(c.rep + 2, 35, 92);
      news(state, 'Takeover', `Takeover complete at ${c.name}`, `New owners promise big spending. Reported war chest: ${eur(cash)}.`, c.league);
    }
    if (Math.random() < 0.015) {
      const c = pick(state.clubs.filter((x) => x.id !== u.id));
      c.money = Math.round(c.money * 0.6);
      news(state, 'Finance', `${c.name} in financial trouble`, `Reports say ${c.name} must cut costs. Players could be sold cheaply.`, c.league);
    }
    // AI-to-AI transfers in the window
    if (windowOpen(state) && Math.random() < 0.45) aiTransfer(state);
    // rumours
    const stars = Object.values(state.players).filter((p) => p.club != null && ovr(p) >= 68).sort(() => Math.random() - 0.5).slice(0, 2);
    stars.forEach((p) => {
      if (Math.random() > 0.35) return;
      const from = state.clubs[p.club];
      const to = pick(state.clubs.filter((c) => c.rep > from.rep && c.id !== from.id)) || null;
      if (!to) return;
      news(state, 'Rumour', `${to.name} monitoring ${from.name}'s ${p.name}`, `Scouts from ${to.name} watched the ${p.age}-year-old ${p.pos === 'FWD' ? 'striker' : p.pos === 'MID' ? 'midfielder' : p.pos === 'DEF' ? 'defender' : 'keeper'} again this week. Valued at ${eur(valueOf(p))}.`, from.league);
      if (from.id === u.id) {
        p.morale = clamp(p.morale - 3, 20, 100);
        choiceMsg(state, `${p.name} unsettled by rumours`, `${p.name} has read the reports linking him to ${to.name}. His agent wants to know your plans.`, 'rumour', [['keep', 'He is not for sale'], ['open', 'We will listen to offers']], { pid: p.id, cid: to.id });
      }
    });
    // wonderkids
    const kids = Object.values(state.players).filter((p) => p.club != null && p.age <= 19 && p.rn >= 3 && E.avgRating(p) >= 7 && !p.hyped);
    if (kids.length && Math.random() < 0.4) {
      const k = pick(kids); k.hyped = true;
      const c = state.clubs[k.club];
      news(state, 'Wonderkid', `${c.name} teenager ${k.name} is turning heads`, `The ${k.age}-year-old has an average rating of ${E.avgRating(k).toFixed(2)}. Bigger clubs are watching.`, c.league);
    }
  }

  function aiTransfer(state) {
    const u = state.clubs[state.userClub];
    const buyer = pick(state.clubs.filter((c) => c.id !== u.id && c.squad.length < 28));
    if (!buyer) return;
    const cands = Object.values(state.players).filter((p) => p.club != null && p.club !== u.id && p.club !== buyer.id && state.clubs[p.club].rep < buyer.rep && ovr(p) >= buyer.rep - 6 && valueOf(p) * 1.3 <= buyer.money);
    if (!cands.length) return;
    const p = cands.sort((a, b) => ovr(b) - ovr(a))[rnd(0, Math.min(4, cands.length - 1))];
    const seller = state.clubs[p.club];
    const fee = round5k(valueOf(p) * (1.1 + Math.random() * 0.4));
    buyer.money -= fee; seller.money += fee;
    E.removeFromClub(state, p); E.addToClub(state, p, buyer); p.wage = wageOf(p); p.contract = rnd(3, 5);
    if (seller.squad.length < E.MIN_SQUAD + 2) E.fillSquad(state, seller, true);
    news(state, 'Transfer', `${buyer.name} sign ${p.name} from ${seller.name}`, `The ${p.age}-year-old moves for ${eur(fee)} on a ${p.contract}-year deal.`, buyer.league);
  }

  // ---------- Things that happen to you ----------
  function userEvents(state, out, pos) {
    if (state.sacked) return;
    const u = state.clubs[state.userClub];
    const squad = squadOf(state, u);
    const open = state.inbox.filter((m) => m.scenario && !m.done);
    const hasOpen = (sc, pid) => open.some((m) => m.scenario === sc && (pid == null || m.pid === pid));

    // unhappy players
    const xi = new Set(state.tactics.xi);
    const ranked = squad.slice().sort((a, b) => ovr(b) - ovr(a));
    ranked.slice(0, 14).forEach((p) => {
      if (hasOpen('unhappy', p.id) || p.talked === state.round) return;
      if ((p.morale < 45 || (!xi.has(p.id) && p.inj === 0 && Math.random() < 0.06 && state.round >= 3)) && Math.random() < 0.4) {
        p.talked = state.round;
        choiceMsg(state, `${p.name} wants to talk`, `${p.name} is not happy with his game time. "I came here to play football, boss."`, 'unhappy',
          [['promise', 'Promise him more games'], ['earn', 'Tell him to earn his place'], ['list', 'Put him on the transfer list']], { pid: p.id });
      }
    });
    // broken promises
    squad.forEach((p) => {
      if (p.promise != null && state.round >= p.promise) {
        const played = state.userLog.slice(-3).filter((l) => l.ratings.some(([id]) => id === p.id)).length;
        if (played < 2) { p.morale = clamp(p.morale - 25, 20, 100); msg(state, `${p.name} feels let down`, `You promised ${p.name} more football. He played ${played} of the last 3 games. Morale dropped.`); }
        else p.morale = clamp(p.morale + 5, 20, 100);
        p.promise = null;
      }
    });
    // contract talks
    const median = ovr(ranked[Math.floor(ranked.length / 2)] || ranked[0]);
    squad.filter((p) => p.contract <= 1 && ovr(p) >= median && !p.asked).slice(0, 1).forEach((p) => {
      if (Math.random() < 0.3) {
        p.asked = true;
        const d = renewDemand(p);
        choiceMsg(state, `Contract: ${p.name}'s agent calls`, `${p.name}'s deal ends this summer. His agent wants ${eur(d)} a week for 3 years. If you say no, he may leave for free.`, 'contract',
          [['accept', `Agree (${eur(d)}/wk)`], ['refuse', 'Say no for now']], { pid: p.id });
      }
    });
    // press conference stance memory clears
    // international duty (Sep, Oct, Nov, Mar)
    const month = dateOf(state).getMonth();
    if ([8, 9, 10, 2].includes(month) && state.round % 3 === 0) {
      const lgS = E.leagueOf(state, u).strength;
      const called = ranked.filter((p) => ovr(p) >= lgS + 8 && p.inj === 0).slice(0, 2);
      called.forEach((p) => { p.morale = clamp(p.morale + 6, 20, 100); p.fit = Math.max(50, p.fit - 12); });
      if (called.length) msg(state, 'International duty', `${called.map((p) => p.name).join(' and ')} ${called.length > 1 ? 'have' : 'has'} been called up for international games. Expect some tired legs.`);
    }
    // sponsor deal once a season
    if (state.round === 2 && state.sponsor.season !== state.season) {
      const lump = round5k(u.rep * u.rep * 60 * Math.pow(E.leagueOf(state, u).strength / 55, 2));
      const per = round5k(lump / 6);
      choiceMsg(state, 'New sponsor offer', `A local company wants its name on the shirt. Option A: ${eur(lump)} now. Option B: ${eur(per)} for every league win this season.`, 'sponsor',
        [['lump', `Take ${eur(lump)} now`], ['perwin', `${eur(per)} per win`]], { lump, per });
    }
    // discipline
    if (Math.random() < 0.05 && squad.length) {
      const p = pick(squad);
      if (!hasOpen('discipline'))
        choiceMsg(state, `${p.name} late for training`, `${p.name} turned up 40 minutes late for training again. The squad is watching how you react.`, 'discipline',
          [['fine', 'Fine him a week of wages'], ['warn', 'Give a private warning'], ['ignore', 'Let it go']], { pid: p.id });
    }
    // injury crisis
    const injured = squad.filter((p) => p.inj > 0).length;
    if (injured >= 4 && !hasOpen('physio') && Math.random() < 0.5) {
      msg(state, 'Physio: injury crisis', `${injured} players are injured. The physio suggests Light training or a Recovery focus for a while.`, { scenario: 'physio', done: true });
    }
    // board bonus
    if (state.board.conf >= 85 && state.board.bonusSeason !== state.season) {
      state.board.bonusSeason = state.season;
      const bonus = round5k(u.rep * u.rep * 120);
      u.money += bonus;
      msg(state, 'Board: extra funds', `The board is delighted with your work and releases ${eur(bonus)} for transfers.`);
    }
    // listed players attract bids
    squad.filter((p) => p.listed && windowOpen(state)).forEach((p) => {
      if (Math.random() < 0.4 && !state.offers.some((o) => o.pid === p.id)) {
        const buyers = state.clubs.filter((c) => c.id !== u.id && c.money > valueOf(p) * 0.7 && c.squad.length < E.MAX_SQUAD - 2);
        if (!buyers.length) return;
        const buyer = pick(buyers);
        const fee = round5k(valueOf(p) * (0.7 + Math.random() * 0.4));
        const id = state.msgId;
        state.offers.push({ id, pid: p.id, cid: buyer.id, fee, expires: state.round + 3 });
        msg(state, `Bid for ${p.name}`, `${buyer.name} bid ${eur(fee)} for transfer-listed ${p.name}.`, { offer: id });
      }
    });
  }

  function renewDemand(p) {
    const base = wageOf(p) * 1.25 * (p.morale < 50 ? 1.2 : 1);
    return Math.max(p.wage, Math.round(base / 50) * 50);
  }
  function renew(state, pid, years) {
    const p = state.players[pid];
    if (!p || p.club !== state.userClub) return false;
    p.wage = renewDemand(p);
    p.contract = years || 3;
    p.asked = false;
    p.morale = clamp(p.morale + 8, 20, 100);
    msg(state, `${p.name} signs new deal`, `${p.name} commits until ${state.season + p.contract} on ${eur(p.wage)} a week.`);
    news(state, 'Contract', `${p.name} signs new ${state.clubs[p.club].name} contract`, '', state.clubs[p.club].league);
    return true;
  }

  // Respond to a choice message
  function respond(state, msgId, key) {
    const m = state.inbox.find((x) => x.id === msgId);
    if (!m || m.done) return 'Already handled.';
    const p = m.pid != null ? state.players[m.pid] : null;
    const u = state.clubs[state.userClub];
    let reply = '';
    switch (m.scenario) {
      case 'unhappy':
        if (!p) { reply = 'He has left the club.'; break; }
        if (key === 'promise') { p.morale = clamp(p.morale + 15, 20, 100); p.promise = state.round + 3; reply = `${p.name} is pleased. Play him in at least 2 of the next 3 games.`; }
        else if (key === 'earn') { const ok = p.age < 27 || Math.random() < 0.5; p.morale = clamp(p.morale + (ok ? 6 : -10), 20, 100); reply = ok ? `${p.name} accepts the challenge.` : `${p.name} storms out of your office.`; }
        else { p.listed = true; p.morale = clamp(p.morale - 8, 20, 100); reply = `${p.name} is on the transfer list. Bids may come in during the window.`; }
        break;
      case 'rumour':
        if (!p) { reply = 'He has left the club.'; break; }
        if (key === 'keep') { p.morale = clamp(p.morale + 6, 20, 100); reply = 'You told the media he is not for sale. He seems settled.'; news(state, 'Press', `${state.manager}: "${p.name} is not for sale"`, '', u.league); }
        else { p.listed = true; reply = 'Clubs know you will listen to offers.'; }
        break;
      case 'contract':
        if (!p) { reply = 'He has left the club.'; break; }
        if (key === 'accept') { renew(state, p.id, 3); reply = 'Deal agreed.'; }
        else { p.morale = clamp(p.morale - 12, 20, 100); reply = `${p.name} is disappointed. You can still offer a deal from his profile.`; }
        break;
      case 'sponsor':
        state.sponsor.season = state.season;
        if (key === 'lump') { u.money += m.lump; state.sponsor.perWin = 0; reply = `${eur(m.lump)} added to the bank.`; }
        else { state.sponsor.perWin = m.per; reply = `You get ${eur(m.per)} for every league win.`; }
        break;
      case 'discipline':
        if (!p) { reply = 'He has left the club.'; break; }
        if (key === 'fine') { p.morale = clamp(p.morale - 8, 20, 100); u.money += p.wage; squadOf(state, u).forEach((x) => { if (x !== p) x.morale = clamp(x.morale + 1, 20, 100); }); reply = 'Fine issued. The squad respects the decision.'; }
        else if (key === 'warn') { p.morale = clamp(p.morale - 2, 20, 100); reply = 'Warning given.'; }
        else { squadOf(state, u).forEach((x) => { x.morale = clamp(x.morale - 2, 20, 100); }); reply = 'Some players think you are too soft.'; }
        break;
      default: reply = 'Done.';
    }
    m.done = true; m.reply = reply;
    return reply;
  }

  // ---------- Press conference ----------
  function pressConference(state) {
    const u = state.clubs[state.userClub];
    const fx = E.userFixture(state);
    if (!fx) return null;
    const opp = state.clubs[fx.h === u.id ? fx.a : fx.h];
    const t = E.leagueTable(state, u.league);
    const form = (t.find((r) => r.id === u.id).form || []).slice(-3);
    const star = squadOf(state, u).filter((p) => p.rn >= 2).sort((a, b) => E.avgRating(b) - E.avgRating(a))[0];
    const qs = [];
    qs.push({ q: `${opp.name} next. How do you see the game?`, a: [
      ['bold', 'We are the better side and we will show it.'],
      ['calm', 'We respect them. We will go for the win.'],
      ['deflect', 'They are the favourites. The pressure is on them.']] });
    if (form.filter((x) => x === 'L').length >= 2) qs.push({ q: 'Fans are worried after recent results. Is your job at risk?', a: [
      ['calm', 'Results will come. The players are working hard.'],
      ['bold', 'I am not happy with some performances. Changes are coming.'],
      ['deflect', 'I have the full backing of the board.']] });
    if (star) qs.push({ q: `${star.name} is in great form. Can he keep it up?`, a: [
      ['praise', `${star.name} has been brilliant. Top player.`],
      ['calm', 'No one is bigger than the team.'],
      ['deflect', 'I will not single anyone out.']], pid: star.id });
    const q = pick(qs);
    return Object.assign({ opp: opp.name, date: dateText(dateOf(state)) }, q);
  }
  function applyPress(state, q, key) {
    const u = state.clubs[state.userClub];
    const squad = squadOf(state, u);
    let text = '';
    if (key === 'bold') { squad.forEach((p) => { p.morale = clamp(p.morale + 3, 20, 100); }); text = 'Players are fired up. Fans love it — if you win.'; }
    else if (key === 'calm') { squad.forEach((p) => { p.morale = clamp(p.morale + 1, 20, 100); }); state.board.conf = clamp(state.board.conf + 1, 0, 100); text = 'A calm, sensible answer. The board approves.'; }
    else if (key === 'deflect') { text = 'Pressure moved off your players.'; squad.forEach((p) => { p.morale = clamp(p.morale + 1, 20, 100); }); }
    else if (key === 'praise' && q.pid != null) { const p = state.players[q.pid]; if (p) p.morale = clamp(p.morale + 10, 20, 100); text = 'He will be delighted to read that.'; }
    state.press = { round: state.round, stance: key };
    const headline = q.a.find((x) => x[0] === key);
    if (headline) news(state, 'Press', `${state.manager}: "${headline[1]}"`, `Pre-match press conference before ${q.opp}.`, u.league);
    return text;
  }

  // ---------- Season review & contracts ----------
  function seasonReview(state) {
    const h = state.history[state.history.length - 1];
    if (!h || h.reviewed) return;
    h.reviewed = true;
    const u = state.clubs[state.userClub];
    const b = state.board;
    if (h.pos <= h.target) b.conf = clamp(b.conf + 15 + (h.target - h.pos) * 3, 0, 100);
    else b.conf = clamp(b.conf - (h.pos - h.target) * 7, 0, 100);
    LEAGUES.forEach((lg) => {
      const champ = state.clubs[h.champions[lg.id]];
      news(state, 'Champions', `${champ.name} are ${lg.name} champions!`, `Manager ${champ.manager} lifts the trophy.`, lg.id);
    });
    if (h.golden) news(state, 'Award', `${h.golden.name} wins the Golden Boot with ${h.golden.goals} goals`, '', null);
    if (b.conf < 15) sack(state, `Finishing ${E.ordinal(h.pos)} was far below the target of ${E.ordinal(h.target)}.`);
    const leaving = squadOf(state, u).filter((p) => p.contract <= 1);
    if (leaving.length) msg(state, 'Contracts ending', `These players leave for free unless you renew them now (open the player, then Renew):\n${leaving.map((p) => `${p.name} (${p.pos}, ${ovr(p)})`).join('\n')}`);
  }

  function contractsAtSeasonEnd(state) {
    const u = state.clubs[state.userClub];
    Object.values(state.players).forEach((p) => {
      if (p.club == null) return;
      p.contract--;
      p.asked = false; p.listed = p.listed && p.club === u.id; p.promise = null;
      if (p.contract > 0) return;
      if (p.club === u.id) {
        if (u.squad.length > E.MIN_SQUAD) {
          E.removeFromClub(state, p); state.freeAgents.push(p.id);
          msg(state, `${p.name} leaves on a free`, `${p.name}'s contract has ended. He is now a free agent.`);
        } else p.contract = 1;
      } else if (Math.random() < 0.75) p.contract = rnd(1, 3);
      else {
        const c = state.clubs[p.club];
        E.removeFromClub(state, p); state.freeAgents.push(p.id);
        if (ovr(p) >= 70) news(state, 'Transfer', `${p.name} leaves ${c.name} as a free agent`, '', c.league);
      }
    });
  }

  // ---------- Wrap engine ----------
  const origNewGame = E.newGame, origFinish = E.finishRound, origNewSeason = E.newSeason;
  E.newGame = function () { const s = origNewGame.apply(null, arguments); init(s); return s; };
  E.finishRound = function (state, m) {
    ensure(state);
    const out = origFinish(state, m);
    afterRound(state, out);
    return out;
  };
  E.quickRound = function (state) {
    const m = E.startUserMatch(state);
    if (!m) return null;
    E.runMatch(state, m);
    return E.finishRound(state, m);
  };
  E.newSeason = function (state) {
    ensure(state);
    contractsAtSeasonEnd(state);
    origNewSeason(state);
    ensure(state);
    state.board.warned = false;
    LEAGUES.forEach((lg) => {
      const fav = state.clubs.filter((c) => c.league === lg.id).sort((a, b) => b.rep - a.rep)[0];
      news(state, 'Preview', `${lg.name} ${state.season}/${String(state.season + 1).slice(2)}: ${fav.name} start as favourites`, '', lg.id);
    });
  };
  Object.assign(E, { ensure, dateOf, dateText, windowOpen, windowText, news, boardMood, jobOffers, takeJob, respond, pressConference, applyPress, renewDemand, renew, userPos });
  if (typeof module !== 'undefined' && module.exports) module.exports = E;
})(typeof window !== 'undefined' ? window : globalThis);
