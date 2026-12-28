const status = document.getElementById("build-status");
const installer = document.getElementById("installer");
const message = document.getElementById("install-error");
const selection = document.getElementById("firmware-version");
const caution = document.getElementById("older-warning");
const releaseLink = document.getElementById("release-link");
const validVersion = v => typeof v === "string" && /^(?:0|[1-9]\d{0,4})\.(?:0|[1-9]\d{0,4})\.(?:0|[1-9]\d{0,4})$/.test(v);
try {
  const response = await fetch("versions.json", {cache: "no-store"});
  if (!response.ok) throw new Error("Missing version catalog");
  const catalog = await response.json();
  if (!validVersion(catalog.latest) || !Array.isArray(catalog.versions)) throw new Error("Invalid catalog");
  const entries = catalog.versions.filter(e =>
    validVersion(e.version) && /^[a-f0-9]{40}$/.test(e.commit) &&
    (e.version === catalog.latest || e.rollback === true));
  if (!entries.some(e => e.version === catalog.latest)) throw new Error("Missing latest version");
  for (const e of entries) {
    const option = document.createElement("option");
    option.value = e.version;
    option.textContent = e.version + (e.version === catalog.latest ? " (aktuell)" : " (ältere Version)");
    selection.append(option);
  }
  selection.value = catalog.latest;
  function selectVersion() {
    const entry = entries.find(e => e.version === selection.value);
    if (!entry) return;
    installer.setAttribute("manifest", "versions/" + entry.version + "/manifest.json");
    status.textContent = "Version " + entry.version + " · Commit " + entry.commit.slice(0, 7);
    caution.hidden = entry.version === catalog.latest;
    const tag = typeof entry.release_tag === "string" && entry.release_tag.startsWith("v") && validVersion(entry.release_tag.slice(1)) ? entry.release_tag : "v" + entry.version;
    releaseLink.href = "https://github.com/50watt/daum-ble/releases/tag/" + tag;
  }
  selectVersion();
  selection.addEventListener("change", selectVersion);
  if (!("serial" in navigator)) {
    message.textContent = "USB-Installation nur mit Chrome oder Edge auf einem Computer.";
  } else {
    await Promise.race([
      customElements.whenDefined("esp-web-install-button"),
      new Promise((_, reject) => setTimeout(() => reject(new Error("Timeout")), 10000))
    ]);
    selection.disabled = false;
    installer.hidden = false;
    message.hidden = true;
  }
} catch {
  status.textContent = "Firmwarestand nicht verfügbar";
  message.textContent = "Installer nicht vollständig geladen. Seite neu laden und Internetverbindung prüfen.";
}
