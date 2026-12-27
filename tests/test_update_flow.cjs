const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const header = fs.readFileSync(path.join(__dirname, '../src/web_config.h'), 'utf8');
for (const script of header.matchAll(/<script>([\s\S]*?)<\/script>/g)) {
    new vm.Script(script[1]);
}
assert.match(header, /<summary>Firmware-Update<\/summary>/);
assert.match(header, /<summary>Manuelles Update \(Datei\)<\/summary>/);
assert.doesNotMatch(header, /Vorbereitung abbrechen|id=['"]updateCancel/);
const block = header.split('// BEGIN update flow')[1].split('// END update flow')[0];
const renderer = header.slice(header.indexOf('function renderUpdate('),header.indexOf('async function refreshBle('));
const metadata = 'https://50watt.github.io/daum-ble/build.json';
const idle = { canPrepare: true, prepared: false, ready: false, message: 'Bluetooth verbunden' };
const waiting = { canPrepare: true, prepared: true, ready: false };
const ready = { canPrepare: true, prepared: true, ready: true };
const moving = { canPrepare: false, prepared: false, ready: false, message: 'Cockpit in Bewegung', peers:2,owner:true };
const prepare = ['/control/update/prepare', 200, 'OK'];
const cancel = ['/control/update/cancel', 200, 'OK'];
const status = state => ['/api/status', 200, { update: state }];
const version = v => [metadata, 200, { version:v }];

async function scenario(action, initial, sequence, check) {
    const elements = new Map();
    const el = id => {
        if (!elements.has(id)) elements.set(id, {
            hidden: false, textContent: '', addEventListener() {},
            querySelector: () => ({ value: 'csrf' })
        });
        return elements.get(id);
    };
    el('installedFirmwareVersion').textContent='0.6.24';
    el('updateInstall').hidden=action==='check';
    const pending = [...sequence], actual = [];
    const context = vm.createContext({
        el, uploading: false, checkingUpdate: false, updateInfo: initial,
        AbortController, refreshBle() {}, setTimeout(fn,ms) { if(ms===500)fn(); return 1; },clearTimeout(){},
        async fetch(url, options) {
            actual.push(url);
            const expected = pending.shift();
            assert.ok(expected, 'unexpected request: ' + url);
            assert.equal(url, expected[0]);
            if (url === metadata) {
                assert.equal(options.credentials,'omit');
                assert.equal(options.referrerPolicy,'no-referrer');
                assert.equal(options.cache,'no-store');
                assert.equal(options.headers,undefined);
            } else if (url !== '/api/status') {
                assert.equal(options.method, 'POST');
                assert.equal(options.headers['X-CSRF-Token'], 'csrf');
            }
            if(expected[1]===0)throw Error('offline');
            return {
                ok: expected[1] === 200, status: expected[1],
                async text() { return expected[2]; },
                async json() { return expected[2]; }
            };
        }
    });
    vm.runInContext(renderer+block, context);
    context.renderUpdate(initial);
    if(action==='check'){
        assert.equal(el('updateCheck').disabled,false);
        await context.checkOnlineUpdate();
    }else await context.githubUpdateInstall();
    assert.deepEqual(actual, sequence.map(item => item[0]));
    assert.equal(pending.length, 0);
    assert.equal(context.uploading, false);
    assert.equal(context.checkingUpdate, false);
    check(el,context);
}

async function main() {
    // Movement and active Bluetooth/control are irrelevant for read-only lookup.
    await scenario('check',moving,[version('0.6.25')],(el,ctx)=>{
        assert.equal(el('updateInstall').hidden,false);
        assert.equal(el('updateInstall').disabled,true);
        assert.match(el('updateState').textContent,/0.6.25/);
        ctx.renderUpdate(idle);
        assert.equal(el('updateInstall').disabled,false);
    });
    await scenario('check',null,[version('0.6.24')],el=>assert.equal(el('updateInstall').hidden,true));
    await scenario('check',idle,[version('0.6.9')],el=>assert.equal(el('updateInstall').hidden,true));
    await scenario('check',moving,[[metadata,0,null]],el=>assert.match(el('updateState').textContent,/fehlgeschlagen/));
    await scenario('check',idle,[version('invalid')],el=>assert.match(el('updateState').textContent,/fehlgeschlagen/));
    await scenario('install',idle,[prepare,status(waiting),status(ready),
        ['/control/update/install',200,'Neustart läuft.']],el=>assert.equal(el('updateInstall').hidden,true));
    await scenario('install',moving,[],el=>assert.equal(el('updateInstall').disabled,true));
    await scenario('install',idle,[['/control/update/prepare',409,'Bitte anhalten.']],el=>assert.match(el('updateState').textContent,/anhalten/));
    await scenario('install',idle,[prepare,status(moving),cancel],el=>assert.match(el('updateState').textContent,/Bewegung/));
    await scenario('install',idle,[prepare,...Array(20).fill(status(waiting)),cancel],el=>assert.match(el('updateState').textContent,/nicht rechtzeitig/));
    console.log('Update lookup and installation: OK');
}
main().catch(error=>{console.error(error);process.exitCode=1;});
