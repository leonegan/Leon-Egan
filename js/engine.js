/* Gaffer — game engine. All data is made up. No UI code here. */
(function (root) {
  'use strict';

  // ---------- Names (generic first/last names per country) ----------
  const NAMES = {
    ie: {
      f: ['Seán', 'Conor', 'Darragh', 'Cian', 'Oisín', 'Liam', 'Jack', 'Tadhg', 'Ronan', 'Eoin', 'Niall', 'Fionn', 'Aaron', 'Dylan', 'Ciarán', 'Shane', 'Rory', 'Gavin', 'Cathal', 'Killian', 'Evan', 'Jamie', 'Dara', 'Colm'],
      l: ['Murphy', 'Kelly', 'Byrne', 'Ryan', "O'Brien", 'Walsh', "O'Sullivan", 'Doyle', 'McCarthy', 'Gallagher', 'Doherty', 'Kennedy', 'Lynch', 'Quinn', 'Moore', 'Carroll', 'Connolly', 'Daly', 'Brennan', 'Kavanagh', 'Nolan', 'Fitzgerald', 'Power', 'Dunne', 'Brady', 'Keane', 'Flynn', 'Duffy', 'Moran', 'Healy']
    },
    en: {
      f: ['Harry', 'Oliver', 'George', 'Jack', 'Charlie', 'Alfie', 'Freddie', 'Archie', 'Tom', 'Ben', 'Sam', 'Joe', 'Max', 'Lewis', 'Callum', 'Ryan', 'Kyle', 'Jordan', 'Mason', 'Reece', 'Tyler', 'Ethan'],
      l: ['Smith', 'Jones', 'Taylor', 'Brown', 'Wilson', 'Evans', 'Thomas', 'Johnson', 'Roberts', 'Walker', 'Wright', 'Robinson', 'Thompson', 'White', 'Hughes', 'Edwards', 'Green', 'Hall', 'Wood', 'Clarke', 'Jackson', 'Turner', 'Hill', 'Cooper', 'Ward', 'Morris']
    },
    es: {
      f: ['Hugo', 'Pablo', 'Álvaro', 'Diego', 'Javier', 'Sergio', 'Adrián', 'Marcos', 'Raúl', 'Iker', 'Dani', 'Nacho', 'Rubén', 'Óscar', 'Mario', 'Jorge', 'Unai', 'Aitor', 'Rodrigo', 'Gonzalo'],
      l: ['García', 'Fernández', 'González', 'Rodríguez', 'López', 'Martínez', 'Sánchez', 'Pérez', 'Gómez', 'Martín', 'Jiménez', 'Ruiz', 'Hernández', 'Díaz', 'Moreno', 'Muñoz', 'Álvarez', 'Romero', 'Navarro', 'Torres', 'Ramos', 'Gil', 'Serrano', 'Molina']
    },
    it: {
      f: ['Luca', 'Marco', 'Matteo', 'Lorenzo', 'Andrea', 'Davide', 'Federico', 'Simone', 'Riccardo', 'Alessandro', 'Gianluca', 'Stefano', 'Nicolò', 'Tommaso', 'Pietro', 'Filippo', 'Fabio', 'Emanuele'],
      l: ['Rossi', 'Russo', 'Ferrari', 'Esposito', 'Bianchi', 'Romano', 'Colombo', 'Ricci', 'Marino', 'Greco', 'Bruno', 'Gallo', 'Conti', 'De Luca', 'Costa', 'Giordano', 'Mancini', 'Rizzo', 'Lombardi', 'Moretti', 'Barbieri', 'Fontana']
    },
    de: {
      f: ['Lukas', 'Leon', 'Felix', 'Jonas', 'Paul', 'Niklas', 'Tim', 'Jan', 'Moritz', 'Florian', 'Tobias', 'Julian', 'Max', 'Kai', 'Timo', 'Lars', 'Marvin', 'Dennis', 'Fabian', 'Sebastian'],
      l: ['Müller', 'Schmidt', 'Schneider', 'Fischer', 'Weber', 'Meyer', 'Wagner', 'Becker', 'Schulz', 'Hoffmann', 'Koch', 'Richter', 'Klein', 'Wolf', 'Schröder', 'Neumann', 'Schwarz', 'Braun', 'Zimmermann', 'Krüger', 'Hartmann', 'Lange']
    },
    fr: {
      f: ['Lucas', 'Hugo', 'Théo', 'Louis', 'Nathan', 'Enzo', 'Mathis', 'Tom', 'Clément', 'Antoine', 'Maxime', 'Julien', 'Bastien', 'Quentin', 'Romain', 'Yanis', 'Kylian', 'Rayan', 'Mehdi', 'Florian'],
      l: ['Martin', 'Bernard', 'Dubois', 'Thomas', 'Robert', 'Richard', 'Petit', 'Durand', 'Leroy', 'Moreau', 'Simon', 'Laurent', 'Lefebvre', 'Michel', 'Garcia', 'David', 'Bertrand', 'Roux', 'Vincent', 'Fournier', 'Morel', 'Girard']
    },
    world: {
      f: ['Kofi', 'Jonas', 'Erik', 'Piotr', 'Yusuf', 'Andrei', 'Sami', 'Mateus', 'Kwame', 'Ivan', 'Lars', 'Bruno', 'Tiago', 'Emeka', 'Hiro', 'Nikola', 'Omar', 'Sven', 'Diego', 'Moussa'],
      l: ['Mensah', 'Larsen', 'Kowalski', 'Novak', 'Demir', 'Popescu', 'Silva', 'Okafor', 'Nielsen', 'Horvat', 'Petrov', 'Diallo', 'Santos', 'Yilmaz', 'Berg', 'Jansen', 'Tanaka', 'Kovač', 'Haddad', 'Traoré']
    }
  };

  // ---------- Leagues and clubs (all made up) ----------
  const COLOURS = ['#1f7a3a', '#9b1c1c', '#c0392b', '#2c3e91', '#16a085', '#8e44ad', '#d35400', '#2980b9', '#b7950b', '#117864', '#6d214f', '#34495e'];
  const LEAGUES = [
    { id: 'IRL', name: 'Emerald Premier Division', country: 'Ireland', flag: '🇮🇪', strength: 55, names: 'ie',
      clubs: ['Liffey Rovers', 'Corrib United', 'Lee Valley FC', 'Boyne Athletic', 'Shannonside FC', 'Wicklow Harps', 'Mourne Albion', 'Atlantic Wanderers', 'Kilbeggan Town', 'Barrow Celtic'] },
    { id: 'ENG', name: 'Albion First League', country: 'England', flag: '🏴', strength: 74, names: 'en',
      clubs: ['Thameside City', 'Mersey Forest', 'Pennine United', 'Severn Rovers', 'Kingsbridge Athletic', 'Ashford Wanderers', 'Holloway Town', 'Calder Vale', 'Wessex Albion', 'Northgate United'] },
    { id: 'ESP', name: 'Liga Sol', country: 'Spain', flag: '🇪🇸', strength: 72, names: 'es',
      clubs: ['Unión Altamar', 'CD Montealto', 'Atlético Rioverde', 'Real Puertosol', 'Deportivo Brisa', 'CF Valdeoro', 'SD Peñaroja', 'Racing Marisol', 'UD Torreblanca', 'Club Olivar'] },
    { id: 'ITA', name: 'Lega Azzurra', country: 'Italy', flag: '🇮🇹', strength: 70, names: 'it',
      clubs: ['AC Montebello', 'FC Lagoverde', 'Virtus Collina', 'US Torrenera', 'Sporting Valfiore', 'AS Marebianco', 'Atletico Rocciosa', 'FC Roccalta', 'Unione Belcastello', 'Polisportiva Arno'] },
    { id: 'GER', name: 'Rheinliga', country: 'Germany', flag: '🇩🇪', strength: 68, names: 'de',
      clubs: ['FC Rheintal', 'SV Nordhafen', 'Eintracht Waldberg', 'TSV Hochfeld', 'VfB Steinbach', 'SC Elbufer', 'Fortuna Ostmark', '1. FC Lindenau', 'SpVgg Bergheim', 'Viktoria Mühlbach'] },
    { id: 'FRA', name: 'Ligue Étoile', country: 'France', flag: '🇫🇷', strength: 66, names: 'fr',
      clubs: ['Olympique Mirabel', 'AS Montclair', 'FC Riviera', 'Stade Valmont', 'RC Belle-Rive', 'US Clairfont', 'SC Rochenoire', 'Racing Lumière', 'FC Beaulac', 'Étoile Sainte-Claire'] }
  ];

  const POSITIONS = ['GK', 'DEF', 'MID', 'FWD'];
  const ATTRS = ['pace', 'shooting', 'passing', 'tackling', 'keeping', 'stamina'];
  const ATTR_LABEL = { pace: 'Pace', shooting: 'Shooting', passing: 'Passing', tackling: 'Tackling', keeping: 'Goalkeeping', stamina: 'Stamina' };
  const FORMATIONS = {
    '4-4-2': { DEF: 4, MID: 4, FWD: 2 },
    '4-3-3': { DEF: 4, MID: 3, FWD: 3 },
    '4-5-1': { DEF: 4, MID: 5, FWD: 1 },
    '3-5-2': { DEF: 3, MID: 5, FWD: 2 },
    '5-3-2': { DEF: 5, MID: 3, FWD: 2 },
    '3-4-3': { DEF: 3, MID: 4, FWD: 3 }
  };
  const MENTALITY = {
    defensive: { att: 0.86, def: 1.14, label: 'Defensive' },
    balanced: { att: 1, def: 1, label: 'Balanced' },
    attacking: { att: 1.14, def: 0.88, label: 'Attacking' }
  };
  // Touchline shouts: small, short-term nudges
  const SHOUTS = {
    press: { att: 1.02, def: 1.03, mid: 1.05, tire: 0.12, label: 'Press higher' },
    wide: { att: 1.04, def: 1, mid: 0.98, tire: 0.03, label: 'Get it wide' },
    direct: { att: 1.05, def: 0.98, mid: 0.95, tire: 0.03, label: 'Go direct' },
    calm: { att: 0.97, def: 1.03, mid: 1.04, tire: 0, label: 'Calm it down' }
  };
  const TRAINING_FOCUS = {
    balanced: { label: 'Balanced', attrs: ATTRS, rate: 0.09 },
    attacking: { label: 'Attacking', attrs: ['shooting', 'pace'], rate: 0.26 },
    defending: { label: 'Defending', attrs: ['tackling'], rate: 0.34 },
    passing: { label: 'Passing', attrs: ['passing'], rate: 0.34 },
    fitness: { label: 'Fitness', attrs: ['stamina', 'pace'], rate: 0.26 },
    goalkeeping: { label: 'Goalkeeping', attrs: ['keeping'], rate: 0.34 },
    recovery: { label: 'Recovery', attrs: [], rate: 0 }
  };
  const INTENSITY = {
    light: { label: 'Light', gain: 0.5, recover: 30, injury: 0, morale: 1 },
    normal: { label: 'Normal', gain: 1, recover: 22, injury: 0.004, morale: 0 },
    hard: { label: 'Hard', gain: 1.6, recover: 14, injury: 0.014, morale: -1 }
  };
  const SQUAD_SHAPE = { GK: 3, DEF: 7, MID: 7, FWD: 5 };
  const MIN_SQUAD = 16;
  const MAX_SQUAD = 32;
  const BENCH = 7;

  // ---------- Helpers ----------
  const rnd = (a, b) => Math.floor(Math.random() * (b - a + 1)) + a;
  const pick = (arr) => arr[Math.floor(Math.random() * arr.length)];
  const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v));
  const round5k = (n) => Math.max(5000, Math.round(n / 5000) * 5000);
  function weighted(items, wfn) {
    let tot = 0;
    const ws = items.map((i) => { const w = Math.max(0, wfn(i)); tot += w; return w; });
    if (tot <= 0) return pick(items);
    let r = Math.random() * tot;
    for (let i = 0; i < items.length; i++) { r -= ws[i]; if (r <= 0) return items[i]; }
    return items[items.length - 1];
  }
  const leagueOf = (state, club) => LEAGUES.find((l) => l.id === club.league);
  const moneyFactor = (lg) => Math.pow(lg.strength / 55, 2);

  // ---------- Players ----------
  function ovr(p) {
    const a = p.a;
    let v;
    switch (p.pos) {
      case 'GK': v = a.keeping * 0.75 + a.passing * 0.1 + a.pace * 0.05 + a.stamina * 0.1; break;
      case 'DEF': v = a.tackling * 0.5 + a.pace * 0.2 + a.passing * 0.15 + a.stamina * 0.15; break;
      case 'MID': v = a.passing * 0.45 + a.shooting * 0.15 + a.tackling * 0.15 + a.stamina * 0.15 + a.pace * 0.1; break;
      default: v = a.shooting * 0.55 + a.pace * 0.25 + a.passing * 0.1 + a.stamina * 0.1;
    }
    return Math.round(v);
  }
  function valueOf(p) {
    const o = ovr(p);
    let f;
    if (p.age <= 21) f = 1.5 + Math.max(0, p.pot - o) / 40;
    else if (p.age <= 24) f = 1.2;
    else if (p.age <= 29) f = 1;
    else if (p.age <= 31) f = 0.7;
    else f = 0.4;
    return round5k(Math.pow(o / 10, 4) * 180 * f);
  }
  const wageOf = (p) => Math.max(300, Math.round(valueOf(p) / 120 / 50) * 50);
  const avgRating = (p) => (p.rn ? p.rsum / p.rn : 0);

  function makeName(nat) {
    const pool = Math.random() < 0.2 ? NAMES.world : NAMES[nat] || NAMES.world;
    return pick(pool.f) + ' ' + pick(pool.l);
  }

  function makePlayer(state, pos, q, age, nat) {
    if (age == null) age = rnd(18, 34);
    const v = (c) => clamp(Math.round(c + rnd(-7, 7)), 5, 95);
    let a;
    switch (pos) {
      case 'GK': a = { pace: v(q - 15), shooting: rnd(5, 25), passing: v(q - 15), tackling: rnd(5, 25), keeping: v(q + 4), stamina: v(q - 5) }; break;
      case 'DEF': a = { pace: v(q - 3), shooting: v(q - 20), passing: v(q - 6), tackling: v(q + 5), keeping: rnd(3, 15), stamina: v(q) }; break;
      case 'MID': a = { pace: v(q - 4), shooting: v(q - 6), passing: v(q + 5), tackling: v(q - 6), keeping: rnd(3, 15), stamina: v(q + 3) }; break;
      default: a = { pace: v(q + 2), shooting: v(q + 6), passing: v(q - 6), tackling: v(q - 25), keeping: rnd(3, 15), stamina: v(q - 2) };
    }
    const p = {
      id: state.nextId++, name: makeName(nat || 'world'), nat: nat || 'world', age, pos, a,
      pot: 0, morale: rnd(65, 80), fit: 100, inj: 0, ban: 0, yc: 0,
      apps: 0, goals: 0, assists: 0, rsum: 0, rn: 0, club: null, wage: 0
    };
    const o = ovr(p);
    p.pot = clamp(age <= 21 ? o + rnd(5, 25) : age <= 25 ? o + rnd(0, 10) : o, o, 95);
    p.wage = wageOf(p);
    state.players[p.id] = p;
    return p;
  }

  const squadOf = (state, club) => club.squad.map((id) => state.players[id]);
  const canPlay = (p) => p.inj === 0 && p.ban === 0;

  function addToClub(state, p, club) {
    p.club = club.id;
    club.squad.push(p.id);
    state.freeAgents = state.freeAgents.filter((id) => id !== p.id);
  }
  function removeFromClub(state, p) {
    if (p.club == null) return;
    const club = state.clubs[p.club];
    club.squad = club.squad.filter((id) => id !== p.id);
    if (club.id === state.userClub) {
      state.tactics.xi = state.tactics.xi.filter((id) => id !== p.id);
      state.tactics.bench = state.tactics.bench.filter((id) => id !== p.id);
    }
    p.club = null;
  }
  function deletePlayer(state, p) {
    removeFromClub(state, p);
    state.freeAgents = state.freeAgents.filter((id) => id !== p.id);
    state.shortlist = state.shortlist.filter((id) => id !== p.id);
    delete state.players[p.id];
  }

  function fillSquad(state, club, youth) {
    const lg = leagueOf(state, club);
    const counts = { GK: 0, DEF: 0, MID: 0, FWD: 0 };
    squadOf(state, club).forEach((p) => counts[p.pos]++);
    for (const pos of POSITIONS) {
      while (counts[pos] < SQUAD_SHAPE[pos]) {
        const p = youth
          ? makePlayer(state, pos, club.rep - 18 + rnd(-4, 4), rnd(16, 18), lg.names)
          : makePlayer(state, pos, club.rep - 4 + rnd(-9, 6), null, lg.names);
        if (youth) p.pot = clamp(club.rep + rnd(-8, 18), ovr(p), 95);
        p.wage = wageOf(p);
        addToClub(state, p, club);
        counts[pos]++;
      }
    }
  }

  // ---------- New game ----------
  function boardTarget(state, club) {
    const rank = state.clubs.filter((c) => c.league === club.league && c.rep > club.rep).length;
    return rank === 0 ? 1 : Math.min(10, rank + 2);
  }
  function startMoney(lgIdx, idx) {
    const lg = LEAGUES[lgIdx];
    const rep = lg.strength + 12 - idx * 2.5;
    return round5k(rep * rep * 250 * moneyFactor(lg));
  }

  function newGame(manager, leagueId, clubIdx) {
    const state = {
      version: 2, manager: manager || 'The Gaffer', season: 2027, round: 0, nextId: 1,
      players: {}, clubs: [], freeAgents: [], fixtures: {}, userClub: 0,
      tactics: { formation: '4-4-2', mentality: 'balanced', xi: [], bench: [] },
      training: { focus: 'balanced', intensity: 'normal' },
      inbox: [], offers: [], shortlist: [], history: [], userLog: [], posHistory: [],
      seasonOver: false, lastUser: null, msgId: 1
    };
    LEAGUES.forEach((lg, li) => {
      lg.clubs.forEach((name, i) => {
        const club = {
          id: state.clubs.length, name, short: name.replace(/^(FC|AC|AS|CD|CF|SD|UD|US|SC|SV|TSV|VfB|RC|1\. FC|SpVgg|Real|Club|Racing|Unión|Atlético|Deportivo|Sporting|Virtus|Unione|Polisportiva|Olympique|Stade|Étoile|Eintracht|Fortuna|Viktoria|Atletico)\s+/i, '').slice(0, 3).toUpperCase(),
          colour: COLOURS[(i + li * 3) % COLOURS.length], league: lg.id,
          rep: Math.round(lg.strength + 12 - i * 2.5), money: startMoney(li, i),
          squad: [], formation: pick(Object.keys(FORMATIONS))
        };
        state.clubs.push(club);
        fillSquad(state, club, false);
      });
      state.fixtures[lg.id] = makeFixtures(state.clubs.filter((c) => c.league === lg.id).map((c) => c.id));
    });
    for (let i = 0; i < 30; i++) {
      const p = makePlayer(state, pick(['GK', 'DEF', 'DEF', 'MID', 'MID', 'FWD']), rnd(40, 64), null, pick(Object.keys(NAMES)));
      state.freeAgents.push(p.id);
    }
    const club = state.clubs.find((c) => c.league === leagueId && c.name === LEAGUES.find((l) => l.id === leagueId).clubs[clubIdx]);
    state.userClub = club.id;
    autoPick(state);
    msg(state, 'Welcome to ' + club.name, `Welcome, ${state.manager}. The board expects ${targetText(boardTarget(state, club))} in the ${leagueOf(state, club).name}. Set your team in Tactics, plan Training, then play your first match.`);
    return state;
  }
  function targetText(t) { return t === 1 ? 'a league title' : 'a top-' + t + ' finish'; }

  function makeFixtures(ids) {
    const n = ids.length;
    const arr = ids.slice();
    const rounds = [];
    for (let r = 0; r < n - 1; r++) {
      const round = [];
      for (let i = 0; i < n / 2; i++) {
        const a = arr[i], b = arr[n - 1 - i];
        round.push((r + i) % 2 === 0 ? { h: a, a: b } : { h: b, a: a });
      }
      rounds.push(round);
      arr.splice(1, 0, arr.pop());
    }
    const second = rounds.map((rd) => rd.map((m) => ({ h: m.a, a: m.h })));
    return rounds.concat(second).map((rd) => rd.map((m) => ({ h: m.h, a: m.a, hg: null, ag: null, goals: [] })));
  }
  const totalRounds = (state) => state.fixtures[LEAGUES[0].id].length;

  function msg(state, title, body, extra) {
    state.inbox.unshift(Object.assign({ id: state.msgId++, season: state.season, round: state.round, title, body, read: false }, extra || {}));
    if (state.inbox.length > 60) state.inbox.length = 60;
  }

  // ---------- Team selection ----------
  const fitScore = (p) => ovr(p) * (0.55 + 0.45 * p.fit / 100);

  function topUp(state, club, xi, formation) {
    xi = xi.filter((id) => club.squad.includes(id) && canPlay(state.players[id])).slice(0, 11);
    const f = FORMATIONS[formation];
    const need = { GK: 1, DEF: f.DEF, MID: f.MID, FWD: f.FWD };
    xi.forEach((id) => need[state.players[id].pos]--);
    const pool = squadOf(state, club).filter((p) => !xi.includes(p.id) && canPlay(p)).sort((x, y) => fitScore(y) - fitScore(x));
    for (const pos of POSITIONS) {
      while (need[pos] > 0) {
        const i = pool.findIndex((p) => p.pos === pos);
        if (i < 0) break;
        xi.push(pool[i].id); pool.splice(i, 1); need[pos]--;
      }
    }
    while (xi.length < 11 && pool.length) {
      let i = pool.findIndex((p) => p.pos !== 'GK');
      if (i < 0) i = 0;
      xi.push(pool[i].id); pool.splice(i, 1);
    }
    return xi;
  }
  function pickBench(state, club, xi, bench) {
    bench = (bench || []).filter((id) => club.squad.includes(id) && !xi.includes(id) && canPlay(state.players[id])).slice(0, BENCH);
    const pool = squadOf(state, club).filter((p) => !xi.includes(p.id) && !bench.includes(p.id) && canPlay(p)).sort((x, y) => fitScore(y) - fitScore(x));
    // one keeper on the bench if possible
    if (!bench.some((id) => state.players[id].pos === 'GK')) {
      const gi = pool.findIndex((p) => p.pos === 'GK');
      if (gi >= 0 && bench.length < BENCH) { bench.push(pool[gi].id); pool.splice(gi, 1); }
    }
    while (bench.length < BENCH && pool.length) bench.push(pool.shift().id);
    return bench;
  }
  function autoPick(state) {
    const club = state.clubs[state.userClub];
    state.tactics.xi = topUp(state, club, [], state.tactics.formation);
    state.tactics.bench = pickBench(state, club, state.tactics.xi, []);
  }
  function xiCounts(state, xi) {
    const c = { GK: 0, DEF: 0, MID: 0, FWD: 0 };
    xi.forEach((id) => { const p = state.players[id]; if (p) c[p.pos]++; });
    return c;
  }

  function setupFor(state, club, opp) {
    if (club.id === state.userClub) {
      const t = state.tactics;
      const xi = topUp(state, club, t.xi, t.formation);
      const bench = pickBench(state, club, xi, t.bench);
      return { xi, bench, formation: t.formation, mentality: t.mentality };
    }
    const formation = club.formation;
    const xi = topUp(state, club, [], formation);
    const bench = pickBench(state, club, xi, []);
    const diff = club.rep - opp.rep;
    const mentality = diff > 8 ? 'attacking' : diff < -8 ? 'defensive' : 'balanced';
    return { xi, bench, formation, mentality };
  }

  // ---------- Team strength ----------
  function teamRatings(state, side, home) {
    const groups = { GK: [], DEF: [], MID: [], FWD: [] };
    side.xi.forEach((id) => {
      const p = state.players[id];
      const mf = side.mf[id] != null ? side.mf[id] : p.fit;
      let e = ovr(p) * (0.6 + 0.4 * mf / 100) * (0.92 + 0.16 * p.morale / 100);
      if (side.hurt && side.hurt.includes(id)) e *= 0.5;
      groups[p.pos].push(e);
    });
    const avg = (g) => (g.length ? g.reduce((s, x) => s + x, 0) / g.length : 25);
    const n = (k) => groups[k].length;
    const gk = groups.GK.length ? Math.max(...groups.GK) : 20;
    const f = FORMATIONS[side.formation];
    const diff = Math.abs(n('DEF') - f.DEF) + Math.abs(n('MID') - f.MID) + Math.abs(n('FWD') - f.FWD) + Math.abs(n('GK') - 1);
    let pen = Math.max(0.7, 1 - 0.025 * diff);
    if (side.xi.length < 11) pen *= 0.9 * side.xi.length / 11 + 0.1;
    const mid = avg(groups.MID) * (0.8 + 0.05 * n('MID'));
    const att = avg(groups.FWD) * (0.85 + 0.07 * n('FWD')) * 0.7 + avg(groups.MID) * 0.3;
    const def = avg(groups.DEF) * (0.85 + 0.04 * n('DEF')) * 0.8 + gk * 0.2;
    const m = MENTALITY[side.mentality];
    const h = home ? 1.04 : 1;
    const sh = SHOUTS[side.shout] || { att: 1, def: 1, mid: 1 };
    return { att: att * m.att * sh.att * pen * h, def: def * m.def * sh.def * pen * h, mid: mid * sh.mid * pen * h, gk };
  }

  // Club strength for analysis (no match context)
  function clubProfile(state, club) {
    const setup = club.id === state.userClub
      ? { xi: topUp(state, club, state.tactics.xi, state.tactics.formation), formation: state.tactics.formation, mentality: 'balanced' }
      : { xi: topUp(state, club, [], club.formation), formation: club.formation, mentality: 'balanced' };
    const r = teamRatings(state, { xi: setup.xi, mf: {}, formation: setup.formation, mentality: 'balanced' }, false);
    return { att: Math.round(r.att), mid: Math.round(r.mid), def: Math.round(r.def), gk: Math.round(r.gk), formation: setup.formation, xi: setup.xi };
  }

  // ---------- Live match ----------
  const T = {
    goal: ['GOAL! {p} finds the net for {c}!', 'GOAL! {p} smashes it in!', '{p} scores! {c} celebrate.', 'GOAL! A cool finish from {p}.', 'GOAL! {p} heads it home!'],
    save: ['{p} shoots — great save by {k}.', '{k} denies {p}.', '{p} tests the keeper. {k} holds it.', 'Strong hand from {k} to stop {p}.'],
    miss: ['{p} fires wide.', '{p} heads over the bar.', 'Big chance for {p}, but it is off target.', '{p} hits the post!', '{p} drags it wide.'],
    yellow: ['Yellow card for {p} ({c}).'],
    red: ['RED CARD! {p} ({c}) is sent off!'],
    injury: ['{p} ({c}) is hurt and is struggling.']
  };
  const fill = (s, o) => s.replace(/\{(\w)\}/g, (_, k) => o[k] || '');

  function createMatch(state, fx, leagueId) {
    const H = state.clubs[fx.h], A = state.clubs[fx.a];
    const sides = [[H, A], [A, H]].map(([c, o]) => {
      const s = setupFor(state, c, o);
      const side = { cid: c.id, xi: s.xi.slice(), bench: s.bench.slice(), formation: s.formation, mentality: s.mentality, subsLeft: 5, mf: {}, hurt: [], off: [], played: s.xi.slice(), auto: true };
      s.xi.concat(s.bench).forEach((id) => { side.mf[id] = state.players[id].fit; });
      return side;
    });
    const m = { fx, league: leagueId, sides, min: 0, score: [0, 0], shots: [0, 0], onT: [0, 0], poss: [0, 0], events: [], pr: {}, yc: {}, xg: [0, 0], done: false };
    sides.forEach((s) => s.xi.forEach((id) => { m.pr[id] = 6.4; }));
    return m;
  }

  function addEvent(m, e) { m.events.push(e); return e; }

  function aiSubs(state, m, si) {
    const side = m.sides[si];
    if (side.subsLeft <= 0 || !side.bench.length) return;
    // injured first
    const targets = side.hurt.filter((id) => side.xi.includes(id));
    if (m.min >= 58) {
      const tired = side.xi.filter((id) => !targets.includes(id) && side.mf[id] < 62 && state.players[id].pos !== 'GK').sort((x, y) => side.mf[x] - side.mf[y]);
      if (m.min % 8 === 0 && tired.length) targets.push(tired[0]);
    }
    for (const out of targets) {
      if (side.subsLeft <= 0) break;
      const pos = state.players[out].pos;
      let cand = side.bench.filter((id) => state.players[id].pos === pos);
      if (!cand.length) cand = side.bench.filter((id) => state.players[id].pos !== 'GK' || pos === 'GK');
      if (!cand.length) continue;
      cand.sort((x, y) => ovr(state.players[y]) - ovr(state.players[x]));
      makeSub(state, m, si, out, cand[0]);
    }
  }

  function makeSub(state, m, si, outId, inId) {
    const side = m.sides[si];
    if (side.subsLeft <= 0 || !side.xi.includes(outId) || !side.bench.includes(inId)) return false;
    side.xi = side.xi.map((id) => (id === outId ? inId : id));
    side.bench = side.bench.filter((id) => id !== inId);
    side.off.push(outId);
    side.subsLeft--;
    if (!side.played.includes(inId)) side.played.push(inId);
    m.pr[inId] = 6.4;
    const c = state.clubs[side.cid];
    addEvent(m, { min: m.min, type: 'sub', side: si, text: `Sub for ${c.name}: ${state.players[inId].name} on, ${state.players[outId].name} off.` });
    return true;
  }

  function stepMatch(state, m) {
    if (m.done) return [];
    const before = m.events.length;
    m.min++;
    const r = [teamRatings(state, m.sides[0], true), teamRatings(state, m.sides[1], false)];
    const pm = Math.pow(r[0].mid, 2) / (Math.pow(r[0].mid, 2) + Math.pow(r[1].mid, 2));
    m.poss[Math.random() < pm ? 0 : 1]++;
    // fatigue
    m.sides.forEach((s) => s.xi.forEach((id) => {
      const p = state.players[id];
      const extra = SHOUTS[s.shout] ? SHOUTS[s.shout].tire : 0;
      s.mf[id] = Math.max(10, s.mf[id] - (0.2 + extra + 0.25 * (1 - p.a.stamina / 100)));
    }));
    // chance
    if (Math.random() < 0.092) {
      const si = Math.random() < pm ? 0 : 1;
      const atk = r[si], dfn = r[1 - si];
      const side = m.sides[si], opp = m.sides[1 - si];
      const club = state.clubs[side.cid];
      const shooter = state.players[weighted(side.xi, (id) => {
        const p = state.players[id];
        return p.pos === 'FWD' ? p.a.shooting * 3 : p.pos === 'MID' ? p.a.shooting * 1.2 : p.pos === 'DEF' ? p.a.shooting * 0.3 : 0;
      })];
      const keeperId = opp.xi.find((id) => state.players[id].pos === 'GK');
      const keeper = keeperId ? state.players[keeperId] : null;
      const pg = clamp(0.27 * Math.pow(atk.att / dfn.def, 2) * (0.6 + Math.random() * 0.8), 0.03, 0.75);
      m.shots[si]++;
      m.xg[si] += pg;
      if (Math.random() < pg) {
        m.score[si]++; m.onT[si]++;
        let assist = null;
        if (Math.random() < 0.72) {
          const others = side.xi.filter((id) => id !== shooter.id && state.players[id].pos !== 'GK');
          if (others.length) assist = state.players[weighted(others, (id) => state.players[id].a.passing)];
        }
        m.pr[shooter.id] += 1.0;
        if (assist) m.pr[assist.id] += 0.6;
        opp.xi.forEach((id) => { const pos = state.players[id].pos; if (pos === 'GK' || pos === 'DEF') m.pr[id] -= 0.3; });
        addEvent(m, { min: m.min, type: 'goal', side: si, pid: shooter.id, aid: assist ? assist.id : null,
          text: fill(pick(T.goal), { p: shooter.name, c: club.name }) + (assist ? ` Assist: ${assist.name}.` : '') });
      } else if (Math.random() < 0.45 && keeper) {
        m.onT[si]++;
        m.pr[shooter.id] += 0.15;
        m.pr[keeper.id] += 0.3;
        addEvent(m, { min: m.min, type: 'save', side: si, pid: shooter.id, text: fill(pick(T.save), { p: shooter.name, k: keeper.name }) });
      } else {
        m.pr[shooter.id] -= 0.05;
        addEvent(m, { min: m.min, type: 'miss', side: si, pid: shooter.id, text: fill(pick(T.miss), { p: shooter.name }) });
      }
    }
    // cards
    if (Math.random() < 0.042) {
      const si = rnd(0, 1);
      const side = m.sides[si];
      const outfield = side.xi.filter((id) => state.players[id].pos !== 'GK');
      if (outfield.length) {
        const id = pick(outfield);
        const p = state.players[id];
        const c = state.clubs[side.cid];
        m.pr[id] -= 0.3;
        if (m.yc[id]) {
          side.xi = side.xi.filter((x) => x !== id);
          side.off.push(id);
          m.pr[id] -= 1;
          addEvent(m, { min: m.min, type: 'red', side: si, pid: id, text: `Second yellow! ${p.name} (${c.name}) is sent off.` });
        } else {
          m.yc[id] = 1;
          addEvent(m, { min: m.min, type: 'yellow', side: si, pid: id, text: fill(T.yellow[0], { p: p.name, c: c.name }) });
        }
      }
    }
    if (Math.random() < 0.0008) {
      const si = rnd(0, 1);
      const side = m.sides[si];
      const outfield = side.xi.filter((id) => state.players[id].pos !== 'GK');
      if (outfield.length) {
        const id = pick(outfield);
        side.xi = side.xi.filter((x) => x !== id);
        side.off.push(id);
        m.pr[id] -= 1.5;
        addEvent(m, { min: m.min, type: 'red', side: si, pid: id, text: fill(T.red[0], { p: state.players[id].name, c: state.clubs[side.cid].name }) });
      }
    }
    // injuries
    if (Math.random() < 0.0095) {
      const si = rnd(0, 1);
      const side = m.sides[si];
      const fresh = side.xi.filter((id) => !side.hurt.includes(id));
      if (fresh.length) {
        const id = pick(fresh);
        side.hurt.push(id);
        addEvent(m, { min: m.min, type: 'injury', side: si, pid: id, text: fill(T.injury[0], { p: state.players[id].name, c: state.clubs[side.cid].name }) });
      }
    }
    m.sides.forEach((s, si) => { if (s.auto) aiSubs(state, m, si); });
    if (m.min >= 90) m.done = true;
    return m.events.slice(before);
  }

  function runMatch(state, m) { while (!m.done) stepMatch(state, m); return m; }

  function setFormation(m, si, formation) {
    if (E_FORMATIONS_OK(formation)) m.sides[si].formation = formation;
  }
  function E_FORMATIONS_OK(f) { return !!FORMATIONS[f]; }
  function setMentality(m, si, mentality) {
    if (MENTALITY[mentality]) m.sides[si].mentality = mentality;
  }
  function setShout(m, si, shout) {
    m.sides[si].shout = SHOUTS[shout] ? shout : null;
  }

  // Apply a finished match to the saved game
  function applyMatch(state, m) {
    const fx = m.fx;
    fx.hg = m.score[0]; fx.ag = m.score[1];
    fx.goals = m.events.filter((e) => e.type === 'goal').map((e) => ({ min: e.min, side: e.side, pid: e.pid }));
    const tot = m.poss[0] + m.poss[1] || 1;
    fx.stats = { xg: [+m.xg[0].toFixed(2), +m.xg[1].toFixed(2)], poss: Math.round(m.poss[0] * 100 / tot), shots: m.shots.slice(), onT: m.onT.slice() };
    const res = m.score[0] > m.score[1] ? [1, -1] : m.score[0] < m.score[1] ? [-1, 1] : [0, 0];
    let motm = null, best = -1;
    m.sides.forEach((side, si) => {
      const club = state.clubs[side.cid];
      side.played.forEach((id) => {
        const p = state.players[id];
        if (!p) return;
        let r = m.pr[id] + res[si] * 0.3 + (Math.random() * 0.8 - 0.4);
        r = clamp(Math.round(r * 10) / 10, 3, 10);
        m.pr[id] = r;
        if (r > best) { best = r; motm = id; }
        p.apps++; p.rsum += r; p.rn++;
        p.fit = Math.round(side.mf[id]);
      });
      m.events.filter((e) => e.side === si && e.type === 'goal').forEach((e) => {
        const p = state.players[e.pid]; if (p) p.goals++;
        if (e.aid) { const a = state.players[e.aid]; if (a) a.assists++; }
      });
      m.events.filter((e) => e.side === si && (e.type === 'yellow' || e.type === 'red')).forEach((e) => {
        const p = state.players[e.pid];
        if (!p) return;
        if (e.type === 'red') p.ban = Math.max(p.ban, e.text.startsWith('Second') ? 1 : 2);
        else { p.yc++; if (p.yc % 5 === 0) p.ban = Math.max(p.ban, 1); }
      });
      side.hurt.forEach((id) => {
        const p = state.players[id]; if (!p) return;
        // UEFA injury study: ~42% out a week or less, ~56% 1-4 weeks, a few long-term. One round = 2 weeks.
        const r = Math.random();
        p.inj = r < 0.45 ? 1 : r < 0.92 ? rnd(1, 2) : rnd(3, 10);
        if (club.id === state.userClub) msg(state, 'Injury: ' + p.name, `${p.name} was hurt against ${state.clubs[m.sides[1 - si].cid].name}. Out for about ${p.inj * 2} weeks.`);
      });
      squadOf(state, club).forEach((p) => {
        const played = side.played.includes(p.id);
        p.morale = clamp(p.morale + res[si] * (played ? 5 : 2) + (played ? 1 : -1), 20, 100);
      });
    });
    fx.motm = motm;
    // gate money
    const H = state.clubs[fx.h];
    const lg = leagueOf(state, H);
    H.money += Math.round(H.rep * 1500 * moneyFactor(lg) * (0.9 + Math.random() * 0.2));
    return m;
  }

  // ---------- Rounds ----------
  function userFixture(state) {
    if (state.seasonOver) return null;
    const club = state.clubs[state.userClub];
    const rd = state.fixtures[club.league][state.round];
    return rd ? rd.find((m) => m.h === club.id || m.a === club.id) : null;
  }

  // Start the user's match for this round (live). Other games are played in finishRound.
  function startUserMatch(state) {
    const fx = userFixture(state);
    if (!fx) return null;
    return createMatch(state, fx, state.clubs[state.userClub].league);
  }

  function finishRound(state, userMatch) {
    const userClub = state.clubs[state.userClub];
    const banned = Object.values(state.players).filter((p) => p.ban > 0 && !userMatch.sides.some((s) => s.played.includes(p.id))).map((p) => p.id);
    if (!userMatch.done) runMatch(state, userMatch);
    applyMatch(state, userMatch);
    const results = {};
    for (const lg of LEAGUES) {
      results[lg.id] = [];
      for (const fx of state.fixtures[lg.id][state.round]) {
        if (fx === userMatch.fx) { results[lg.id].push(fx); continue; }
        const m = runMatch(state, createMatch(state, fx, lg.id));
        applyMatch(state, m);
        results[lg.id].push(fx);
      }
    }
    // user log for analysis
    const si = userMatch.fx.h === userClub.id ? 0 : 1;
    const log = {
      season: state.season, round: state.round + 1, home: si === 0,
      opp: userMatch.sides[1 - si].cid, gf: userMatch.score[si], ga: userMatch.score[1 - si],
      poss: si === 0 ? userMatch.fx.stats.poss : 100 - userMatch.fx.stats.poss,
      xg: +userMatch.xg[si].toFixed(2), xgA: +userMatch.xg[1 - si].toFixed(2), shots: userMatch.shots[si], shotsA: userMatch.shots[1 - si], onT: userMatch.onT[si], onTA: userMatch.onT[1 - si],
      ratings: userMatch.sides[si].played.map((id) => [id, userMatch.pr[id]]),
      events: userMatch.events.filter((e) => ['goal', 'red', 'injury'].includes(e.type)).map((e) => ({ min: e.min, type: e.type, side: e.side === si ? 'us' : 'them', text: e.text })),
      motm: userMatch.fx.motm
    };
    state.userLog.push(log);
    if (state.userLog.length > 80) state.userLog.shift();
    state.lastUser = log;
    const r = log.gf > log.ga ? 'won' : log.gf < log.ga ? 'lost' : 'drew';
    msg(state, `Result: ${r} ${log.gf}-${log.ga}`, `You ${r} ${log.gf}-${log.ga} ${log.home ? 'at home to' : 'away to'} ${state.clubs[log.opp].name}.`);

    weekly(state, banned);
    state.round++;
    const pos = leagueTable(state, userClub.league).findIndex((row) => row.id === userClub.id) + 1;
    state.posHistory.push({ season: state.season, round: state.round, pos });
    if (state.round >= totalRounds(state)) endSeason(state);
    return { userMatch, log, results };
  }

  function quickRound(state) {
    const m = startUserMatch(state);
    if (!m) return null;
    return finishRound(state, runMatch(state, m));
  }

  // Between matches: training, recovery, wages, transfer news
  function weekly(state, banned) {
    const user = state.clubs[state.userClub];
    const tr = TRAINING_FOCUS[state.training.focus];
    const it = INTENSITY[state.training.intensity];
    const gains = [];
    for (const club of state.clubs) {
      const isUser = club.id === user.id;
      for (const p of squadOf(state, club)) {
        if (p.inj > 0) p.inj--;
        const rec = isUser ? (state.training.focus === 'recovery' ? 34 : it.recover) : 22;
        p.fit = Math.min(100, p.fit + rec);
        if (isUser) {
          p.morale = clamp(p.morale + it.morale, 20, 100);
          if (p.inj === 0 && Math.random() < it.injury) {
            p.inj = rnd(1, 3);
            msg(state, 'Training injury: ' + p.name, `${p.name} picked up a knock in training. Out for ${p.inj * 2} weeks. Lower the intensity to cut the risk.`);
          }
          if (p.inj === 0 && tr.rate > 0) {
            const focusAttrs = p.focus ? [p.focus] : tr.attrs;
            const rate = (p.focus ? 0.34 : tr.rate) * it.gain * ageFactor(p.age) * (ovr(p) >= p.pot ? 0.15 : 1);
            p.prog = p.prog || {};
            for (const k of focusAttrs) {
              if (p.pos !== 'GK' && k === 'keeping') continue;
              p.prog[k] = (p.prog[k] || 0) + rate * (0.6 + Math.random() * 0.8);
              if (p.prog[k] >= 1) {
                p.prog[k] -= 1;
                if (p.a[k] < 95) { p.a[k]++; gains.push(`${p.name}: ${ATTR_LABEL[k]} +1`); }
              }
            }
          }
        }
      }
      // wages
      const wages = squadOf(state, club).reduce((s, p) => s + p.wage, 0);
      club.money -= wages;
      if (!isUser && club.money < 0) club.money += Math.round(wages * 0.5); // AI owners top up
    }
    // bans served: only players who were already banned before this round
    (banned || []).forEach((id) => { const p = state.players[id]; if (p && p.ban > 0) p.ban--; });
    if (gains.length) msg(state, 'Training report', 'Players improved this week:\n' + gains.slice(0, 12).join('\n') + (gains.length > 12 ? `\n…and ${gains.length - 12} more.` : ''));
    // offers expire
    state.offers = state.offers.filter((o) => o.expires > state.round);
    // AI bid for one of your players
    if (Math.random() < 0.18 && (!api.windowOpen || api.windowOpen(state))) aiBid(state);
    // AI clubs sign free agents when short
    for (const club of state.clubs) {
      if (club.id === user.id) continue;
      if (club.squad.length < 20 && state.freeAgents.length && Math.random() < 0.3) {
        const best = state.freeAgents.map((id) => state.players[id]).sort((x, y) => ovr(y) - ovr(x))[0];
        if (best) { addToClub(state, best, club); best.wage = wageOf(best); }
      }
    }
  }
  function ageFactor(age) { return age <= 21 ? 1.5 : age <= 24 ? 1.1 : age <= 28 ? 0.7 : age <= 31 ? 0.35 : 0.1; }

  function aiBid(state) {
    const user = state.clubs[state.userClub];
    if (user.squad.length <= MIN_SQUAD) return;
    const p = state.players[pick(user.squad)];
    if (!p || state.offers.some((o) => o.pid === p.id)) return;
    const fee0 = valueOf(p);
    const buyers = state.clubs.filter((c) => c.id !== user.id && c.money > fee0 && c.squad.length < MAX_SQUAD - 2 && c.rep >= ovr(p) - 6);
    if (!buyers.length) return;
    const buyer = pick(buyers);
    const fee = round5k(fee0 * (0.85 + Math.random() * 0.4));
    const o = { id: state.msgId, pid: p.id, cid: buyer.id, fee, expires: state.round + 3 };
    state.offers.push(o);
    msg(state, `Bid for ${p.name}`, `${buyer.name} (${leagueOf(state, buyer).name}) bid €${fee.toLocaleString('en-IE')} for ${p.name}. The bid ends in 2 rounds.`, { offer: o.id });
  }

  // ---------- Season end ----------
  function leagueTable(state, leagueId) {
    const ids = state.clubs.filter((c) => c.league === leagueId).map((c) => c.id);
    const rows = {};
    ids.forEach((id) => { rows[id] = { id, p: 0, w: 0, d: 0, l: 0, gf: 0, ga: 0, pts: 0, form: [] }; });
    for (const rd of state.fixtures[leagueId]) for (const m of rd) {
      if (m.hg == null) continue;
      const h = rows[m.h], a = rows[m.a];
      h.p++; a.p++; h.gf += m.hg; h.ga += m.ag; a.gf += m.ag; a.ga += m.hg;
      if (m.hg > m.ag) { h.w++; a.l++; h.pts += 3; h.form.push('W'); a.form.push('L'); }
      else if (m.hg < m.ag) { a.w++; h.l++; a.pts += 3; h.form.push('L'); a.form.push('W'); }
      else { h.d++; a.d++; h.pts++; a.pts++; h.form.push('D'); a.form.push('D'); }
    }
    return Object.values(rows).sort((x, y) => y.pts - x.pts || (y.gf - y.ga) - (x.gf - x.ga) || y.gf - x.gf || x.id - y.id);
  }

  function endSeason(state) {
    state.seasonOver = true;
    const user = state.clubs[state.userClub];
    const champions = {};
    let userPos = 0, prize = 0;
    for (const lg of LEAGUES) {
      const t = leagueTable(state, lg.id);
      champions[lg.id] = t[0].id;
      t.forEach((row, i) => {
        const c = state.clubs[row.id];
        const money = round5k((t.length - i) * 80000 * moneyFactor(lg));
        c.money += money;
        // reputation drifts with results
        c.rep = clamp(c.rep + (i < 3 ? 1 : i >= t.length - 3 ? -1 : 0), 35, 92);
        if (row.id === user.id) { userPos = i + 1; prize = money; }
      });
    }
    const target = boardTarget(state, user);
    const scorers = Object.values(state.players).filter((p) => p.club != null).sort((x, y) => y.goals - x.goals);
    const topUser = squadOf(state, user).sort((x, y) => y.goals - x.goals)[0];
    state.history.push({ season: state.season, pos: userPos, target, prize, champions, league: user.league,
      topScorer: topUser ? { name: topUser.name, goals: topUser.goals } : null,
      golden: scorers[0] ? { name: scorers[0].name, goals: scorers[0].goals, club: scorers[0].club } : null });
    msg(state, `Season ${state.season} is over`, `You finished ${ordinal(userPos)}. The board wanted ${targetText(target)}. Prize money: €${prize.toLocaleString('en-IE')}.`);
  }
  function ordinal(n) { const s = ['th', 'st', 'nd', 'rd'], v = n % 100; return n + (s[(v - 20) % 10] || s[v] || s[0]); }

  function newSeason(state) {
    const user = state.clubs[state.userClub];
    const retired = [];
    for (const p of Object.values(state.players)) {
      p.age++;
      const isUser = p.club === user.id;
      const o = ovr(p);
      let delta = 0;
      if (p.age <= 23 && p.pot > o) delta = clamp(Math.round((p.pot - o) / (isUser ? 8 : 4)), 0, 6);
      else if (p.age <= 29) delta = rnd(-1, 1);
      else if (p.age <= 32) delta = -rnd(0, 3);
      else delta = -rnd(2, 5);
      if (delta) ATTRS.forEach((k) => { if (k === 'keeping' && p.pos !== 'GK') return; p.a[k] = clamp(p.a[k] + delta + rnd(-1, 1), 5, 95); });
      p.pot = Math.max(p.pot, ovr(p));
      p.apps = 0; p.goals = 0; p.assists = 0; p.rsum = 0; p.rn = 0; p.yc = 0;
      p.fit = 100; p.inj = 0; p.ban = 0;
      p.wage = Math.max(p.wage, Math.round(wageOf(p) * 0.8 / 50) * 50);
      if (p.age >= 36 || (p.age >= 33 && Math.random() < 0.35)) {
        if (isUser) retired.push(p.name);
        deletePlayer(state, p);
      }
    }
    // AI clubs: sell surplus, buy upgrades from weaker clubs
    for (const club of state.clubs) {
      if (club.id === user.id) continue;
      while (club.squad.length > 26) {
        const worst = squadOf(state, club).sort((x, y) => ovr(x) - ovr(y))[0];
        removeFromClub(state, worst); state.freeAgents.push(worst.id);
      }
      if (Math.random() < 0.5) {
        const pos = pick(['DEF', 'MID', 'FWD']);
        const bestHere = Math.max(0, ...squadOf(state, club).filter((p) => p.pos === pos).map(ovr));
        const target = Object.values(state.players).filter((p) => p.club != null && p.club !== user.id && p.pos === pos && state.clubs[p.club].rep < club.rep - 5 && ovr(p) > bestHere - 3 && valueOf(p) * 1.3 < club.money)
          .sort((x, y) => ovr(y) - ovr(x))[0];
        if (target) {
          const seller = state.clubs[target.club];
          const fee = round5k(valueOf(target) * 1.3);
          club.money -= fee; seller.money += fee;
          removeFromClub(state, target); addToClub(state, target, club); target.wage = wageOf(target);
          fillSquad(state, seller, true);
        }
      }
    }
    for (const club of state.clubs) {
      fillSquad(state, club, true);
      // one extra youth for every club
      const lg = leagueOf(state, club);
      const y = makePlayer(state, pick(['DEF', 'MID', 'FWD']), club.rep - 18 + rnd(-4, 4), rnd(16, 17), lg.names);
      y.pot = clamp(club.rep + rnd(-8, 20), ovr(y), 95); y.wage = wageOf(y);
      if (club.squad.length < MAX_SQUAD) addToClub(state, y, club); else deletePlayer(state, y);
    }
    // free agents
    state.freeAgents = state.freeAgents.filter((id) => state.players[id]);
    state.freeAgents.slice().forEach((id) => { if (state.players[id].age >= 33) deletePlayer(state, state.players[id]); });
    while (state.freeAgents.length < 30) {
      const p = makePlayer(state, pick(['GK', 'DEF', 'DEF', 'MID', 'MID', 'FWD']), rnd(40, 64), null, pick(Object.keys(NAMES)));
      state.freeAgents.push(p.id);
    }
    state.season++;
    state.round = 0;
    state.seasonOver = false;
    state.offers = [];
    state.posHistory = [];
    for (const lg of LEAGUES) state.fixtures[lg.id] = makeFixtures(state.clubs.filter((c) => c.league === lg.id).map((c) => c.id));
    autoPick(state);
    const youth = squadOf(state, user).filter((p) => p.age <= 17 && p.apps === 0).map((p) => `${p.name} (${p.pos}, ${p.age})`);
    msg(state, `Season ${state.season} begins`, `New fixtures are out. The board expects ${targetText(boardTarget(state, user))}.` +
      (retired.length ? `\nRetired: ${retired.join(', ')}.` : '') + (youth.length ? `\nYouth players joined: ${youth.join(', ')}.` : ''));
  }

  // ---------- Transfers ----------
  function isKeyPlayer(state, p) {
    if (p.club == null) return false;
    const club = state.clubs[p.club];
    return squadOf(state, club).sort((x, y) => ovr(y) - ovr(x)).slice(0, 4).some((x) => x.id === p.id);
  }
  function askingPrice(state, p) {
    if (p.club == null) return 0;
    return round5k(valueOf(p) * (isKeyPlayer(state, p) ? 1.8 : 1.3));
  }
  function wantsToJoin(state, p) {
    const user = state.clubs[state.userClub];
    if (p.club == null) return true;
    return state.clubs[p.club].rep - user.rep <= 12;
  }
  // returns {ok, text}
  function bid(state, pid, fee) {
    const p = state.players[pid];
    const user = state.clubs[state.userClub];
    if (!p || p.club === user.id) return { ok: false, text: 'You cannot buy this player.' };
    if (user.squad.length >= MAX_SQUAD) return { ok: false, text: `Your squad is full (${MAX_SQUAD}). Sell or release someone first.` };
    if (fee > user.money) return { ok: false, text: 'You do not have enough money for that bid.' };
    if (p.club != null && api.windowOpen && !api.windowOpen(state)) return { ok: false, text: 'The transfer window is closed. You can only sign free agents.' };
    if (!wantsToJoin(state, p)) return { ok: false, text: `${p.name} does not want to join a smaller club.` };
    const ask = askingPrice(state, p);
    if (fee < ask) {
      const hint = fee >= ask * 0.85 ? 'Close. ' : '';
      return { ok: false, text: `${hint}${state.clubs[p.club].name} reject the bid. They want at least €${ask.toLocaleString('en-IE')}.`, ask };
    }
    if (p.club != null) {
      const seller = state.clubs[p.club];
      seller.money += fee;
      removeFromClub(state, p);
      if (seller.squad.length < MIN_SQUAD + 2) fillSquad(state, seller, true);
    }
    user.money -= fee;
    addToClub(state, p, user);
    p.wage = wageOf(p);
    p.morale = 85;
    p.focus = null;
    state.shortlist = state.shortlist.filter((id) => id !== p.id);
    msg(state, 'Signed: ' + p.name, `${p.name} (${p.pos}, ${p.age}) joins for €${fee.toLocaleString('en-IE')}. Wage: €${p.wage.toLocaleString('en-IE')} a week.`);
    return { ok: true, text: `${p.name} has signed!` };
  }
  function findBuyer(state, pid) {
    const p = state.players[pid];
    const user = state.clubs[state.userClub];
    if (!p || p.club !== user.id) return null;
    if (api.windowOpen && !api.windowOpen(state)) return { error: 'The transfer window is closed. Clubs can bid in August and January.' };
    if (user.squad.length <= MIN_SQUAD) return { error: `You need at least ${MIN_SQUAD} players.` };
    const v = valueOf(p);
    const buyers = state.clubs.filter((c) => c.id !== user.id && c.money >= v * 0.8 && c.squad.length < MAX_SQUAD - 1);
    if (!buyers.length) return { error: 'No club can afford him right now.' };
    const buyer = weighted(buyers, (c) => 100 - Math.abs(c.rep - ovr(p)));
    return { cid: buyer.id, fee: round5k(v * (0.8 + Math.random() * 0.35)) };
  }
  function sell(state, pid, cid, fee) {
    const p = state.players[pid];
    const user = state.clubs[state.userClub];
    const buyer = state.clubs[cid];
    if (!p || p.club !== user.id || !buyer) return false;
    if (user.squad.length <= MIN_SQUAD) return false;
    removeFromClub(state, p);
    addToClub(state, p, buyer);
    buyer.money -= fee;
    user.money += fee;
    p.wage = wageOf(p);
    state.offers = state.offers.filter((o) => o.pid !== pid);
    msg(state, 'Sold: ' + p.name, `${p.name} joins ${buyer.name} for €${fee.toLocaleString('en-IE')}.`);
    return true;
  }
  function acceptOffer(state, offerId) {
    const o = state.offers.find((x) => x.id === offerId);
    if (!o) return { ok: false, text: 'This bid has ended.' };
    const buyer = state.clubs[o.cid];
    if (buyer.money < o.fee) return { ok: false, text: `${buyer.name} can no longer afford it.` };
    const ok = sell(state, o.pid, o.cid, o.fee);
    return ok ? { ok: true, text: 'Deal done.' } : { ok: false, text: `You need at least ${MIN_SQUAD} players.` };
  }
  function rejectOffer(state, offerId) { state.offers = state.offers.filter((o) => o.id !== offerId); }
  function release(state, pid) {
    const p = state.players[pid];
    const user = state.clubs[state.userClub];
    if (!p || p.club !== user.id || user.squad.length <= MIN_SQUAD) return false;
    const payoff = p.wage * 4;
    user.money -= payoff;
    removeFromClub(state, p);
    state.freeAgents.push(p.id);
    msg(state, 'Released: ' + p.name, `${p.name} has left the club. Pay-off: €${payoff.toLocaleString('en-IE')}.`);
    return true;
  }

  const api = {
    LEAGUES, POSITIONS, ATTRS, ATTR_LABEL, FORMATIONS, MENTALITY, TRAINING_FOCUS, INTENSITY, BENCH, SQUAD_SHAPE, MIN_SQUAD, MAX_SQUAD,
    msg, rnd, pick, clamp, weighted, round5k, makePlayer, addToClub, removeFromClub, fillSquad, makeFixtures, teamRatings,
    newGame, ovr, valueOf, wageOf, avgRating, squadOf, canPlay, startMoney, boardTarget, targetText, ordinal,
    topUp, pickBench, autoPick, xiCounts, clubProfile, leagueOf: (s, c) => leagueOf(s, c),
    userFixture, startUserMatch, stepMatch, runMatch, makeSub, setMentality, setFormation, setShout, SHOUTS, finishRound, quickRound,
    leagueTable, totalRounds, newSeason,
    askingPrice, isKeyPlayer, wantsToJoin, bid, findBuyer, sell, acceptOffer, rejectOffer, release
  };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  else root.Engine = api;
})(typeof window !== 'undefined' ? window : globalThis);
