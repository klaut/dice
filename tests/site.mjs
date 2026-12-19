// Run against a local docs server or the published Dice page. See BUILD.md.
import assert from 'node:assert/strict';
const {chromium} = await import(process.env.PLAYWRIGHT_CORE || 'playwright');
const browser = await chromium.launch({executablePath: process.env.CHROME, args: ['--mute-audio']});
try {
  const page = await browser.newPage({viewport: {width:390, height:860}});
  const errors = [];
  page.on('pageerror', error => errors.push(error.message));
  page.on('response', r => { if (r.status() >= 400) errors.push(r.url()); });
  page.setDefaultTimeout(12000);
  const url = new URL(process.argv[2] || 'http://127.0.0.1:8000/');
  url.hash = '';
  await page.goto(url.href);
  const canvas = page.locator('canvas.motion');
  const tabs = page.locator('.t-keys button');
  const seek = value => page.locator('.wave input').evaluate((el, value) => {
    el.value = value;
    el.dispatchEvent(new Event('input'));
  }, value);
  const snapshot = () => canvas.evaluate(c => c.toDataURL());
  const screen = async i => {
    await tabs.nth(i).click();
    await page.locator('#controls img').evaluate(img => img.decode());
    if (i === 1) {
      await page.waitForFunction(() => document.querySelector('canvas.motion')
        .getContext('2d').getImageData(240,75,1,1).data[3] === 255);
    }
  };
  await page.locator('.view-head').waitFor();
  const views = page.locator('.views button');
  assert.deepEqual(await views.allTextContents(), ['Controls', 'Piano roll']);
  assert.equal(await page.getAttribute('button[aria-controls=controls]', 'aria-pressed'), 'true');
  assert.equal(await tabs.first().getAttribute('aria-pressed'), 'true');
  assert(await page.locator('#parts').isHidden());
  await views.first().focus();
  await page.keyboard.press('Tab');
  assert(await views.last().evaluate(el => el === document.activeElement));
  await page.keyboard.press('Enter');
  assert(await page.locator('#parts').isVisible());
  await page.keyboard.press('Shift+Tab');
  await page.keyboard.press('Space');
  await canvas.waitFor();
  for (let i = 0; i < 4; i++) {
    await page.selectOption('.pick select', {index:i});
    const title = await page.innerText('.pick option:checked');
    assert.deepEqual(await views.allTextContents(), ['Controls', i === 1 ? 'Drum grid' : 'Piano roll']);
    assert.equal(await tabs.nth(2).getAttribute('aria-label'), i === 1 ? 'T3 Expression' : 'T3 Melody');
    for (let view = 0; view < 4; view++) {
      await screen(view);
      if (view === 3) {
        // At the first tick the drum example is negative, Night swim is
        // centred, and the other two examples are positive.
        const meter = await canvas.evaluate(c => {
          const ctx = new OffscreenCanvas(c.width, c.height).getContext('2d', {willReadFrequently:true});
          ctx.drawImage(c, 0, 0);
          const colour = (x, y) => {
            const [r, g, b] = ctx.getImageData(x, y, 1, 1).data;
            if (Math.min(r, g, b) > 230) return 'white';
            if (b > 200) return 'blue';
            if (r > 200) return 'orange';
            return 'track';
          };
          return [colour(240, 83), colour(200, 111), colour(280, 111), colour(240, 111)];
        });
        assert.deepEqual(meter, ['white', i === 1 ? 'blue' : 'track',
          i === 0 || i === 2 ? 'orange' : 'track', 'white'], title + ' Y scale');
      }
      const frames = new Map();
      for (const position of [0,49,96,147,255,318,535,709,895,987,318,0]) {
        await seek(position);
        const frame = await snapshot();
        if (frames.has(position)) assert.equal(frame, frames.get(position), 'Seeking changed the picture');
        frames.set(position,frame);
      }
      assert(new Set(frames.values()).size > 2, title + ' T' + (view+1) + ' stayed still');
      // Check the live audio clock as well as manual seeks.
      await page.click('.play');
      await page.waitForFunction(before => document.querySelector('canvas.motion').toDataURL() !== before,
                                 frames.get(0));
      await page.click('.play');
      const paused = await snapshot();
      await page.waitForTimeout(125);
      assert.equal(await snapshot(),paused,'The display kept moving after pause');
      await seek(0);
    }
    await screen(0);
    const full = await snapshot();
    await page.click('button[aria-controls=parts]');
    await page.locator('.mix-buttons button').nth(3).click();
    await page.click('button[aria-controls=controls]');
    await seek(0);
    await page.click('button[aria-controls=parts]');
    assert.equal(await page.innerText('.mix-help span'), 'Pulse solo');
    await page.click('.mix-help button');
    await page.click('button[aria-controls=controls]');
    assert.equal(await snapshot(),full,'Reset mix left a muted lane');
    console.log(title, 'T1–T4, play, pause, seek and solo passed');
  }
  for (const width of [320,390,768,1280]) {
    await page.setViewportSize({width,height:840});
    assert(await views.evaluateAll(([controls, parts]) =>
      controls.getBoundingClientRect().right <= parts.getBoundingClientRect().left
    ), 'Controls should be on the left at ' + width);
    assert(await canvas.evaluate(c => {
      const img = document.querySelector('#controls img');
      return JSON.stringify(img.getBoundingClientRect()) === JSON.stringify(c.getBoundingClientRect())
        && document.documentElement.scrollWidth <= innerWidth;
    }), 'Control overlay alignment at ' + width);
  }
  await page.emulateMedia({reducedMotion:'reduce'});
  await canvas.waitFor({state:'hidden'});
  assert(await page.locator('#controls img').isVisible());
  await screen(3);
  await canvas.waitFor();
  const still = await snapshot();
  await seek(500);
  assert.equal(await snapshot(), still, 'Y moved with reduced motion enabled');
  await screen(0);
  await canvas.waitFor({state:'hidden'});
  await page.emulateMedia({reducedMotion:'no-preference'});
  await canvas.waitFor();
  // Open a fresh document to exercise the initial view as well as hash changes.
  await page.goto('about:blank');
  url.hash = 'parts';
  await page.goto(url.href);
  await page.locator('#parts').waitFor();
  assert.equal(await page.getAttribute('button[aria-controls=parts]', 'aria-pressed'), 'true');
  await page.selectOption('.pick select', {index:1});
  assert.equal(await page.innerText('button[aria-controls=parts]'), 'Drum grid');
  assert(await page.locator('#parts').isVisible());
  url.hash = 'controls';
  await page.goto(url.href);
  await canvas.waitFor();
  assert.deepEqual(errors,[]);
} finally {
  await browser.close();
}
