import assert from "node:assert/strict";
import {parseSetup, serialError} from "../web-flasher/setup.mjs";

const good = "Setup AP: Daum-Setup-123abc  Passwort: 0123456789ab  URL: http://192.168.4.1/";
assert.deepEqual(parseSetup(good + "\n"), {ssid:"Daum-Setup-123abc",password:"0123456789ab"});
assert.deepEqual(parseSetup("noise\r\n" + good + " (10 min)\r\n"), {ssid:"Daum-Setup-123abc",password:"0123456789ab"});
assert.equal(parseSetup(good), null);
assert.equal(parseSetup(good.replace("0123456789ab", "Daum8008Setup") + "\n"), null);
assert.equal(parseSetup("Setup portal inactive\n"), null);
assert.equal(parseSetup(good.replace("192.168.4.1", "192.168.1.1") + "\n"), null);
console.log("Web flasher setup parser tests passed");

assert.match(serialError({name:"NotFoundError"}), /Kein USB-Port/);
assert.match(serialError({name:"SecurityError", message:"Must be handling a user gesture"}), /erneut direkt anklicken/);
assert.equal(serialError(new Error("USB disconnected")), "USB disconnected");

// Simulate the two USB actions with a serial port explicitly chosen during scan.
// The subsequent save must not need a second browser permission gesture.
const elements = new Map();
const element = () => ({
  value:"", textContent:"", children:[], handlers:{},
  addEventListener(type, fn) { this.handlers[type]=fn; },
  replaceChildren() { this.children=[]; },
  append(...items) { this.children.push(...items); }
});
globalThis.document = {
  getElementById(id) {
    if (!elements.has(id)) elements.set(id,element());
    return elements.get(id);
  },
  createElement:element,
  createTextNode:text=>text
};
let requests=0, controller;
const commands=[];
const port={
  async open() {
    this.readable=new ReadableStream({start(c){controller=c;}});
    this.writable=new WritableStream({write(bytes){
      const command=new TextDecoder().decode(bytes).trim();
      commands.push(command);
      let reply;
      if (command==="wifi scan") reply="WIFI_SSID_HEX 546573744E65747A\nWIFI_SCAN_END\n";
      else if (/^wifi (ssid|pass) /.test(command)) reply="Saved locally; WiFi credentials take effect after reconnect\n";
      else if (command.startsWith("web pass ")) reply="Web password saved\n";
      else if (command==="wifi on") reply="WiFi connecting\n";
      else if (command==="wifi status") reply="IP 192.0.2.10\n";
      if (reply) controller.enqueue(new TextEncoder().encode(reply));
    }});
  },
  async close() {}
};
Object.defineProperty(globalThis,"navigator",{configurable:true,value:{serial:{async requestPort(){requests++;return port;}}}});
await import("../web-flasher/usb-wifi.mjs");
const get=id=>document.getElementById(id);
await get("usb-scan").handlers.click();
assert.equal(get("wifi-networks").children[0].value,"TestNetz");
get("home-ssid").value="TestNetz";
get("home-pass").value="test-not-real";
get("web-pass").value="test-web-pass";
await get("usb-wifi-form").handlers.submit({preventDefault(){}});
assert.equal(requests,1);
assert.deepEqual(commands,["wifi scan","wifi ssid TestNetz","wifi pass test-not-real","web pass test-web-pass","wifi on","wifi status","portal off"]);
assert.equal(get("usb-status").children[0].href,"http://192.0.2.10/");
assert.match(get("usb-status").children[1],/Melde dich mit deinem soeben festgelegten Web-Passwort an/);
assert.equal(get("home-pass").value,"");
assert.equal(get("web-pass").value,"");
console.log("Simulated USB WLAN scan and provisioning passed");

// Selecting an older approved version must change the actual flash manifest.
get("installer").setAttribute=function(name,value){this[name]=value;};
globalThis.fetch=async url=>{
  assert.equal(url,"versions.json");
  return {ok:true,json:async()=>({latest:"0.6.41",versions:[
    {version:"0.6.41",commit:"a".repeat(40),rollback:false},
    {version:"0.6.40",commit:"b".repeat(40),rollback:true,release_tag:"v0.6.41"},
    {version:"0.6.39",commit:"c".repeat(40),rollback:false},
    {version:"../bad",commit:"d".repeat(40),rollback:true}
  ]})};
};
globalThis.customElements={whenDefined:async()=>{}};
const originalTimeout=globalThis.setTimeout;
globalThis.setTimeout=(fn,ms)=>originalTimeout(fn,ms).unref();
try{await import("../web-flasher/build.mjs");}finally{globalThis.setTimeout=originalTimeout;}
assert.deepEqual(get("firmware-version").children.map(e=>e.value),["0.6.41","0.6.40"]);
assert.equal(get("installer").manifest,"versions/0.6.41/manifest.json");
get("firmware-version").value="0.6.40";
get("firmware-version").handlers.change();
assert.equal(get("installer").manifest,"versions/0.6.40/manifest.json");
assert.equal(get("older-warning").hidden,false);
assert.match(get("release-link").href,/v0\.6\.41$/);
console.log("Web flasher version selection: OK");
