import {serialError} from "./setup.mjs";
// Local USB provisioning using existing firmware console commands.
// No network requests, analytics or storage of credentials.
const form = document.getElementById("usb-wifi-form");
const status = document.getElementById("usb-status");
const button = document.getElementById("usb-connect");
if (!("serial" in navigator)) {
  button.disabled = true;
  status.textContent = "USB-Einrichtung benötigt Chrome oder Edge auf einem Computer.";
}
const scanButton = document.getElementById("usb-scan");
scanButton.disabled = !("serial" in navigator);
let selectedPort;
const scanStatus = document.getElementById("scan-status");
const networkList = document.getElementById("wifi-networks");
const decodeHex = hex => {
  if (!/^(?:[0-9A-F]{2})+$/i.test(hex)) return "";
  const bytes = Uint8Array.from(hex.match(/../g).map(part => parseInt(part,16)));
  return new TextDecoder("utf-8", {fatal:true}).decode(bytes);
};
scanButton.addEventListener("click", async () => {
  scanButton.disabled = true;
  button.disabled = true;
  networkList.replaceChildren();
  let port, reader, writer, opened = false;
  try {
    port = await navigator.serial.requestPort();
    await port.open({baudRate:115200});
    opened = true;
    reader = port.readable.getReader();
    writer = port.writable.getWriter();
    const encoder = new TextEncoder(), decoder = new TextDecoder();
    let buffer = "";
    const send = async command => writer.write(encoder.encode("\n" + command + "\n"));
    const readReply = async () => {
      const timeout = setTimeout(() => reader.cancel().catch(() => {}), 4500);
      try {
        for (;;) {
          const {value,done} = await reader.read();
          if (done) throw new Error("USB-Antwort ausgeblieben");
          buffer = (buffer + decoder.decode(value,{stream:true})).slice(-8192);
          if (/WIFI_SCAN_END|WIFI_SCAN_BUSY|WIFI_SCAN_ERROR/.test(buffer)) {
            const reply = buffer;
            buffer = "";
            return reply;
          }
        }
      } finally { clearTimeout(timeout); }
    };
    scanStatus.textContent = "Suche nach 2,4-GHz-WLANs …";
    await send("wifi scan");
    let reply = await readReply();
    for (let attempt=0; attempt<12 && reply.includes("WIFI_SCAN_BUSY"); ++attempt) {
      await new Promise(resolve => setTimeout(resolve,700));
      await send("wifi scan result");
      reply = await readReply();
    }
    if (!reply.includes("WIFI_SCAN_END")) throw new Error("WLAN-Suche fehlgeschlagen oder Zeitüberschreitung");
    const names = new Set();
    for (const match of reply.matchAll(/^WIFI_SSID_HEX ([0-9A-F]+)$/gm)) {
      try { const name = decodeHex(match[1]); if (name) names.add(name); } catch {}
    }
    for (const name of names) {
      const option = document.createElement("option");
      option.value = name;
      networkList.append(option);
    }
    selectedPort = port;
    scanStatus.textContent = names.size
      ? names.size + " WLAN(s) gefunden. WLAN-Namen im Feld auswählen oder selbst eingeben."
      : "Keine sichtbaren WLANs gefunden. Namen manuell eingeben oder erneut suchen.";
  } catch (error) {
    selectedPort = undefined;
    scanStatus.textContent = "WLAN-Suche nicht abgeschlossen: " + serialError(error) + " WLAN-Name kann manuell eingegeben werden.";
  } finally {
    if (reader) { try { await reader.cancel(); } catch {} try { reader.releaseLock(); } catch {} }
    if (writer) { try { writer.releaseLock(); } catch {} }
    if (opened) { try { await port.close(); } catch {} }
    scanButton.disabled = false;
    button.disabled = false;
  }
});

