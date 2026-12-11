// Task 5: 2D match canvas on a phone
module.exports = async function (b, t, newCareer, devices) {
  await t('match canvas runs smoothly on iPhone 13 without sideways scroll', async () => {
    const ctx = await b.newContext({ ...devices['iPhone 13'] });
    const page = await ctx.newPage();
    const errs = []; page.on('pageerror', (e) => errs.push(e.message));
    await newCareer(page);
    await page.click('.continue');
    await page.waitForSelector('.press-q', { timeout: 6000 });
    for (let i = 0; i < 8 && !(await page.$('[data-act="live"]')); i++) {
      const a = await page.$('[data-act="press"]');
      if (a) await a.click(); else await page.waitForTimeout(250);
    }
    await page.click('[data-act="live"]', { timeout: 6000 });
    await page.waitForSelector('#lm-canvas', { timeout: 5000 });
    const f0 = await page.evaluate(() => window.__m2d.frames);
    await page.waitForTimeout(3000);
    const f1 = await page.evaluate(() => window.__m2d.frames);
    const sw = await page.evaluate(() => [document.documentElement.scrollWidth, window.innerWidth]);
    await ctx.close();
    if (f1 - f0 < 120) throw new Error('frames ' + (f1 - f0));
    if (sw[0] > sw[1]) throw new Error('scroll ' + sw);
    if (errs.length) throw new Error(errs.join('; '));
  });
};
