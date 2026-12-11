const test = require('node:test');
const assert = require('node:assert');
const E = require('../js/people.js');

function oldSave() {
  const s = E.newGame('Old', 'IRL', 0);
  Object.values(s.players).forEach((p) => { delete p.traits; delete p.look; });
  s.clubs.forEach((c) => { delete c.kit; delete c.crest; });
  return s;
}

test('ensurePeople adds traits and looks to an old save, and is stable', () => {
  const s = oldSave();
  E.ensurePeople(s);
  const ps = Object.values(s.players);
  assert.ok(ps.every((p) => p.traits && p.look));
  assert.ok(ps.every((p) => ['ambition', 'loyalty', 'temper', 'pro', 'pressure'].every((k) => p.traits[k] >= 1 && p.traits[k] <= 20)));
  assert.ok(s.clubs.every((c) => c.kit && c.kit.home && c.kit.away && c.kit.third && c.crest));
  const before = JSON.stringify(s);
  E.ensurePeople(s);
  assert.strictEqual(JSON.stringify(s), before);
});

test('looks are seeded by id (same id, same look)', () => {
  const a = E.makeLook(42), b = E.makeLook(42), c = E.makeLook(43);
  assert.deepStrictEqual(a, b);
  assert.notDeepStrictEqual(a, c);
});

test('faceSVG returns svg with skin colour and differs between players', () => {
  const s = E.newGame('F', 'IRL', 0);
  const [p, q] = Object.values(s.players);
  const f = E.faceSVG(p);
  assert.ok(f.startsWith('<svg'));
  assert.ok(f.includes(p.look.skin));
  assert.notStrictEqual(f, E.faceSVG(q));
});

test('mood thresholds', () => {
  assert.strictEqual(E.mood({ morale: 75 }), 'happy');
  assert.strictEqual(E.mood({ morale: 55 }), 'neutral');
  assert.strictEqual(E.mood({ morale: 40 }), 'worried');
  assert.strictEqual(E.mood({ morale: 39 }), 'angry');
});

test('personality gives a label', () => {
  assert.strictEqual(E.personality({ traits: { ambition: 10, loyalty: 10, temper: 18, pro: 8, pressure: 10 } }), 'Volatile');
  assert.strictEqual(E.personality({ traits: { ambition: 10, loyalty: 10, temper: 5, pro: 19, pressure: 12 } }), 'Model professional');
});

test('kitSVG renders every pattern; crestSVG renders every shape', () => {
  for (const pattern of ['plain', 'stripes', 'hoops', 'sash', 'halves', 'pinstripe']) {
    const svg = E.kitSVG({ pattern, c1: '#123456', c2: '#ffffff' });
    assert.ok(svg.startsWith('<svg') && svg.includes('#123456'), pattern);
  }
  for (const shape of ['shield', 'round', 'classic']) {
    const svg = E.crestSVG({ short: 'ABC', colour: '#aa0000', crest: { shape, pattern: 'stripes', c2: '#ffffff' } });
    assert.ok(svg.startsWith('<svg') && svg.includes('ABC'), shape);
  }
});

test('clash detects similar kit colours', () => {
  assert.strictEqual(E.clash({ c1: '#ff0000' }, { c1: '#ee0505' }), true);
  assert.strictEqual(E.clash({ c1: '#ff0000' }, { c1: '#0000ff' }), false);
});