form.addEventListener("submit", async event => {
  event.preventDefault();
  const ssid = document.getElementById("home-ssid").value;
  const passField = document.getElementById("home-pass");
  const password = passField.value;
  const webField = document.getElementById("web-pass");
  const webPassword = webField.value;
  // Console protocol is line-based. Reject line separators and control chars.
  if (!ssid || /[\x00-\x1f\x7f]/.test(ssid) ||
      /[\x00-\x1f\x7f]/.test(password) ||
      new TextEncoder().encode(ssid).length > 32 ||
      new TextEncoder().encode(password).length < 8 ||
      new TextEncoder().encode(password).length > 63 ||
      /[\x00-\x1f\x7f]/.test(webPassword) ||
      new TextEncoder().encode(webPassword).length < 8 ||
      new TextEncoder().encode(webPassword).length > 64) {
    status.textContent = "Ungültige Eingabe: WLAN-Name maximal 32 Bytes, Passwort 8–63 Bytes, keine Steuerzeichen.";
    return;
  }
  button.disabled = true;
  scanButton.disabled = true;
  let port, reader, writer, opened = false;
  try {
    port = selectedPort || await navigator.serial.requestPort();
    await port.open({baudRate:115200});
    opened = true;
    reader = port.readable.getReader();
    writer = port.writable.getWriter();
    const encoder = new TextEncoder();
    const decoder = new TextDecoder();
    let buffer = "";
    const readUntil = async (pattern, timeoutMs) => {
      const timeout = setTimeout(() => reader.cancel().catch(() => {}), timeoutMs);
      try {
        while (true) {
          const {value,done} = await reader.read();
          if (done) throw new Error("USB-Verbindung unterbrochen oder Zeitüberschreitung");
          buffer = (buffer + decoder.decode(value, {stream:true})).slice(-4096);
          if (pattern.test(buffer)) { const found = buffer; buffer = ""; return found; }
        }
      } finally { clearTimeout(timeout); }
    };
    const command = async (line, success) => {
      buffer = "";
      await writer.write(encoder.encode("\n" + line + "\n"));
      const reply = await readUntil(/Saved locally; WiFi credentials take effect after reconnect|WiFi connecting|Web password saved|Invalid length|NVS write failed|NVS unavailable|Set wifi ssid and wifi pass first/, 9000);
      if (!success.test(reply)) throw new Error("Dongle hat die Konfiguration nicht bestätigt.");
    };
    status.textContent = "Übertrage WLAN-Namen …";
    await command("wifi ssid " + ssid, /Saved locally/);
    status.textContent = "Übertrage WLAN-Passwort …";
    await command("wifi pass " + password, /Saved locally/);
    passField.value = "";
    status.textContent = "Speichere Web-Passwort …";
    await command("web pass " + webPassword, /Web password saved/);
    webField.value = "";
    status.textContent = "Prüfe die WLAN-Verbindung …";
    await command("wifi on", /WiFi connecting/);
    // Poll until the device reports a station IP, not merely saved credentials.
    let ip = null;
    const deadline = Date.now() + 45000;
    while (Date.now() < deadline) {
      buffer = "";
      await writer.write(encoder.encode("\nwifi status\n"));
      const reply = await readUntil(/(?:^|\n)wifi enabled=\d+ connected=0[^\r\n]*\r?\n|(?:^|\n)IP (?:\d{1,3}\.){3}\d{1,3}\r?\n/, 6000);
      const match = reply.match(/(?:^|\n)IP ((?:\d{1,3}\.){3}\d{1,3})\r?\n/);
      if (match && match[1] !== "0.0.0.0" && match[1].split(".").every(n => Number(n) <= 255)) {
        ip = match[1];
        break;
      }
      await new Promise(resolve => setTimeout(resolve,1500));
    }
    if (!ip) throw new Error("Keine WLAN-Verbindung bestätigt. WLAN-Name und Passwort prüfen.");
    await writer.write(encoder.encode("\nportal off\n"));
    status.textContent = "WLAN verbunden. Weboberfläche: ";
    const link = document.createElement("a");
    link.href = "http://" + ip + "/";
    link.textContent = ip;
    link.target = "_blank";
    link.rel = "noopener noreferrer";
    status.append(link, document.createTextNode(" – Benutzername: daum. Verwende dein soeben festgelegtes Web-Passwort. USB vom Laptop trennen, Dongle bei ausgeschaltetem Daum anschließen, USB-Stromversorgung verbinden und Daum einschalten."));
  } catch (error) {
    selectedPort = undefined;
    status.textContent = "USB-Einrichtung nicht abgeschlossen: " + serialError(error) + " Bitte Zugangsdaten erneut eingeben. Der Hotspot bleibt als Alternative verfügbar.";
  } finally {
    passField.value = "";
    webField.value = "";
    if (reader) { try { await reader.cancel(); } catch {} try { reader.releaseLock(); } catch {} }
    if (writer) { try { writer.releaseLock(); } catch {} }
    if (opened) { try { await port.close(); } catch {} }
    button.disabled = false;
    scanButton.disabled = false;
  }
});

const skipWifi = document.getElementById("skip-wifi");
skipWifi.addEventListener("click", () => {
  // Do not erase existing saved Wi-Fi settings or modify device state.
  document.getElementById("skip-status").textContent =
    "Einrichtung abgeschlossen – Bluetooth benötigt kein WLAN. USB vom Laptop trennen, den Dongle bei ausgeschaltetem Daum an RS232 anschließen, USB-Stromversorgung verbinden und danach das Daum einschalten. WLAN lässt sich später nachholen.";
});
