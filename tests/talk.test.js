const test = require('node:test');
const assert = require('node:assert');
const E = require('../js/talk.js');

const calm = { id: 1, name: 'Calm Player', morale: 60, age: 26, traits: { ambition: 10, loyalty: 12, temper: 3, pro: 18, pressure: 12 } };
const hot = { id: 2, name: 'Hot Head', morale: 60, age: 26, traits: { ambition: 10, loyalty: 12, temper: 19, pro: 6, pressure: 12 } };
const bucket = (d) => (d > 0 ? 'pos' : d < 0 ? 'neg' : 'zero');

test('same player, situation and choice gives the same tone and line', () => {
  const a = E.talk(calm, 'unhappy', 'earn', {});
  const b = E.talk(calm, 'unhappy', 'earn', {});
  assert.strictEqual(bucket(a.delta), bucket(b.delta));
  assert.strictEqual(a.line, b.line);
});

test('hot-head reacts worse to criticism than a calm professional', () => {
  assert.ok(E.talk(hot, 'criticise', 'criticise', {}).delta < E.talk(calm, 'criticise', 'criticise', {}).delta);
});

test('every situation and choice returns a line and body language', () => {
  const cases = { unhappy: ['promise', 'earn', 'list'], contract: ['accept', 'refuse'], rumour: ['keep', 'open'], discipline: ['fine', 'warn', 'ignore'], praise: ['praise'], criticise: ['criticise'], teamtalk: ['encourage', 'demand', 'calm'] };
  for (const [sit, chs] of Object.entries(cases)) for (const ch of chs) for (const p of [calm, hot]) {
    const r = E.talk(p, sit, ch, { diff: -1 });
    assert.ok(r.line && r.body, sit + '/' + ch);
    assert.ok(!/undefined|NaN/.test(r.line + r.body), sit + '/' + ch);
    assert.strictEqual(typeof r.delta, 'number');
  }
});

test('line bank has at least 120 distinct lines', () => {
  assert.ok(E.lineCount() >= 120, 'lines ' + E.lineCount());
});

test('journalist is stable within a season and assistant gives advice', () => {
  const s = E.newGame('J', 'IRL', 0);
  const j1 = E.journalist(s, 0), j2 = E.journalist(s, 0);
  assert.deepStrictEqual(j1, j2);
  assert.ok(j1.name && j1.outlet);
  for (const when of ['prematch', 'halftime', 'injury', 'fulltime']) assert.ok(E.assistant(s, when, { diff: 0, opp: 'Rivals' }).length > 10);
});

test('leaders returns three players from the club', () => {
  const s = E.newGame('L', 'IRL', 0);
  const c = s.clubs[s.userClub];
  const l = E.leaders(s, c);
  assert.strictEqual(l.length, 3);
  assert.ok(l.every((id) => c.squad.includes(id)));
});

test('responding to a player talk stores a conversation', () => {
  const s = E.newGame('R', 'IRL', 0);
  const p = s.players[s.clubs[s.userClub].squad[0]];
  E.msg(s, 'Talk', 'body', { scenario: 'unhappy', choices: [['promise', 'Promise']], done: false, pid: p.id });
  const m = s.inbox[0];
  E.respond(s, m.id, 'promise');
  assert.ok(Array.isArray(m.convo) && m.convo.length >= 2);
  assert.ok(['happy', 'neutral', 'worried', 'angry'].includes(m.face));
});

test('an unhappy leader drags down friends (same nationality) each round', () => {
  const s = E.newGame('D', 'IRL', 0);
  const c = s.clubs[s.userClub];
  const lid = E.leaders(s, c)[0];
  const L = s.players[lid];
  const friend = E.squadOf(s, c).find((p) => p.id !== lid && !E.leaders(s, c).includes(p.id));
  friend.nat = L.nat;
  E.squadOf(s, c).forEach((p) => { p.morale = 60; });
  L.morale = 30;
  E.dressingRoom(s);
  assert.strictEqual(friend.morale, 57);
});
