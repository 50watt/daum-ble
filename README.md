# Daum Connect

**Bewährte Technik. Neue Möglichkeiten.**

Daum Connect verbindet den **Daum 8008 TRS** mit Apple Watch, modernen Trainings-Apps und einer lokalen Weboberfläche. Dazu wird die Firmware auf einem **LEOTRO ESP32-C3 RS232 Adapter V1.1** installiert, nicht auf dem Ergometer. Das originale Cockpit bleibt voll bedienbar.

- **Apple Watch:** Leistung und Trittfrequenz aufzeichnen.
- **Apple Fitness+:** vier persönliche Wattstufen direkt am iPad oder Smartphone auswählen.
- **Trainings-Apps:** Bluetooth-Leistungsdaten (Cycling Power), Trittfrequenz (CSC), Herzfrequenz vom Daum und unterstützte FTMS-Steuerung. Neue CSC- und FTMS-Erweiterungen müssen noch am Gerät getestet werden.
- **Webinterface:** Live-Trainingswerte, Diagramm, Personen- und Programmwahl sowie Firmware-Updates.

<img src="docs/images/fitness-ipad-diagram.jpg" width="920" alt="Apple Fitness+ und Daum Connect nebeneinander auf einem iPad, mit 93 RPM, 105 W Soll und Ist sowie Trainingsverlauf">

*Apple Fitness+ auf dem iPad: Die tatsächliche Trittfrequenz (93 RPM) wird durch den Dongle vom Daum übertragen. Rechts die vier Leistungsstufen sowie der Verlauf von Leistung, Puls und Trittfrequenz. Screenshot anonymisiert, Trainingsvideo nicht sichtbar.*

**Gerätetest:** Apple Watch, Fitness+ (auch ein einstündiges Training), MyWhoosh-Kopplung sowie USB-Installation und WLAN-Einrichtung wurden am Daum 8008 TRS erfolgreich erprobt. Weitere Cockpits, Uhren und automatische FTMS-Laststeuerung sind noch nicht umfassend geprüft. Das Projekt ist ein Selbstbauprojekt, kein fertig montiertes Produkt.

## Voraussetzungen

