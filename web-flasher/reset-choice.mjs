// Safety gate for the factory-reset intent. ESP Web Tools owns the actual erase choice.
const checkbox = document.getElementById("reset-settings");
const warning = document.getElementById("reset-warning");
const info = document.getElementById("reset-info");
const activate = document.querySelector('#installer [slot="activate"]');
checkbox.checked = false;
checkbox.addEventListener("change", () => {
  warning.hidden = !checkbox.checked;
  info.textContent = checkbox.checked
    ? "Werkseinstellungen angefordert. Das Löschen muss zusätzlich im ESP-Web-Tools-Dialog bestätigt werden."
    : "Standard: Einstellungen behalten. Im folgenden Installationsdialog die Option ohne Löschen auswählen.";
});
activate.addEventListener("click", event => {
  if (!checkbox.checked) return;
  if (!window.confirm("Alle Einstellungen einschließlich WLAN und Passwörtern löschen? Die Löschung muss danach auch im Installationsdialog ausgewählt werden.")) {
    event.preventDefault();
    event.stopImmediatePropagation();
  }
}, true);
