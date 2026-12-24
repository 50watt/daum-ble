const status = document.getElementById("build-status");
const installer = document.getElementById("installer");
const message = document.getElementById("install-error");
try {
  const response = await fetch("build.json", {cache: "no-store"});
  if (!response.ok) throw new Error("Missing build");
  const build = await response.json();
  status.textContent = "Version " + build.version + " · Commit " + build.commit.slice(0, 7);
  if (!("serial" in navigator)) {
    message.textContent = "USB-Installation nur mit Chrome oder Edge auf einem Computer. Das anschließende WLAN-Setup ist auch am iPad möglich.";
  } else {
    await Promise.race([
      customElements.whenDefined("esp-web-install-button"),
      new Promise((_, reject) => setTimeout(() => reject(new Error("Timeout")), 10000))
    ]);
    installer.hidden = false;
    message.hidden = true;
  }
} catch {
  status.textContent = "Firmwarestand nicht verfügbar";
  message.textContent = "Installer nicht vollständig geladen. Seite neu laden und Internetverbindung prüfen.";
}