- Daum 8008 TRS mit RS232-Anschluss.
- [LEOTRO ESP32-C3 RS232 Adapter V1.1 (TinyTronics, SKU 007406)](https://www.tinytronics.nl/en/development-boards/microcontroller-boards/with-wi-fi/esp32-c3-rs232-adapter) und ein 4,7-kΩ-Widerstand.
- Lötausrüstung, USB-C-Datenkabel und Computer mit Chrome oder Edge.
- USB-Netzteil für den Betrieb am Ergometer.
- Optional: 2,4-GHz-WLAN für das Webinterface und Firmware-Updates. Bluetooth funktioniert auch ohne WLAN.

## Installation

### 1. Adapter vorbereiten

Am stromlosen LEOTRO einen **4,7-kΩ-Widerstand zwischen DB9-Pin 2 (RXD) und Pin 7 (RTS)** einlöten.

| Vorderseite | Lötseite mit Widerstand |
|---|---|
| <img src="docs/images/leotro-front.jpg" width="240" alt="LEOTRO V1.1 Vorderseite"> | <img src="docs/images/leotro-resistor.jpg" width="240" alt="LEOTRO V1.1 mit eingelötetem 4,7-kΩ-Widerstand"> |

<img src="docs/images/leotro-rs232-pinout.webp" width="500" alt="Beschriftete Illustration: Pin 1 quadratisch, Pin 2 RXD, Pin 3 TXD, Pin 5 GND und Pin 7 RTS">

*Beschriftete Illustration der Lötseite. Pinbelegung anhand des [LEOTRO-Schaltplans V1.1](https://github.com/Leotro-Engineering/ESP32-C3-RS232-Adapter/blob/main/Hardware/Schematic_ESP32-C3_RS232_Adapter_V1.1.pdf) und der tatsächlichen Steckerorientierung prüfen.*

**Warum der Widerstand?** Das optokopplergekoppelte Cockpit benötigt eine Vorspannung auf der Empfangsleitung. Der Pull-up nutzt die von der Firmware am RTS-Ausgang erzeugte positive RS232-Spannung. Das originale Daum-Updatekabel nutzt dafür +5 V vom Cockpit-Pin 8. Dieser war am getesteten LEOTRO nicht durchkontaktiert (laut Schaltplan ein CTS-Eingang, keine Spannungsversorgung). Das Originalkabel funktioniert hier deshalb nicht; der modifizierte Dongle passt ohne separates RS232-Kabel direkt ans Cockpit.

Pin 4 frei lassen, Pin 8 nicht brücken und keine externe 5-V-Spannung auf DB9 legen. Vor dem Anschluss am Daum die RS232-Spannung am geflashten, separat per USB versorgten Adapter kontrollieren. [Elektrische Details und Quellen](docs/technik.md#hardware-und-rs232).

### 2. Firmware installieren

1. Dongle noch nicht an den Daum stecken, sondern per USB-Datenkabel mit dem Computer verbinden.
2. **[Daum Connect Web-Flasher öffnen](https://50watt.github.io/daum-ble/)** (Chrome oder Edge).
3. „Firmware installieren“ auswählen, USB-Port freigeben, Installation bestätigen.
4. Nach „Installation complete!“ den Dialog schließen.

„Erase device“ löscht alle Einstellungen. Nur für einen bewussten Werksreset oder eine vollständige Neuinstallation wählen. Bei bestehenden Installationen vorzugsweise lokal aktualisieren.

### 3. Optional: WLAN einrichten

USB angeschlossen lassen und im Web-Flasher „Zum WLAN-Setup“ wählen. WLAN auswählen, WLAN-Passwort und eigenes Web-Passwort eingeben, anschließend „WLAN-Einstellungen speichern und testen“ wählen. Nach erfolgreicher Verbindung zeigt der Flasher die lokale IP-Adresse an. Anmeldung nur mit dem selbst gewählten Web-Passwort.

Nur Bluetooth gewünscht? „WLAN überspringen“ wählen. Die Zugangsdaten bleiben lokal auf dem Dongle. Die Weboberfläche verwendet HTTP und gehört nur in ein vertrauenswürdiges lokales Netz.

[Ausführliche Installation mit Screenshots und Hotspot-Alternative](docs/bedienung.md).

### 4. Ergometer verbinden

Bei **ausgeschaltetem Daum** den USB-Stecker vom Computer trennen, Dongle direkt ans Cockpit stecken, über USB mit Strom versorgen und Daum einschalten. Das Webinterface liest Messwerte, Person und Programm automatisch ein.

<img src="docs/images/leotro-connected-usb.jpg" width="360" alt="LEOTRO direkt am Cockpit des Daum 8008 TRS mit USB-C-Stromversorgung">

Falls das Cockpit nicht startet, Stromversorgung prüfen. Im Praxistest half ein kurzer Druck auf die Reset-Taste unten am Cockpit. Für den Dauerbetrieb die offene Platine isolierend abdecken und das USB-Kabel zugentlastet führen.

## 5. Apple Watch und Apple Fitness+

Auf der Apple Watch unter **Einstellungen → Bluetooth → Gesundheitsgeräte** den Sensor `daum-xxxxxx` koppeln. In „Rad indoor“ die Trainingsansicht mit Leistung und Kadenz auswählen und das Training starten.

Für die vier Wattstufen im lokalen Webinterface **Fitness+** öffnen:

1. Persönliche Leistungsstufen einstellen (optional aus der FTP berechnen) und speichern.
2. Optional unter „Training vorbereiten · temporäre Limits“ Watt- und Pulsgrenze prüfen, „Starte Training“ wählen. Im manuellen Programm 0 sind die Leistungsstufen direkt bedienbar.
3. Easy, Moderate, Hard oder All Out antippen. Mit ±5 W bzw. ±15 W die Leistung beim Treten anpassen.

Alle angemeldeten Browser können gleichzeitig bedienen. Das Cockpit und FTMS-Apps bleiben unabhängig bedienbar. Eine automatisch regelnde FTMS-App kann manuelle Leistungsänderungen überschreiben. Keine Übernahme oder Freigabe notwendig.

Fitness+ gibt Intensitäten und Trittfrequenzen vor, steuert die Wattlast aber **nicht automatisch**. Die temporären Limits gelten für das jeweilige Training. Personen 1–4 lassen sich im Stillstand durch Antippen des Namens direkt auswählen. Das Cockpit bleibt die Quelle der Personendaten. Der Dongle liest die Profile nach der Auswahl erneut, ohne sie dauerhaft zu speichern.

[Apple Watch, FTP, Fitness+-Bedienung und andere Trainings-Apps](docs/bedienung.md#5-apple-watch-und-apple-fitness).

## Konfiguration und Updates

Im Webinterface unter **Konfiguration → Firmware-Update** nach neuen Versionen suchen, eine Firmware-Datei hochladen oder eine freigegebene ältere Version installieren. Die Suche unterbricht das Training nicht. Die Installation ist auch beim Treten möglich. Bluetooth und externe Leistungssteuerung werden vorübergehend getrennt; der RAM-Trainingsverlauf geht beim Neustart verloren. Bei Problemen bleibt der USB-Web-Flasher der Rückweg.

[Bedienung, WLAN ändern, Updates und Fehlerbehebung](docs/bedienung.md) · [Firmware-Releases](https://github.com/50watt/daum-ble/releases)

## Weiterführende Informationen

- [Technische Dokumentation, Hardwaretests, Protokoll und Diagnose](docs/technik.md)
- [LEOTRO-Hardware, Schaltplan und ESPHome-Beispiele](https://github.com/Leotro-Engineering/ESP32-C3-RS232-Adapter) (nicht die Daum-Connect-Firmware)
- [Feedback und Fehler melden](https://github.com/50watt/daum-ble/issues)
- [MIT-Lizenz](LICENSE)

Danke an die Daum-Community und die Projekte Incyclist, ergoFACE, GoldenCheetah und DaumErgoAnt. [Quellen und Danksagung](docs/technik.md#danksagung-und-quellen).
