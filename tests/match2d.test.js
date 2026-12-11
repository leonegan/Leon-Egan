const test = require('node:test');
const assert = require('node:assert');
const E = require('../js/talk.js');
const M2D = require('../js/match2d.js');

test('shape gives 11 spots inside the pitch for both sides', () => {
  for (const f of Object.keys(E.FORMATIONS)) for (const side of [0, 1]) {
    const s = M2D.shape(f, side, 50, 'balanced');
    assert.strictEqual(s.length, 11, f);
    assert.ok(s.every((p) => p.x >= 0 && p.x <= 100 && p.y >= 0 && p.y <= 100), f);
  }
});

test('attacking mentality plays a higher defensive line than defensive', () => {
  const avgDef = (m) => { const d = M2D.shape('4-4-2', 0, 50, m).filter((p) => p.pos === 'DEF'); return d.reduce((s, p) => s + p.x, 0) / d.length; };
  assert.ok(avgDef('attacking') > avgDef('defensive'));
});

test('side 1 is the mirror of side 0', () => {
  const a = M2D.shape('4-3-3', 0, 50, 'balanced'), b = M2D.shape('4-3-3', 1, 50, 'balanced');
  a.forEach((p, i) => assert.ok(Math.abs(b[i].x - (100 - p.x)) < 1e-9));
});

function liveMatch() {
  const s = E.newGame('M', 'IRL', 0);
  const m = E.startUserMatch(s);
  const view = M2D.create(null, s, m, { headless: true });
  return { s, m, view };
}

test('red card removes the sprite; sub swaps the sprite', () => {
  const { s, m, view } = liveMatch();
  view.sync();
  assert.strictEqual(view.spriteCount(0), 11);
  const off = m.sides[0].xi.find((id) => s.players[id].pos !== 'GK');
  m.sides[0].xi = m.sides[0].xi.filter((id) => id !== off);
  view.sync();
  assert.strictEqual(view.spriteCount(0), 10);
  assert.strictEqual(view.has(off), false);
  const out = m.sides[1].xi.find((id) => s.players[id].pos !== 'GK');
  const inn = m.sides[1].bench[0];
  E.makeSub(s, m, 1, out, inn);
  view.sync();
  assert.strictEqual(view.has(inn), true);
  assert.strictEqual(view.has(out), false);
});

test('key highlights skip quiet minutes faster than full', () => {
  const { view } = liveMatch();
  view.setMode('key');
  const quietKey = view.minuteDelay([], 2);
  view.setMode('full');
  const quietFull = view.minuteDelay([], 2);
  assert.ok(quietKey < quietFull);
  view.setMode('key');
  assert.ok(view.minuteDelay([{ type: 'goal' }], 2) > quietKey);
});

test('pressing shout tires players faster than normal', () => {
  const s = E.newGame('S', 'IRL', 0);
  const m = E.startUserMatch(s);
  E.setShout(m, 0, 'press');
  assert.strictEqual(m.sides[0].shout, 'press');
  E.setShout(m, 1, 'nonsense');
  assert.ok(!m.sides[1].shout);
  const start = {}; m.sides[0].xi.forEach((id) => { start[id] = m.sides[0].mf[id]; });
  for (let i = 0; i < 20; i++) E.stepMatch(s, m);
  const kept = m.sides[0].xi.filter((id) => start[id] != null);
  kept.forEach((id) => {
    const base = 20 * (0.2 + 0.25 * (1 - s.players[id].a.stamina / 100));
    assert.ok(start[id] - m.sides[0].mf[id] > base + 1, s.players[id].name);
  });
});
