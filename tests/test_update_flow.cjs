const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const header = fs.readFileSync(path.join(__dirname, '../src/web_config.h'), 'utf8');
for (const script of header.matchAll(/<script>([\s\S]*?)<\/script>/g)) {
    new vm.Script(script[1]);
}
const block = header.split('// BEGIN update flow')[1].split('// END update flow')[0];

const idle = { canPrepare: true, prepared: false, ready: false };
const waiting = { canPrepare: true, prepared: true, ready: false };
const ready = { canPrepare: true, prepared: true, ready: true };
const moving = { canPrepare: false, prepared: false, ready: false, message: 'Cockpit in Bewegung' };
const prepare = ['/control/update/prepare', 200, 'OK'];
const cancel = ['/control/update/cancel', 200, 'OK'];
const status = state => ['/api/status', 200, { update: state }];

async function scenario(action, sequence, check) {
    const elements = new Map();
    const el = id => {
        if (!elements.has(id)) elements.set(id, {
            hidden: false, textContent: '', addEventListener() {},
            querySelector: () => ({ value: 'csrf' })
        });
        return elements.get(id);
    };
    const pending = [...sequence], actual = [];
    const context = vm.createContext({
        el, uploading: false, updateInfo: idle,
        renderUpdate(d) { context.updateInfo = d; },
        refreshBle() {}, setTimeout(fn) { fn(); },
        async fetch(url, options) {
            actual.push(url);
            const expected = pending.shift();
            assert.ok(expected, 'unexpected request: ' + url);
            assert.equal(url, expected[0]);
            if (url !== '/api/status') {
                assert.equal(options.method, 'POST');
                assert.equal(options.headers['X-CSRF-Token'], 'csrf');
            }
            return {
                ok: expected[1] === 200, status: expected[1],
                async text() { return expected[2]; },
                async json() { return expected[2]; }
            };
        }
    });
    vm.runInContext(block, context);
    await context.githubUpdate(action);
    assert.deepEqual(actual, sequence.map(item => item[0]));
    assert.equal(pending.length, 0);
    assert.equal(context.uploading, false);
    check(el);
}

async function main() {
    await scenario('check', [prepare, status(waiting), status(ready),
        ['/control/update/check', 200, 'Kein Update.'], cancel],
        el => assert.equal(el('updateInstall').hidden, true));
    await scenario('check', [prepare, status(ready),
        ['/control/update/check', 200, 'Neue Version verfügbar: 0.6.23']],
        el => assert.equal(el('updateInstall').hidden, false));
    await scenario('install', [prepare, status(waiting), status(ready),
        ['/control/update/install', 200, 'Neustart läuft.']],
        el => assert.equal(el('updateInstall').hidden, true));
    await scenario('install', [['/control/update/prepare', 409, 'Bitte anhalten.']],
        el => assert.match(el('updateState').textContent, /anhalten/));
    await scenario('install', [prepare, status(moving), cancel],
        el => assert.match(el('updateState').textContent, /Bewegung/));
    await scenario('check', [prepare, ...Array(20).fill(status(waiting)), cancel],
        el => assert.match(el('updateState').textContent, /nicht rechtzeitig/));
    console.log('Update priority: OK');
}
main().catch(error => { console.error(error); process.exitCode = 1; });
