// Only accept the device's exact randomized setup-password response.
export function parseSetup(text) {
  const match = text.match(/Setup AP: (Daum-Setup-[0-9a-f]{6})\s+Passwort: ([0-9a-f]{12})\s+URL: http:\/\/192\.168\.4\.1\/(?: \(10 min\))?(?:\r?\n)/i);
  return match ? {ssid: match[1], password: match[2]} : null;
}

// Browser permission errors should be understandable without JavaScript terminology.
export function serialError(error) {
  if (error?.name === "NotFoundError") return "Kein USB-Port ausgewählt. Bitte erneut versuchen.";
  if (/user gesture/i.test(error?.message || "")) return "Bitte die Schaltfläche erneut direkt anklicken.";
  return error?.message || "USB-Port und Firmware prüfen.";
}

if (typeof document !== "undefined") {
  const button = document.getElementById("read-setup");
  const info = document.getElementById("serial-status");
  const credentials = document.getElementById("credentials");
  const ssid = document.getElementById("ssid");
  const password = document.getElementById("password");
  const clear = () => {
    credentials.hidden = true;
    ssid.textContent = "";
    password.textContent = "";
  };
  document.getElementById("hide").addEventListener("click", clear);
  window.addEventListener("pagehide", clear);
  if (!("serial" in navigator)) {
    button.disabled = true;
    info.textContent = "Dieser Schritt benötigt Chrome oder Edge am Computer.";
  }
  button.addEventListener("click", async () => {
    clear();
    button.disabled = true;
    let port, reader, writer, deadline, retry, opened = false;
    let result;
    try {
      port = await navigator.serial.requestPort();
      await port.open({baudRate: 115200});
      opened = true;
      if (!port.readable || !port.writable) throw new Error("USB closed");
      reader = port.readable.getReader();
      writer = port.writable.getWriter();
      const encoder = new TextEncoder();
      const decoder = new TextDecoder();
      info.textContent = "Warte auf den Dongle …";
      // Re-query periodically to handle the USB CDC startup delay.
      // Only reopen if firmware explicitly reports an inactive portal.
      let buffer = "", reopen = false;
      const send = async () => {
        if (reopen) {
          reopen = false;
          await writer.write(encoder.encode("\nportal on\n"));
        }
        await writer.write(encoder.encode("\nportal info\n"));
      };
      let writing = false;
      const query = async () => {
        if (writing) return;
        writing = true;
        try { await send(); } catch { await reader.cancel().catch(() => {}); }
        finally { writing = false; }
      };
      deadline = setTimeout(() => reader.cancel().catch(() => {}), 12000);
      retry = setInterval(query, 1500);
      void query();
      for (;;) {
        const {value, done} = await reader.read();
        if (done) break;
        buffer = (buffer + decoder.decode(value, {stream:true})).slice(-8192);
        result = parseSetup(buffer);
        if (result) break;
        if (buffer.includes("Setup portal inactive")) {
          reopen = true;
          buffer = "";
        }
      }
      if (!result) throw new Error("No 0.6.10 response");
      ssid.textContent = result.ssid;
      password.textContent = result.password;
      credentials.hidden = false;
      info.textContent = "Hotspot bereit. USB kann angeschlossen bleiben.";
    } catch (error) {
      info.textContent = error.name === "NotFoundError" || /user gesture/i.test(error?.message || "")
        ? serialError(error)
        : "Keine gültige Setup-Antwort. Adapter, Firmware, USB-Port und geschlossene serielle Monitore prüfen.";
    } finally {
      clearTimeout(deadline);
      clearInterval(retry);
      if (reader) {
        try { await reader.cancel(); } catch {}
        reader.releaseLock();
      }
      if (writer) {
        try { await writer.abort(); } catch {}
        try { writer.releaseLock(); } catch {}
      }
      if (opened) {
        try { await port.close(); } catch {}
      }
      button.disabled = false;
    }
  });
}
