const test = require('node:test');
const assert = require('node:assert');
const E = require('../js/insights.js');

function game() { return E.newGame('T', 'ENG', 0); }

test('contract hunter lists only other clubs\' players with 1 year or less left, best first', () => {
  const s = game();
  const list = E.expiringContracts(s, {});
  assert.ok(list.length > 0);
  assert.ok(list.every((p) => p.club !== s.userClub && p.contract <= 1));
  for (let i = 1; i < list.length; i++) assert.ok(E.ovr(list[i - 1]) >= E.ovr(list[i]));
  const gks = E.expiringContracts(s, { pos: 'GK' });
  assert.ok(gks.every((p) => p.pos === 'GK'));
});

test('squad planner flags a thin position and an expiring starter', () => {
  const s = game();
  const c = s.clubs[s.userClub];
  const gks = c.squad.filter((id) => s.players[id].pos === 'GK');
  gks.slice(1).forEach((id) => { c.squad = c.squad.filter((x) => x !== id); });
  const anyMid = c.squad.find((id) => s.players[id].pos === 'MID');
  s.players[anyMid].contract = 1;
  const needs = E.squadNeeds(s);
  assert.ok(needs.some((n) => n.pos === 'GK' && n.kind === 'thin'));
  assert.ok(needs.some((n) => n.pid === anyMid && n.kind === 'contract'));
});

test('season story is empty-safe and finds the biggest win', () => {
  const s = game();
  assert.deepStrictEqual(E.seasonStory(s).lines, []);
  s.userLog = [
    { season: s.season, round: 1, opp: 1, gf: 1, ga: 0, ratings: [], events: [] },
    { season: s.season, round: 2, opp: 2, gf: 4, ga: 0, ratings: [], events: [] },
    { season: s.season, round: 3, opp: 3, gf: 0, ga: 2, ratings: [], events: [] }
  ];
  const st = E.seasonStory(s);
  assert.strictEqual(st.biggestWin.gf, 4);
  assert.strictEqual(st.record, '2W 0D 1L');
  assert.ok(st.lines.length >= 2);
});
