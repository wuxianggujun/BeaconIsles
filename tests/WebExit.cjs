// Run with Node and playwright-core against a local single-file build. The
// ephemeral browser context has its own storage, separate from player saves.
const assert = require('node:assert/strict');
const path = require('node:path');
const { pathToFileURL } = require('node:url');
const { chromium } = require('playwright-core');

async function check(browser) {
  const viewport = { width: 1280, height: 720 };
  const page = await browser.newPage({ viewport });
  const errors = [];
  const report = error => { console.error(error); errors.push(String(error)); };
  page.on('pageerror', report);
  const syncLog = 'Tina diagnostics sink failure: async logging unavailable on this target; using synchronous writes';
  page.on('console', msg => {
    if (msg.type() === 'error' && msg.text() !== syncLog && msg.text() !== 'InvalidStateError: test failure')
      report(msg.text());
  });
  // Observe the actual browser promises, without changing the timing of close().
  await page.addInitScript(() => {
    const proto = AudioContext.prototype, { suspend, close } = proto;
    const pending = new WeakMap();
    window.overtakes = 0;
    proto.suspend = function () {
      const request = suspend.call(this);
      pending.set(this, (pending.get(this) || 0) + 1);
      return request.finally(() => pending.set(this, pending.get(this) - 1));
    };
    proto.close = function () {
      if (pending.get(this)) ++window.overtakes;
      return close.call(this);
    };
  });
  const pageFile = process.argv[2] || path.join(__dirname, '../game/Web/BeaconIsles.html');
  await page.goto(pathToFileURL(pageFile).href);
  const launch = page.locator('#launch');
  const alert = page.locator('#reason');
  const frames = () => page.evaluate(() => new Promise(done =>
    requestAnimationFrame(() => requestAnimationFrame(() => done()))));
  const key = async code => { await page.keyboard.press(code); await frames(); };
  const click = async (x, y) => {
    await page.mouse.click(x * viewport.width / 1600, y * viewport.height / 900);
    await frames();
  };
  const saved = () => page.evaluate(() => localStorage.getItem('dev.tina.beaconisles.slot1'));
  const hasTrail = (record, moves) => Buffer.from(JSON.parse(record).primary, 'base64').includes(Buffer.from('\n' + moves));
  let slot;
  for (let i = 0; i < 3; ++i) {
    await page.getByRole('button', { name: i ? '再次启航' : '进入群岛' }).click();
    await page.locator('#splash').waitFor({ state: 'hidden' });
    await page.waitForFunction(() => window.miniaudio?.devices.some(d => d?.webaudio?.state === 'running'));
    await page.evaluate(() => {
      const d = window.miniaudio.devices.find(d => d?.webaudio);
      window.lastAudio = d.webaudio;
      window.heard = false;
      d.scriptNode.addEventListener('audioprocess', event => {
        if (event.outputBuffer.getChannelData(0).some(x => Math.abs(x) > 0.0001)) window.heard = true;
      });
    });
    await page.waitForFunction(() => window.heard);
    if (i === 0) {
      await key('Enter'); // Play, push the lamp, save and return to the home menu.
      await key('w');
      if (process.env.BEACON_SCREENSHOT) {
        for (let frame = 0; frame < 5; ++frame) await frames();
        await page.screenshot({ path: process.env.BEACON_SCREENSHOT });
      }
      await key('Escape');
      await click(800, 675);
      slot = await saved();
      assert.ok(hasTrail(slot, 'W'), 'first move was not saved');
    } else {
      assert.equal(await saved(), slot);
    }
    if (i === 1) {
      // Continue the same puzzle, then save via pagehide and resume audio on
      // the next tick. The second move must extend the restored first move.
      await click(363, 477);
      await key('s');
      await page.evaluate(() => window.dispatchEvent(new Event('pagehide')));
      await frames();
      await page.waitForFunction(() => window.lastAudio.state === 'running');
      await click(800, 675);
      slot = await saved();
      assert.ok(hasTrail(slot, 'WS'), 'the next session did not restore the first move');
      await key('Escape');
      await key('Enter');
    } else {
      await click(363, 699);
    }
    await launch.waitFor({ state: 'visible' });
    await frames();
    assert.equal(await page.evaluate(() => window.overtakes), 0, 'close() overtook a pending suspend()');
    assert.equal(await alert.innerText(), '');
    assert.equal(await launch.innerText(), '再次启航');
    assert.deepEqual(await page.evaluate(() => [window.lastAudio.state, !!window.miniaudio, !!Module.suspendGame]),
                     ['closed', false, false]);
    assert.deepEqual(errors, []);
    console.log('Session %d: PCM output, exit, audio teardown and save OK', i + 1);
  }
  // Exercise the two race windows deterministically, including a resume that
  // only rejects once close() cancels it. Never suppress unrelated failures.
  const result = await page.evaluate(async () => {
    const calls = [];
    let finishPause, cancelResume;
    const ctx = {
      state: 'running',
      suspend: () => new Promise(resolve => { finishPause = resolve; }),
      resume: () => new Promise((_, reject) => { cancelResume = reject; }),
      close() {
        calls.push('close');
        this.state = 'closed';
        cancelResume(new DOMException('cancelled', 'InvalidStateError'));
      }
    };
    const audio = Module.bindAudio(ctx);
    const resume = audio.resume(() => calls.push('stale callback'));
    audio.suspend(); audio.close(); audio.close();
    await Promise.resolve();
    calls.push('pause complete'); finishPause();
    await Promise.all([resume, Module.finishGame()]);
    return calls;
  });
  assert.deepEqual(result, ['pause complete', 'close']);
  assert.deepEqual(errors, []);
  await page.evaluate(() => Module.bindAudio({
    state: 'running', resume: async () => { throw new DOMException('test failure', 'InvalidStateError'); }
  }).resume());
  assert.match(await alert.innerText(), /test failure/);
  assert.equal(await launch.innerText(), '重新加载');
  console.log('Pending operations and genuine failure reporting OK');
}

(async () => {
  const browser = await chromium.launch({ channel: process.env.BEACON_BROWSER || 'chrome', headless: true });
  try { await check(browser); } finally { await browser.close(); }
})().catch(error => { console.error(error); process.exitCode = 1; });
