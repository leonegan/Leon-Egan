// Browser tests: node tests/ui.e2e.js
const { chromium, devices } = require('playwright');
const assert = require('node:assert');
const URL = 'file://' + require('path').resolve(__dirname, '../index.html');
const results = [];
async function t(name, fn) { try { await fn(); results.push('ok - ' + name); } catch (e) { results.push('not ok - ' + name + ': ' + e.message.split('\n')[0]); } }

async function newCareer(page) {
  await page.goto(URL);
  await page.evaluate(() => localStorage.clear());
  await page.goto(URL);
  await page.fill('#mgr', 'Tester');
  await page.click('[data-act="newgame"][data-i="3"]');
  await page.waitForSelector('.topbar');
}

(async () => {
  const b = await chromium.launch();
  const errs = [];
  const page = await b.newPage({ viewport: { width: 1280, height: 860 } });
  page.on('pageerror', (e) => errs.push(e.message));
  await newCareer(page);

  await t('nav click swaps the view in under 300 ms', async () => {
    const t0 = Date.now();
    await page.click('[data-act="view"][data-v="squad"]');
    await page.waitForFunction(() => document.querySelector('.crumbs h1').textContent === 'Squad');
    assert.ok(Date.now() - t0 < 300, 'took ' + (Date.now() - t0));
    assert.ok(await page.$('.content.enter'), 'view enter animation class');
  });

  await t('nav uses SVG icons, not emoji', async () => {
    assert.strictEqual(await page.$$eval('.nav .ic svg', (x) => x.length), 11);
  });

  await t('Continue shows processing, then the press conference', async () => {
    await page.click('.continue');
    await page.waitForSelector('.processing', { timeout: 500 });
    await page.waitForSelector('.press-q', { timeout: 4000 });
    await page.click('[data-act="close"]');
  });

  await t('changing the team shows Undo, and Undo restores it', async () => {
    await page.click('[data-act="view"][data-v="tactics"]');
    const before = await page.evaluate(() => JSON.stringify(window.__gaffer().tactics));
    await page.click('[data-act="cycle"] >> nth=0');
    await page.waitForSelector('#toast [data-act="undo"]');
    await page.click('#toast [data-act="undo"]');
    const after = await page.evaluate(() => JSON.stringify(window.__gaffer().tactics));
    assert.strictEqual(after, before);
  });

  await t('bank number counts up (has data-count)', async () => {
    assert.ok(await page.$('.tb-info [data-count]'));
  });

  await t('reduced motion: no running animations after navigation', async () => {
    const ctx = await b.newContext({ reducedMotion: 'reduce', viewport: { width: 1280, height: 860 } });
    const p2 = await ctx.newPage();
    await newCareer(p2);
    await p2.click('[data-act="view"][data-v="squad"]');
    const n = await p2.evaluate(() => document.getAnimations().filter((a) => a.playState === 'running').length);
    assert.strictEqual(n, 0);
    await ctx.close();
  });

  await t('no page errors', async () => { assert.deepStrictEqual(errs, []); });

  if (process.env.E2E_MATCH !== '0' && require('fs').existsSync(require('path').resolve(__dirname, 'match.e2e.part.js'))) {
    await require('./match.e2e.part.js')(b, t, newCareer, devices);
  }
  if (require('fs').existsSync(require('path').resolve(__dirname, 'screens.e2e.part.js'))) {
    await require('./screens.e2e.part.js')(b, t, newCareer);
  }
  await b.close();
  console.log(results.join('\n'));
  const fails = results.filter((r) => r.startsWith('not ok')).length;
  console.log(`# pass ${results.length - fails}\n# fail ${fails}`);
  process.exit(fails ? 1 : 0);
})();
