// Run from the repository root with Playwright and Chromium installed.
const { chromium } = require('playwright');
const assert = require('node:assert/strict');
const fs = require('node:fs');

async function test(browser) {
    const page = await browser.newPage({ hasTouch: true, viewport: { width: 740, height: 360 } });
    page.setDefaultTimeout(4000);
    const body = fs.readFileSync('src/GamePage.h', 'utf8').split('R"game(')[1].split(')game"')[0];
    await page.route('http://test/game', route => route.fulfill({ contentType: 'text/html', body }));
    let last;
    await page.routeWebSocket('ws://test/ws', ws => ws.onMessage(message => {
        if (message === 'G:join') {
            ws.send('G:1:USB');
            ws.send('Mode:usb:1');
        } else if (message === 'G:join3') ws.send('G:0:USB');
        else if (message === 'G:join4') ws.send('G:4:USB');
        else last = message;
    }));
    await page.addInitScript(() => {
        window.pulses = [];
        navigator.vibrate = ms => pulses.push(ms);
        window.locks = [];
        screen.orientation.lock = async mode => locks.push(mode);
        screen.orientation.unlock = () => locks.push('unlock');
    });
    await page.goto('http://test/game');
    await page.waitForSelector('text=Player 1');
    await page.tap('#face .right');
    assert.deepEqual(await page.evaluate(() => pulses), [12]);
    await page.tap('#gear');
    await page.tap('#buzz');
    await page.tap('#done');
    await page.tap('#face .right');
    assert.deepEqual(await page.evaluate(() => pulses), [12, 0]);
    await page.reload();
    await page.waitForSelector('text=Player 1');
    assert.equal(await page.getAttribute('#buzz','aria-pressed'), 'false');
    await page.tap('#gear');
    await page.selectOption('#seat', '3');
    await page.waitForSelector('text=P3 busy');
    await page.selectOption('#seat', '4');
    await page.waitForSelector('text=Player 4');
    await page.tap('#done');
    assert.equal(await page.locator('#buzz').isVisible(), false);
    const session = await page.context().newCDPSession(page);
    async function point(selector, x, y, id) {
        const box = await page.locator(selector).boundingBox();
        return { x: box.x + x * box.width, y: box.y + y * box.height, id };
    }
    const diagonal = await point('#directions', .8, .2, 1);
    const left = await point('#directions', .1, .5, 1);
    const a = await point('#face .right', .5, .5, 2);
    const up = await point('#directions', .5, .14, 1);
    const center = await point('#directions', .5, .5, 1);
    const down = await point('#directions', .5, .86, 1);
    const right = await point('#directions', .86, .5, 1);
    async function slide() {
        for (const [type, touchPoints, expected] of [
            ['touchStart', [up, a], 'G:011'],
            ['touchMove', [center, a], 'G:010'],
            ['touchMove', [down, a], 'G:012'],
            ['touchMove', [left, a], 'G:014'],
            ['touchMove', [right, a], 'G:018'],
            ['touchEnd', [], 'G:000'],
            ['touchStart', [diagonal, a], 'G:019'],
            ['touchMove', [left, a], 'G:014'],
            ['touchEnd', [], 'G:000'],
            ['touchStart', [a], 'G:010'],
            ['touchCancel', [], 'G:000']
        ]) {
            await session.send('Input.dispatchTouchEvent', { type, touchPoints });
            for (let i = 0; last !== expected && i < 25; i++) await page.waitForTimeout(20);
            assert.equal(last, expected);
        }
    }
    await slide();
    assert.equal(await page.locator('#directions svg').count(), 4);
    await session.send('Input.dispatchTouchEvent', {type:'touchStart', touchPoints:[a]});
    await page.locator('#gear').evaluate(el => el.click());
    await page.waitForTimeout(80);
    assert.equal(last, 'G:000');
    await session.send('Input.dispatchTouchEvent', {type:'touchEnd', touchPoints:[]});
    await page.selectOption('#layout', 'retro');
    await page.tap('#done');
    await slide();
    assert.equal(await page.locator('#face button:visible').count(), 2);
    await page.tap('#gear');
    await page.selectOption('#layout', 'analog');
    await page.tap('#done');
    const partial = await point('#directions', .211, .5, 1);
    await session.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [partial, a] });
    await page.waitForTimeout(950);
    assert.equal(last, 'G:010267f'); // X = 38 - 127 = -89, Y = 0
    assert.equal(await page.evaluate(() => getSelection().toString()), '');
    assert(await page.evaluate(() => ['contextmenu','dragstart','selectstart'].every(type =>
        !document.querySelector('#face .right').dispatchEvent(new Event(type, {bubbles:true,cancelable:true})))));
    await session.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
    await page.waitForTimeout(100);
    assert.equal(last, 'G:0007f7f');
    await page.tap('#gear');
    await page.selectOption('#layout', 'classic');
    await page.tap('#done');
    assert.deepEqual(await page.evaluate(() => pulses), []);
    await page.tap('#gear');
    await page.tap('#buzz');
    await page.tap('#done');
    await page.tap('#face .right');
    assert.deepEqual(await page.evaluate(() => pulses), [12, 12]);
    await page.click('#gear');
    await page.click('#full');
    await page.waitForFunction(() => !document.querySelector('#light').paused);
    await page.click('#gear');
    await page.click('#full');
    await page.waitForFunction(() => document.querySelector('#light').hidden);
    assert.deepEqual(await page.evaluate(() => locks), ['landscape','unlock']);
    await page.evaluate(() => Object.defineProperty(navigator, 'wakeLock', {
        value: {request: async type => {
            locks.push(type);
            return {addEventListener(){}, async release(){locks.push('released')}};
        }}
    }));
    await page.click('#gear');
    await page.click('#full');
    await page.waitForFunction(() => document.fullscreenElement !== null);
    for (const [width, height] of [[320,568], [844,390], [568,320], [390,844]]) {
        await page.setViewportSize({ width, height });
        assert(await page.evaluate(() => Array.from(document.querySelectorAll('[data-bit],#gear')).every(b => {
            const r = b.getBoundingClientRect();
            return r.right <= innerWidth && r.bottom <= innerHeight && r.width >= 40;
        })));
    }
    await page.click('#gear');
    await page.click('#full');
    await page.waitForFunction(() => locks.includes('released'));
    assert.deepEqual(await page.evaluate(() => locks.slice(2)), ['screen','landscape','released','unlock']);
}

(async () => {
    const browser = await chromium.launch({ executablePath: process.env.CHROMIUM_PATH });
    try { await test(browser); }
    finally { await browser.close(); }
})();
