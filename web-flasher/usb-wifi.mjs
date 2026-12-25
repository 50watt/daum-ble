// Local USB provisioning using existing firmware console commands.
// No network requests, analytics or storage of credentials.
const form = document.getElementById("usb-wifi-form");
const status = document.getElementById("usb-status");
const button = document.getElementById("usb-connect");
if (!("serial" in navigator)) {
  button.disabled = true;
  status.textContent = "USB-Einrichtung benötigt Chrome oder Edge auf einem Computer.";
}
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
      /[\\x00-\\x1f\\x7f]/.test(webPassword) ||
      new TextEncoder().encode(webPassword).length < 8 ||
      new TextEncoder().encode(webPassword).length > 64) {
    status.textContent = "Ungültige Eingabe: WLAN-Name maximal 32 Bytes, Passwort 8–63 Bytes, keine Steuerzeichen.";
    return;
  }
  button.disabled = true;
  let port, reader, writer, opened = false;
  try {
    port = await navigator.serial.requestPort();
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
    status.textContent = "Verbinde den Dongle mit dem Heim-WLAN …";
    await command("wifi on", /WiFi connecting/);
    await writer.write(encoder.encode("\nwifi status\n"));
    // Connecting is asynchronous; show IP only if reported, never claim success prematurely.
    status.textContent = "Zugangsdaten gespeichert. Der Dongle verbindet sich. Die IP-Adresse kannst du über „wifi status“ am USB-Port prüfen.";
  } catch (error) {
    status.textContent = error?.name === "NotFoundError"
      ? "Kein USB-Port ausgewählt."
      : "USB-Einrichtung nicht abgeschlossen: " + (error?.message || "USB-Port oder Firmware prüfen.") + " Der Hotspot bleibt als Alternative verfügbar.";
  } finally {
    passField.value = "";
    webField.value = "";
    if (reader) { try { await reader.cancel(); } catch {} try { reader.releaseLock(); } catch {} }
    if (writer) { try { writer.releaseLock(); } catch {} }
    if (opened) { try { await port.close(); } catch {} }
    button.disabled = false;
  }
});
