// Task 6: faces, kits, crests and chat talks across the app
module.exports = async function (b, t, newCareer) {
  const page = await b.newPage({ viewport: { width: 1280, height: 900 } });
  const errs = []; page.on('pageerror', (e) => errs.push(e.message));
  await newCareer(page);
  const ok = (c, m) => { if (!c) throw new Error(m); };
  await t('crests are SVG, no text badges', async () => {
    ok(await page.$('.crest svg'), 'no svg crest');
    ok(!(await page.$('span.crest:not(:has(svg))')), 'text crest left');
  });
  await t('player profile shows a face and personality', async () => {
    await page.click('[data-act="view"][data-v="squad"]');
    await page.click('[data-act="player"]');
    ok(await page.$('.modal .face svg'), 'no face');
    ok(/Personality/.test(await page.textContent('.modal')), 'no personality');
    await page.click('[data-act="close"]');
  });
  await t('tactics pitch shows kit shirts', async () => {
    await page.click('[data-act="view"][data-v="tactics"]');
    ok((await page.$$('.slot .shirt svg')).length >= 11, 'no kit shirts');
  });
  await t('inbox talk renders chat bubbles with a face', async () => {
    const id = await page.evaluate(() => {
      const S = window.__gaffer(); const p = S.clubs[S.userClub].squad[5];
      const m = { id: 99999, title: 'Unhappy: test', body: 'He wants a word.', round: S.round, season: S.season, read: false, scenario: 'unhappy', pid: p, choices: [['promise', 'Promise more games'], ['ignore', 'Tell him to wait']] };
      S.inbox.unshift(m); return m.id;
    });
    await page.click('[data-act="view"][data-v="inbox"]');
    await page.click(`.msg[data-id="${id}"]`);
    await page.click('[data-act="choice"]');
    ok(await page.$('.bubble.you'), 'no you bubble');
    ok(await page.$('.bubble.him .face svg'), 'no face bubble');
  });
  await t('club screen shows a stadium card', async () => {
    await page.click('[data-act="view"][data-v="club"]');
    const txt = await page.textContent('.stadium');
    ok(/Capacity/.test(txt), 'no capacity');
  });
  await t('analysis shows season story and squad planner; market has contract hunter', async () => {
    await page.click('[data-act="view"][data-v="analysis"]');
    ok(await page.$('.story'), 'no story'); ok(await page.$('.planner'), 'no planner');
    await page.click('[data-act="view"][data-v="transfers"]');
    await page.check('[data-mk="exp"]');
    await page.waitForTimeout(200);
    ok(await page.evaluate(() => [...document.querySelectorAll('[data-mk="exp"]')].length === 1), 'no hunter');
    ok(await page.$('.nav[aria-label]'), 'no aria labels');
  });
  await t('press modal names the journalist', async () => {
    await page.click('.continue');
    await page.waitForSelector('.press-q', { timeout: 5000 });
    ok(await page.$('.journo b'), 'no journalist');
    ok(!errs.length, errs.join('; '));
  });
};
