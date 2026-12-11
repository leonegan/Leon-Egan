// Gaffer: manager tools. Contract hunter, squad planner, season story.
(function (root) {
  const E = root.Engine || require('./talk.js');
  const ovr = (p) => E.ovr(p);

  // Players at other clubs whose deals end within a year (pre-contract targets).
  function expiringContracts(state, opts) {
    opts = opts || {};
    return Object.values(state.players)
      .filter((p) => p.club != null && p.club !== state.userClub && p.contract <= 1)
      .filter((p) => !opts.pos || p.pos === opts.pos)
      .filter((p) => !opts.maxAge || p.age <= opts.maxAge)
      .sort((a, b) => ovr(b) - ovr(a))
      .slice(0, opts.limit || 40);
  }

  // Gaps in the user's squad: thin positions, ageing players, expiring deals.
  function squadNeeds(state) {
    const c = state.clubs[state.userClub];
    const squad = c.squad.map((id) => state.players[id]);
    const out = [];
    for (const pos of E.POSITIONS) {
      const ps = squad.filter((p) => p.pos === pos);
      const want = E.SQUAD_SHAPE[pos];
      if (ps.length < want) out.push({ kind: 'thin', pos, text: `Only ${ps.length} ${pos} (want ${want}).` });
      const old = ps.filter((p) => p.age >= 32);
      if (old.length && old.length >= ps.length / 2) out.push({ kind: 'ageing', pos, text: `${old.length} of your ${pos} are 32 or older.` });
    }
    squad.filter((p) => p.contract <= 1).sort((a, b) => ovr(b) - ovr(a)).forEach((p) => {
      out.push({ kind: 'contract', pos: p.pos, pid: p.id, text: `${p.name}'s contract ends this season.` });
    });
    return out;
  }

  // A short story of the current season from the match log.
  function seasonStory(state) {
    const log = (state.userLog || []).filter((l) => l.season === state.season);
    if (!log.length) return { lines: [], record: '0W 0D 0L' };
    const w = log.filter((l) => l.gf > l.ga).length, d = log.filter((l) => l.gf === l.ga).length, l = log.length - w - d;
    const record = `${w}W ${d}D ${l}L`;
    const wins = log.filter((x) => x.gf > x.ga).sort((a, b) => (b.gf - b.ga) - (a.gf - a.ga) || b.gf - a.gf);
    const losses = log.filter((x) => x.gf < x.ga).sort((a, b) => (b.ga - b.gf) - (a.ga - a.gf));
    let run = 0, best = 0;
    log.forEach((x) => { run = x.gf >= x.ga ? run + 1 : 0; best = Math.max(best, run); });
    const name = (id) => (state.clubs[id] ? state.clubs[id].name : 'them');
    const lines = [`Record so far: ${record} from ${log.length} games.`];
    if (wins[0]) lines.push(`Best day: ${wins[0].gf}-${wins[0].ga} against ${name(wins[0].opp)}.`);
    if (losses[0]) lines.push(`Worst day: ${losses[0].gf}-${losses[0].ga} against ${name(losses[0].opp)}.`);
    if (best >= 3) lines.push(`Longest unbeaten run: ${best} games.`);
    const scorers = {};
    log.forEach((x) => (x.events || []).forEach((e) => { if (e.type === 'goal' && e.side === 'us') { const m = /^(.*?) (scores|finds|fires|heads|slots|curls|taps|smashes)/i.exec(e.text || ''); if (m) scorers[m[1]] = (scorers[m[1]] || 0) + 1; } }));
    const top = Object.entries(scorers).sort((a, b) => b[1] - a[1])[0];
    if (top) lines.push(`Main man: ${top[0]} with ${top[1]} goal${top[1] > 1 ? 's' : ''}.`);
    return { lines, record, biggestWin: wins[0] || null, worstLoss: losses[0] || null, unbeaten: best };
  }

  Object.assign(E, { expiringContracts, squadNeeds, seasonStory });
  if (typeof module !== 'undefined' && module.exports) module.exports = E;
})(typeof window !== 'undefined' ? window : globalThis);
