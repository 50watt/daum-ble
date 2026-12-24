import assert from "node:assert/strict";
import {parseSetup} from "../web-flasher/setup.mjs";

const good = "Setup AP: Daum-Setup-123abc  Passwort: 0123456789abcdef  URL: http://192.168.4.1/";
assert.deepEqual(parseSetup(good + "\n"), {ssid:"Daum-Setup-123abc",password:"0123456789abcdef"});
assert.deepEqual(parseSetup("noise\r\n" + good + " (10 min)\r\n"), {ssid:"Daum-Setup-123abc",password:"0123456789abcdef"});
assert.equal(parseSetup(good), null);
assert.equal(parseSetup(good.replace("0123456789abcdef", "Daum8008Setup") + "\n"), null);
assert.equal(parseSetup("Setup portal inactive\n"), null);
assert.equal(parseSetup(good.replace("192.168.4.1", "192.168.1.1") + "\n"), null);
console.log("Web flasher setup parser tests passed");
