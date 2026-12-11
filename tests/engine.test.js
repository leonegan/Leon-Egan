const test = require('node:test');
const assert = require('node:assert');
const E = require('../js/world.js');

function run(seasons) {
  const t = { matches: 0, goals: 0, home: 0, cards: 0, inj: 0 };
  let s = E.newGame('Test', 'ENG', 0);
  for (let k = 0; k < seasons; k++) {
    while (!s.seasonOver) {
      const m = E.startUserMatch(s);
      E.runMatch(s, m);
      const out = E.finishRound(s, m);
      if (s.sacked) E.takeJob(s, E.jobOffers(s)[0].id);
      // count only the user match events in detail; all fixtures for goals/home
      t.cards += m.events.filter((e) => e.type === 'yellow' || e.type === 'red').length;
      t.inj += m.events.filter((e) => e.type === 'injury').length;
      t.userMatches = (t.userMatches || 0) + 1;
      for (const lg in out.results) for (const f of out.results[lg]) {
        t.matches++; t.goals += f.hg + f.ag; if (f.hg > f.ag) t.home++;
      }
    }
    E.newSeason(s);
  }
  return { t, s };
}

const { t, s } = run(3);

test('goals per match between 2.6 and 3.1', () => {
  const g = t.goals / t.matches;
  assert.ok(g >= 2.6 && g <= 3.1, 'goals/match ' + g.toFixed(2));
});
test('home win rate between 40% and 50%', () => {
  const h = t.home / t.matches;
  assert.ok(h >= 0.40 && h <= 0.50, 'home ' + (h * 100).toFixed(1));
});
test('cards per match between 3 and 5', () => {
  const c = t.cards / t.userMatches;
  assert.ok(c >= 3 && c <= 5, 'cards ' + c.toFixed(2));
});
test('injuries per match between 0.6 and 1.2', () => {
  const i = t.inj / t.userMatches;
  assert.ok(i >= 0.6 && i <= 1.2, 'injuries ' + i.toFixed(2));
});
test('no NaN in player attributes', () => {
  const bad = Object.values(s.players).filter((p) => Object.values(p.a).some((v) => Number.isNaN(v)) || Number.isNaN(p.fit));
  assert.strictEqual(bad.length, 0);
});
