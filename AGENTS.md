# Projektregeln

- Zielhardware sind M5Stack AtomS3 Lite (ESP32-S3) und LEOTRO RS232 (ESP32-C3 V1.1).
- Arduino und NimBLE-Arduino verwenden. Abhängigkeiten in platformio.ini pflegen.
- BLE-Daten nach Bluetooth SIG Cycling Power Service kodieren.
- Änderungen klein halten und mit `pio run` prüfen.
- RS232 erst nach verifizierter Belegung und Protokollanalyse ergänzen.
- Hardwaretests und Build-Ergebnisse getrennt dokumentieren. Keine Zugangsdaten einchecken.
- Elektrische Beschaltung vor Anschluss prüfen. Schreibbefehle nur nach expliziter Bedienung, mit gültigen Cockpit-Daten und im Stillstand senden. Ausnahme: explizite Leistungswahl (0x51) über einen autorisierten FTMS-Client oder ein angemeldetes Webinterface im manuellen Programm 0 darf während des Tretens erfolgen. Im Cardio-Programm 47 sind ausschließlich explizite relative Web-Leistungsänderungen (±5/±15 W) bei frischen gültigen Messwerten zulässig (Hardwaretest mit 0.6.52 bestätigt).
- LEOTRO: nur gültige Run-Daten per BLE veröffentlichen. Keine veralteten Messwerte wiederholen.
- Kurbelereignisse sind aus der Drehzahl geschätzt. Tests für Zeitüberlauf und Unterbrechungen erhalten.
- FTMS ist im manuellen Programm für Leistung und im Cardio-Programm 47 ausschließlich für explizite Zielpulsbefehle im Stillstand freigegeben. Kein automatischer Programmwechsel. Nur ein BLE-Client darf das FTMS-Control-Point besitzen. Webzugriff bleibt unabhängig. Hardwaretests für Schreibbefehle separat dokumentieren.
- Nur tatsächlich implementierte FTMS-Funktionen bewerben.
- BLE unterstützt bis zu vier Clients (Hardwareabnahme erforderlich). FTMS-Steuerung bleibt zwischen BLE-Clients exklusiv, nicht gegenüber Webbrowsern.
- Zugangsdaten lokal per USB, über den zeitlich begrenzten Setup-Hotspot oder im authentifizierten bestehenden WLAN mit CSRF-Schutz provisionieren.
- Setup-Hotspot zeitlich begrenzen und Zugangsdaten ausschließlich lokal speichern.
- Web-Steuerung und Passwortänderung nur am lokalen WLAN mit separater Authentifizierung und CSRF-Schutz.
- Programmwechsel und Uhr-/Personenänderungen nur im Stillstand. Ausnahme: eine explizite Wattgrenzenänderung per Web darf beim Treten mit frischen gültigen Run-Daten erfolgen, ausschließlich als Watt-only-Transaktion mit frischem Profil, unveränderten übrigen Feldern und exakter 0x24-Antwort (Bewegungsstatus 0/1). Hardwaretest mit 0.6.52 bestätigt. Cockpit-Schreibvorgänge einzeln ausführen; laufende Einstellungen haben Vorrang vor FTMS-Leistungsbefehlen. Keine automatische Trainingsstartsequenz oder Personen-/Programmänderung. Ein einmaliger Cockpit-Uhrabgleich beim Dongle-Start ist ausdrücklich erlaubt, nur bei gültiger NTP-Zeit, frischen Stillstandsdaten, freiem Schreibpfad und bestätigter Cockpit-Identität. Vorher Uhr lesen, Schreibbefehle nicht wiederholen. Konfigurierbar, standardmäßig aktiv.

