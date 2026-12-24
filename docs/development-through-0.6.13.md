# Technische Dokumentation bis Version 0.6.13

Historischer Entwicklungsstand. Aktuelle Installation und Bedienung: [README](../README.md).

PlatformIO-Firmware für den Daum 8008 TRS. Der LEOTRO ESP32-C3 RS232 V1.1 liest die Cockpit-Daten und veröffentlicht Leistung und geschätzte Kurbelereignisse über den Bluetooth Cycling Power Service. Der AtomS3 Lite behält den bisherigen Simulationstest mit 120 W und 75 U/min.

## Danksagung und Protokollquellen

Diese Brücke baut auf der Vorarbeit der Daum-Community auf. Vielen Dank an die
Entwicklerinnen und Entwickler der folgenden Projekte. Ihre öffentlich
zugänglichen Implementierungen dienen als unabhängige Referenz zur
RS232-Protokollanalyse und zum Abgleich unserer eigenen Implementierung:

- **[Incyclist / devices](https://github.com/incyclist/devices)** –
  [Classic-Kommunikation](https://github.com/incyclist/devices/blob/main/src/serial/daum/classic/comms.ts)
  und [Hilfsfunktionen](https://github.com/incyclist/devices/blob/main/src/serial/daum/classic/utils.ts):
  Modellcodes, Telegrammlängen, native Steigung (0x55), Fahrradtyp (0x69)
  und Vergleich der Quittierungen.
- **[ergoFACE / daumUSB2BLE (sta-hems)](https://github.com/sta-hems/daumUSB2BLE)** –
  [Classic-Treiber](https://github.com/sta-hems/daumUSB2BLE/blob/master/USB/daumUSB.js):
  zweite unabhängige Referenz für 0x55, 0x69 und Gangsteuerung (0x53).
- **[GoldenCheetah](https://github.com/GoldenCheetah/GoldenCheetah)** –
  [Daum-Treiber](https://github.com/GoldenCheetah/GoldenCheetah/blob/master/src/Train/Daum.cpp):
  Vergleich von Classic-Run-Daten, Antwortlängen und Kommunikation.
- **[DaumErgoAnt](https://github.com/johanlovgren/DaumErgoAnt)** –
  [8008-TRS-Treiber](https://github.com/johanlovgren/DaumErgoAnt/blob/master/src/daumergo/DaumErgo8008TRS.cpp):
  Referenz für die Messdatenanbindung des 8008 TRS.

Der eigene Firmwarecode ist MIT-lizenziert. Die verlinkten Projekte behalten
ihre jeweiligen Lizenzen und Urheberrechte. Die Referenzen sind keine Aussage
über eine offizielle Unterstützung aller Cockpit-Firmwareversionen.

## LEOTRO bauen und flashen

**[USB-Web-Flasher öffnen](https://50watt.github.io/daum-ble/)** (Chrome oder Edge am Computer, LEOTRO ESP32-C3 RS232 V1.1, Entwicklungsstand). Für bestehende Installationen mit gespeicherten Einstellungen das lokale Web-Update bevorzugen.

Im Projektordner

```sh
pio run -e leotro-c3
pio run -e leotro-c3 -t upload
pio device monitor -e leotro-c3
```

Der C3 startet die Abfrage automatisch. Der USB-Monitor akzeptiert `status`, `stop` und `start` mit Zeilenende. Nach drei Fehlern wird die Abfrage für fünf Sekunden pausiert und erneut versucht. `stop` verhindert weitere Versuche bis `start` oder zum Neustart.

## Anschluss und Messung

Am getesteten LEOTRO V1.1 sind DB9-Pin 2 RX, Pin 3 TX und Pin 5 GND. Im Versuch funktionierte ein 4,7-kΩ-Widerstand zwischen Pin 2 und 7 (RTS). Die Firmware setzt GPIO0 nach dem Boot auf LOW, wodurch der SP3232 an Pin 7 positive RS232-Spannung erzeugt. Die Spannung nach dem Flashen zunächst ohne Daum prüfen. Pin 4 bleibt frei, Pin 8 wird nicht gebrückt. Den LEOTRO für den Test per USB versorgen. Geräte vor dem Stecken ausschalten. Keine 5 V auf DB9 legen.

Im Lesemodus sendet die Firmware `11` zur Adressermittlung und `40 <Adresse>` für Run-Daten bei 9600 8N1. FTMS-Schreibbefehle sind im manuellen Programm nach Kontrolle durch einen Client möglich. Die Abfrage erfolgt ungefähr einmal pro Sekunde. Nach einer gültigen Antwort wird eine BLE-Notification gesendet. Bei fehlenden Antworten werden keine alten Werte wiederholt. Eine Trainings-App kann den letzten angezeigten Wert dennoch behalten.

## Apple Watch

Unter Bluetooth in den Watch-Einstellungen nach „Daum 8008 TRS“ suchen und verbinden. Danach „Radfahren indoor“ starten. Service 0x1818 bietet Measurement 0x2A63, Feature 0x2A65 und Sensor Location 0x2A5D an. Leistung und Drehzahl stammen aus dem Cockpit. Ohne gemeldete Trittbewegung oder bei 0 U/min werden 0 W und 0 U/min gesendet. Der im Cockpit bei Stillstand angezeigte Leistungswert kann davon abweichen. Da das Cockpit keine Kurbelereigniszeit liefert, werden Kurbelzähler und Ereigniszeit aus den Drehzahlproben geschätzt. Bei Kommunikationsfehlern wird die Schätzung unterbrochen.

## Tests

```sh
for test in crank_estimator daum_classic cycling_power; do
  g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/test_$test.cpp -o /tmp/test_$test && /tmp/test_$test || exit 1
done
```

Die RS232-Kommunikation mit dem 8008 TRS wurde auf dem LEOTRO mit dynamischen Werten bestätigt. BLE vom C3 zur Watch muss noch am Gerät geprüft werden. Der frühere Apple-Watch-Test mit simulierten Werten erfolgte am AtomS3 Lite.

## AtomS3 Lite

```sh
pio run -e atoms3-lite
pio run -e atoms3-lite -t upload
```

Die Standardumgebung ist `leotro-c3`. Für den AtomS3 Lite `-e atoms3-lite` verwenden.

## Referenzen

- [LEOTRO-Schaltplan V1.1](https://github.com/Leotro-Engineering/ESP32-C3-RS232-Adapter/blob/main/Hardware/Schematic_ESP32-C3_RS232_Adapter_V1.1.pdf)
- [Daum RS232-Spezifikation](https://daum-electronic.de/wp-content/uploads/2022/02/interface_2003_offiz191203.pdf)
- [daumUSB2BLE](https://github.com/sta-hems/daumUSB2BLE/blob/master/USB/daumUSB.js) (MIT)
- [Bluetooth Cycling Power Service](https://www.bluetooth.com/specifications/specs/cycling-power-service/)

## FTMS für den LEOTRO C3

Zusätzlich zu Cycling Power (0x1818) wird Fitness Machine Service (0x1826)
angeboten. Indoor Bike Data (0x2AD2) enthält Geschwindigkeit, Trittfrequenz,
Distanz, Leistung und Trainingszeit aus den Cockpit-Daten. Puls wird nur bei
einem Wert ungleich null übertragen. Geschwindigkeit ist auf ganze km/h
begrenzt. Distanz und Zeit stammen aus dem laufenden Daum-Programm.
Training Status und Fitness Machine Status werden ebenfalls angeboten.

### Steuerung testen

FTMS ist nach einer gültigen Cockpit-Antwort im manuellen Programm automatisch
verfügbar. Die App muss Kontrolle anfordern und den Control Point abonnieren.
Schreibzugriffe verlangen eine verschlüsselte BLE-Verbindung. Nur ein Client
kann gleichzeitig steuern. Die USB-Befehle `control off` und `control on`
bleiben als Notfalloption verfügbar. Nach einem Neustart gilt wieder die
automatische Freigabe.

Unterstützt werden Request Control, Reset, Start/Resume, Stop/Pause,
Zielleistung und Indoor-Bike-Simulation. Stop/Pause und Reset werden nur bei
Stillstand an das Daum weitergegeben. Reset stoppt das Programm und setzt den
lokalen Steuerzustand zurück. Die Leistung wird seit 0.6.13 im für die erkannten 8008-TRS-Modelle
dokumentierten Bereich 25–800 W in 5-W-Schritten gesteuert. Ein bestätigtes
persönliches Wattlimit wird zusätzlich berücksichtigt. Simulation berechnet
aus der Cockpit-Geschwindigkeit, Steigung, Wind, Widerstandsparametern und
dem gelesenen Körpergewicht plus angenommenen 10 kg Fahrrad eine Näherung.
Ohne gültiges Körpergewicht bleibt der deutlich gekennzeichnete Ersatzwert
von 80 kg Systemmasse erhalten. Die Last wird über Set_Watt nachgeführt.
Diese Simulation ist wegen der groben Geschwindigkeit und Modellannahmen
ungefähr. Widerstandsstufen, Pulsregelung und andere optionale Zielarten
werden nicht als unterstützt gemeldet.

**Wichtig** Die Steuerung wurde nur kompiliert und mit Host-Tests geprüft.
Die Reaktion des echten Cockpits auf Set_Watt, Start und Stop sowie die
Kompatibilität mit Trainings-Apps sind noch zu testen. Zunächst mit niedriger
Last und am Cockpit bleiben. Beim Abschalten der Freigabe, bei BLE-Abbruch
oder Kommunikationsfehler kann die zuletzt gesetzte Last am Daum bestehen
bleiben. Die Last am Cockpit prüfen und bei Bedarf dort reduzieren.
Ein bereits gesendeter Befehl lässt sich nicht zurücknehmen.

### Bluetooth-Diagnose

Im seriellen Monitor zeigt `ble` den Advertising-Zustand und die Anzahl
verbundener Geräte. `advertise` versucht Advertising erneut zu starten.
Beim Start wird `BLE advertising start=1` erwartet. Für einen unabhängigen
Scan eignet sich eine BLE-Scanner-App auf dem iPhone. Eine bestehende Verbindung zu einem anderen Telefon oder einer App
vor dem Watch-Test trennen. Die Watch unter Einstellungen > Bluetooth prüfen und
anschließend Indoor-Radtraining starten.

Die FTMS-Erweiterung ist auf realer Hardware noch nicht geprüft. Die
Cycling-Power-Simulation am AtomS3 bleibt unverändert.

### Zusätzlicher Host-Test

```sh
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/test_ftms.cpp -o /tmp/test_ftms && /tmp/test_ftms
```

[Bluetooth SIG Fitness Machine Service](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0-1/)

## Zwei BLE-Clients und WLAN-Updates

Der LEOTRO erlaubt bis zu zwei gleichzeitige BLE-Verbindungen. Nach der ersten
Verbindung startet er Advertising erneut. Beide Clients können abonnierte
Cycling-Power- und FTMS-Messwerte erhalten. Die FTMS-Steuerung hat weiterhin
nur einen Besitzer. Beim Trennen dieses Besitzers muss eine App die Kontrolle
erneut anfordern.
Beim Trennen eines reinen Mess-Clients bleibt die Steuerung des anderen
erhalten. Die tatsächliche Kombination Watch und Incyclist ist noch am Gerät
zu testen.

### WLAN und optional OTA per USB einrichten

Zuerst diese Firmware per USB flashen. Im PlatformIO-Monitor die folgenden
Befehle einzeln mit Enter senden und die Platzhalter ersetzen. Die Eingaben
enthalten Zugangsdaten. Sie werden im lokalen NVS des ESP32 gespeichert.
Das Terminal kann die Eingabe anzeigen. Keine Logs davon veröffentlichen.

```text
wifi ssid DEIN_WLAN
wifi pass DEIN_WLAN_PASSWORT
ota pass EIN_EIGENES_LANGES_OTA_PASSWORT
wifi on
wifi status
```

WLAN-Passwort mindestens 8 Zeichen. Die Zeile ota pass ist optional. OTA startet erst mit einem eigenen Passwort mit mindestens 12 Zeichen.
Der ESP32-C3 benötigt ein 2,4-GHz-WLAN. `wifi status` zeigt nach Verbindung
die IP-Adresse. `wifi off` deaktiviert WLAN und OTA auch nach Neustart.
Nach Änderung der Zugangsdaten `wifi off` und `wifi on` ausführen.
Die Zugangsdaten werden nicht in Git gespeichert. NVS ist ohne zusätzliche
Flash-Verschlüsselung für Personen mit physischem Zugriff lesbar.

### Per WLAN aktualisieren

PC und LEOTRO müssen sich im erreichbaren, vertrauenswürdigen lokalen Netz
befinden. Im Projektordner in PowerShell bauen und hochladen. Die IP ersetzen.

```powershell
& "$HOME\.platformio\penv\Scripts\pio.exe" run -e leotro-c3
py -3 scripts/upload_ota.py 192.168.1.123
```

Das Skript fragt das OTA-Passwort verdeckt ab. Es verwendet das mit PlatformIO
installierte Arduino-ESP32-Tool `espota.py`. Eine lokale Firewall muss die
Verbindung vom ESP32 zum PC erlauben. ArduinoOTA authentifiziert den Upload,
verschlüsselt das Firmware-Image aber nicht. Keine Portweiterleitung aus dem
Internet einrichten.

Während eines Updates wird die Daum-Abfrage gestoppt und die Steuerung
gesperrt. Eine bereits am Cockpit eingestellte Last bleibt möglicherweise
bestehen. Vor dem Update Training beenden und Last am Cockpit prüfen. Bei
erfolgreichem Update startet der ESP32 neu. Bei einem Fehler kann `start`
die Abfrage wieder aktivieren. USB bleibt der Wiederherstellungsweg.

## WLAN über den Setup-Hotspot einrichten

Ohne gespeicherte WLAN-Konfiguration oder Web-Passwort öffnet der LEOTRO beim
Start für zehn Minuten den Hotspot `Daum-Setup-XXXXXX`. Bei jeder Öffnung wird ein zufälliges 16-stelliges Passwort erzeugt. Der Web-Flasher zeigt es nach dem Flashen über USB an.
Mit `portal on` lässt sich der Hotspot im USB-Monitor erneut öffnen.
`portal info` zeigt die Daten, `portal off` schließt ihn.

1. Am iPad unter Einstellungen → WLAN mit `Daum-Setup-XXXXXX` verbinden.
2. In Safari `http://192.168.4.1/` öffnen.
3. Das Heim-WLAN aus der Liste auswählen. Der C3 unterstützt 2,4 GHz.
   Für ein verstecktes Netz „Andere SSID …“ auswählen.
4. Zum Passwortfeld wechseln und das WLAN-Passwort eingeben. Mit Tab lässt
   sich vom Auswahlfeld zum Passwortfeld wechseln.
5. „Speichern und verbinden“ wählen. Die Firmware prüft die Verbindung.
   Bei Erfolg und gespeichertem Web-Passwort schließt der Hotspot nach
   15 Sekunden automatisch. Bei einem Fehler bleibt er für einen neuen
   Versuch offen. Danach das iPad wieder
   mit dem Heim-WLAN verbinden.

OTA ist optional. Unter „OTA später aktivieren“ kann ein eigenes Passwort
mit mindestens zwölf Zeichen gespeichert werden. Alternativ im USB-Monitor
`ota pass DEIN_EIGENES_LANGES_PASSWORT` eingeben. OTA startet bei bestehender
WLAN-Verbindung, sobald ein gültiges Passwort gespeichert ist.

Der Hotspot ist zeitlich begrenzt und erlaubt nur einen Client. Den Hotspot nur in vertrauenswürdiger Umgebung öffnen.
Zugangsdaten werden im lokalen NVS gespeichert. Die Einrichtungsseite nutzt
HTTP innerhalb des WLANs. Bildschirmaufnahmen der Einrichtung vertraulich
behandeln.

### Status im Heimnetz

Bei bestehender WLAN-Verbindung ist die schreibgeschützte Statusseite unter
`http://<WLAN-IP>/` erreichbar, beispielsweise `http://192.168.1.123/`.
Sie zeigt BLE-Verbindungen, Advertising und OTA-Status. Die WLAN-Einrichtung
bleibt auf den Setup-Hotspot beschränkt. HTTP muss zwischen Client und
WLAN-IP im lokalen Netz erlaubt sein. Bei getrennten VLANs die Firewall
gezielt prüfen.

### BLE-Suche am iPad prüfen

Watch und iPad verbinden sich jeweils direkt per BLE mit dem LEOTRO.
Incyclist muss in den iPad-Einstellungen Bluetooth-Zugriff haben.
Die Suche in der App starten. Die Firmware bietet bis zu zwei Verbindungen.
Für die Fehlersuche zunächst die Watch-Verbindung trennen.

Im USB-Monitor `ble` eingeben. Die Ausgabe enthält Advertising-Status,
Verbindungszahl und die vorbereiteten Advertising-Bytes. Bei zwei verbundenen
Clients ist Advertising aus. Ein unabhängiger BLE-Scanner wie nRF Connect
kann zeigen, ob „Daum 8008 TRS“ und die Services 0x1818 und 0x1826 sichtbar
sind. Die Anzeige im Scanner und die Erkennung in Incyclist getrennt prüfen.
Der Name wird im primären Advertising-Paket übertragen. Falls Advertising
bei freiem Platz stoppt, versucht die Firmware es erneut zu starten.
Die tatsächliche Erkennung am iPad muss am Gerät geprüft werden.



## Web-Steuerung

Die Statusseite im Heimnetz bietet den Link „Steuerung“. Die Steuerung ist
nur über die lokale WLAN-IP erreichbar und wird nach jedem Neustart
deaktiviert. Fehlt das Web-Passwort, öffnet der LEOTRO beim Start automatisch den
Setup-Hotspot `Daum-Setup-XXXXXX` für maximal zehn Minuten, auch bei bereits
eingerichtetem Heim-WLAN. Mit dem über USB angezeigten zufälligen Passwort verbinden und
`http://192.168.4.1/` in Safari öffnen. Unter „Web-Steuerung einrichten“
ein eigenes Passwort zweimal eingeben und speichern. Es muss 12 bis 64 Bytes
lang sein. Der Hotspot schließt 15 Sekunden nach erfolgreicher Einrichtung,
sobald auch die Heim-WLAN-Verbindung besteht. Falls die Zeit abläuft,
das Gerät neu starten. Das Setup-Passwort wird bei jeder Öffnung zufällig gewählt,
daher die Ersteinrichtung in einer vertrauenswürdigen Umgebung vornehmen.

Der Benutzername im Browser lautet `daum`. Das Passwort kann später unter
`/config` angemeldet geändert werden. Als Notfallweg bleibt im USB-Monitor
`web pass <eigenes-langes-Passwort>` verfügbar. Das Passwort wird im lokalen
NVS gespeichert. Die Verbindung nutzt HTTP mit Basic Authentication und ist
nicht transportverschlüsselt. Nur in einem vertrauenswürdigen, geschützten
LAN verwenden. Keine Portweiterleitung einrichten.

1. `http://<WLAN-IP>/` öffnen und als `daum` anmelden. Die Trainingsseite
   zeigt Live-Werte und die Programmauswahl. `/config` enthält Bluetooth,
   Cockpit-Diagnose, WLAN, Passwort und Firmware-Update. `/control` bleibt
   als bisheriger Einstieg zur Trainingsseite erreichbar.
2. Im Stillstand ein Programm anhand der Anzeige und Beschreibung auswählen
   und einmal „Programm wechseln“ drücken. Die interne Nummer wird nicht
   angezeigt. Bei einer bestehenden FTMS-Steuerung wird deren Kontrolle
   entzogen. Die App muss sie bei Bedarf erneut anfordern.
3. Der C3 sendet Set_Prog einmalig und prüft Antwort und nachfolgende
   Cockpit-Daten. Nur freigeschaltete Programme sind nutzbar. Es wird kein
   automatischer Startbefehl gesendet.
4. Für FTMS das manuelle Programm wählen. Die automatische Freigabe gilt
   bei frischen Daten und innerhalb der lokalen Lastgrenzen.

Nach einem Fehler den tatsächlichen Cockpit-Zustand prüfen. Das Entziehen
der Kontrolle setzt eine bereits eingestellte Last nicht zurück.
Programmwechsel und FTMS-Schreibzugriffe am echten Cockpit prüfen.

Die Programmauswahl zeigt die Kennzeichen aus der Programmübersicht der
[8008-TRS-Anleitung](https://daum-electronic.de/wp-content/uploads/2022/02/TRS_8008.pdf)
soweit verfügbar. Für nummerierte Wattprofile wird ein allgemeines
Profilsymbol verwendet. Die Kennzeichen unterscheiden die Programmgruppen,
die Namen und Beschreibungen die einzelnen Programme.

Die Programmauswahl folgt Set_Prog auf Seite 7 der
[Daum-Schnittstellenbeschreibung](https://daum-electronic.de/wp-content/uploads/2022/02/interface_2003_offiz191203.pdf).
Die Firmware erlaubt den Wechsel bei frischen Daten und Stillstand.
Eine bestehende FTMS-Steuerung wird vor dem Wechsel entzogen.



### WLAN über die Web-Steuerung ändern

Unter `http://<WLAN-IP>/` mit Benutzer `daum` anmelden und
„WLAN-Setup öffnen“ wählen. Die Seite zeigt den Hotspot-Namen und ein
zufälliges Passwort. Mit diesem Hotspot verbinden und
`http://192.168.4.1/` öffnen. WLAN aus der Liste auswählen, Passwort
eingeben und speichern. Die Einrichtungsseite zeigt nach erfolgreicher
Verbindung die neue IP. Anschließend wieder mit dem Heim-WLAN verbinden.
Der Hotspot schließt nach erfolgreicher Einrichtung automatisch oder
spätestens nach zehn Minuten. Bei fehlgeschlagener Verbindung versucht
die Firmware, das bisherige WLAN wiederherzustellen.

Für diese Funktion muss die neue Firmware zunächst installiert werden.
Die geschützte Steuerung setzt ein eingerichtetes Web-Passwort voraus.
HTTP und Basic Authentication nur im vertrauenswürdigen LAN verwenden.


## Live-Dashboard und Web-Update

Unter `http://<WLAN-IP>/` mit Benutzer `daum` anmelden. Das Dashboard
aktualisiert Leistung, Trittfrequenz, Puls und Geschwindigkeit alle zwei
Sekunden. Fehlende oder veraltete Cockpit-Daten erscheinen als Strich.
Puls ohne Messwert wird ebenfalls als Strich angezeigt. Die Werte stammen aus
dem Daum, Leistung und Drehzahl werden bei Stillstand als null angezeigt.

Der Bluetooth-Bereich zeigt Advertising, verbundene Clients, Kapazität sowie
Verbindungs- und Trennzähler seit dem Neustart. Bei einer Trennung wird der
NimBLE-Grund als Zahl angezeigt. Bei zwei verbundenen Clients wird nicht
weiter geworben. Auf dem iPad in der Trainings-App suchen und deren
Bluetooth-Berechtigung prüfen. Für einen unabhängigen Scan kann nRF Connect
verwendet werden.

### Firmware im Browser installieren

1. Im Projekt `pio run -e leotro-c3` ausführen.
2. Training beenden und die Trainings-App trennen.
3. Unter `/config` „Firmware per Web aktualisieren“ öffnen.
4. `.pio/build/leotro-c3/firmware.bin` auswählen, Neustart bestätigen und
   hochladen. Nur eine vertrauenswürdige Firmware für dieses Board verwenden.
5. Neustart abwarten und die Seite erneut öffnen.

Der Upload benötigt die Web-Anmeldung und einen CSRF-Token. Er verwendet
den inaktiven OTA-Slot. Die Firmware prüft das Image beim Abschluss.
Bei einem abgebrochenen Upload wird das lesende Polling wieder aufgenommen,
sofern es vorher aktiviert war. Eine neue FTMS-Steuerung muss erneut
angefordert werden.
Der Web-Upload ist unabhängig vom Passwort für ArduinoOTA. HTTP ist unverschlüsselt,
daher nur im vertrauenswürdigen LAN nutzen. Bei fehlgeschlagenem Start bleibt
USB als Wiederherstellungsweg. Die Webfunktion muss zunächst einmal per USB
oder über bereits funktionierendes ArduinoOTA installiert werden.

Build-Prüfung und Hardwareprüfung getrennt behandeln. BLE-Erkennung am iPad
und Web-Upload müssen am echten LEOTRO verifiziert werden.

## Cockpit-Diagnose und Programmkatalog

Unter `/` zeigt die Live-Ansicht zusätzlich Gang, Distanz, Trainingszeit,
Person, Arbeit und Pulsstatus. Die Werte stammen aus Run_Daten (0x40/0x41).
Fehlende reale Arbeit bei 17-Byte-Antworten wird als unbekannt angezeigt.

„Cockpit-Daten lesen“ fragt Version (0x10), Seriennummer und Typ (0x73),
Innentemperatur (0x32), Sprache (0x61), Uhrzeit (0x63) und Datum (0x65) ab.
Die Temperatur ist laut Dokumentation möglicherweise nicht aktiviert.
Ausbleibende Antworten werden als nicht verfügbar angezeigt. Die Abfragen
laufen einzeln zwischen den normalen Polls und werden bei Trainingsbeginn
abgebrochen. Lesende Abfragen erfordern Stillstand und aktuelle Cockpit-Daten.

Die Personendaten (0x74) werden für die aktuell gewählte Person in sechs
16-Byte-Blöcken gelesen. Die Anzeige nimmt eine Little-Endian-Struktur mit 2-Byte-
Ausrichtung gemäß der 16-Bit-C-Umgebung des Anhangs an. Diese ergibt 96 Bytes.
Ausrichtung, Feldbedeutung und Einheiten sind am 8008 TRS noch zu verifizieren. Werte mit „Rohwert“ sind vorläufig.
Einzelne Rohblöcke von 0x74 und 0x75 können separat gelesen werden. Die
Blockgrenzen sind aus den dokumentierten Strukturgrößen abgeleitet und
nicht am Gerät bestätigt. Die Diagnose selbst verändert keine Personen.

Der Programmkatalog enthält die dokumentierten Nummern 0–73 und 77–79 mit
Kurzbeschreibung. 74–76 sind nicht beschrieben. Welche Programme auf dem
konkreten Cockpit freigeschaltet sind, lässt sich über die dokumentierte
Schnittstelle nicht abfragen. Die Auswahl verlangt Stillstand und frische Daten. Eine bestehende
FTMS-Steuerung wird entzogen. Anschließend wird die tatsächliche
Programmnummer über Run_Daten überprüft. Programme können Trainingszustand
zurücksetzen und Belastungsvorgaben ändern.

Quellen:
- [Daum RS232-Schnittstellenbeschreibung 2003](https://daum-electronic.de/wp-content/uploads/2022/02/interface_2003_offiz191203.pdf)
- [Bedienungsanleitung 8008 TRS](https://daum-electronic.de/wp-content/uploads/2022/02/TRS_8008.pdf)

## Firmware und Bluetooth-Ereignisse

Die Steuerungsseite zeigt die Firmware-Version und die Build-Zeit des Compilers.
Unter Bluetooth erscheinen die letzten acht Trennungen seit dem Neustart mit
NimBLE-Code und, soweit zuordenbar, einem deutschen Grund. Die Historie liegt
im RAM und geht beim Neustart verloren. Bei verbundenem WLAN synchronisiert
SNTP die Uhr über at.pool.ntp.org und pool.ntp.org. Die Anzeige verwendet
Europe/Vienna. Ohne synchronisierte Uhr wird die Zeit seit dem Start angezeigt.
Nach erfolgreicher Synchronisierung können frühere Ereignisse desselben
Starts zeitlich eingeordnet werden. Unbekannte Codes bleiben als Zahl sichtbar.

## Version 0.6.3 – Cockpit-Einstellungen

Die Konfiguration bietet manuelles Setzen von Datum und Uhrzeit sowie das
Einsetzen der lokalen Browserzeit oder der synchronisierten Dongle-Zeit
(Europe/Vienna). Die Uhr wird über zwei separate Befehle gesetzt. Bei einem
Abbruch kann das Datum bereits geändert sein. Die Cockpit-Diagnose liest die
Werte anschließend erneut. Ohne erfolgreiche Zeitsynchronisation ist die
Dongle-Zeit nicht verfügbar.

Für die vier Personenplätze lassen sich Namen im Dongle speichern. Das
Cockpit-Protokoll überträgt keine Namen. Die Namen bleiben auch nach einem
Neustart erhalten. Das Personen-Setup enthält die dokumentierten Parameter
für Set_Person. Zuerst lokal speichern, anschließend die Person ausdrücklich
am Daum wählen. Dabei werden die gespeicherten Parameter an das Cockpit
übertragen. Unbekannte Werte vor der Übernahme am Cockpit prüfen. Die
Quittierung bestätigt den Empfang, die tatsächlich übernommenen Werte müssen
am Cockpit geprüft werden. Der Schreibvorgang erfordert Stillstand, frische
Cockpit-Daten und keinen aktiven FTMS-Steuerclient.

Die Chiptemperatur stammt vom internen ESP32-Sensor und ist keine
Umgebungstemperatur. Bei fehlendem Messwert erscheint ein Strich. Sie wird
alle zehn Sekunden gelesen. Der Web-Firmware-Upload benötigt keine zusätzliche
Bestätigungs-Checkbox. Der Schutz gegen Upload bei aktiver Steuerung oder
erkanntem Training bleibt bestehen.

Der Code für Webansicht, Aktionen, Einstellungen, RS232-Transport,
Diagnose und FTMS liegt in getrennten internen Headern unter `src/`.
Standardumgebung für PlatformIO ist `leotro-c3`.

### Prüfung am Gerät

Nach dem Update zuerst Uhr und Person am Cockpit ablesen. Beim Übertragen
von Personeneinstellungen werden vorhandene Werte des gewählten Platzes
möglicherweise überschrieben. Das Profil vorher vollständig am Cockpit
prüfen. Die Hardwareprüfung der neuen Schreibbefehle steht noch aus.

Die Stromaufnahme des gesamten LEOTRO-Boards hängt unter anderem von
WLAN, BLE, Spannungsregler und RS232-Treiber ab. Sie wurde hier nicht
gemessen. Für die Versorgung ist eine Messung am 5-V-Eingang unter
gleichzeitigem WLAN- und BLE-Betrieb sinnvoll.

### Kurze Build-Ausgabe auf Synology

Mit `sh scripts/build_summary.sh` bleibt das vollständige Build-Log unter
`.pio/build-summary.log`. Im Terminal erscheinen nur Ergebnis und bei Fehlern
die letzten relevanten Meldungen. Im Docker-Container muss PlatformIO als
`pio` verfügbar sein. Das Projektverzeichnis und das PlatformIO-Core-Volume
sollten zwischen den Container-Aufrufen erhalten bleiben.

Ein wiederverwendbares Build-Image vermeidet die erneute Installation von
PlatformIO. Auf Synology einmalig aus dem Projektverzeichnis ausführen.

```sh
sudo docker build -t daum-platformio:6.2.0 - < scripts/Dockerfile.platformio
```

Danach für jeden Build.

```sh
sudo docker run --rm \
  -v "$PWD:/project" \
  -v daum-platformio:/root/.platformio \
  -w /project daum-platformio:6.2.0 sh scripts/build_summary.sh
```

Das Projektverzeichnis enthält den inkrementellen Build unter `.pio`.
Das benannte Volume erhält die PlatformIO-Pakete. Das Image wird nach
Änderungen an der Dockerfile erneut gebaut.

Das Image und das Build-Skript deaktivieren die optionale PlatformIO-Telemetrie.
Für die erstmalige Installation von Plattform und Bibliotheken wird weiterhin
Zugriff auf die PlatformIO-Paketquellen benötigt.

## Version 0.6.4 – Live-Anzeige und Verbindungsdiagnose

Training und Konfiguration zeigen die zuletzt empfangenen, aktuellen Cockpit-Werte auch bei aktiver FTMS-Steuerung. Die Anzeige „Via App gesteuert“ erscheint, sobald ein BLE-Client die FTMS-Steuerung angefordert und erhalten hat. Lesende Cockpit-Diagnosen sind im Stillstand auch mit einem Steuerclient möglich.

Unter Konfiguration → Bluetooth stehen die verbundenen BLE-Adressen und die Möglichkeit, einzelne Verbindungen zu trennen. Eine BLE-Adresse identifiziert nicht zuverlässig das Gerätemodell oder die App. Adressen können sich ändern. Apps können sich erneut verbinden. Das Trennen ändert die zuletzt am Cockpit eingestellte Last nicht.

Unter RS232-Diagnose werden der letzte Verbindungsfehler und gegebenenfalls der fehlerhafte Empfangsframe angezeigt. Ohne aktuelle Daten und ohne FTMS-Steuerbesitzer kann die RS232-Verbindung neu gestartet werden. Ein erfolgreicher Neustart der Verbindung setzt funktionierende Verkabelung und ein antwortendes Cockpit voraus.

## Version 0.6.5 – Statusbyte des 8008 TRS

Ein am Cockpit beobachtetes Run_Daten-Telegramm mit Status 0xC1 wurde bisher
verworfen. Bit 6 wird nun akzeptiert. Seine Bedeutung ist noch ungeklärt.
Die Interpretation von Bit 0 und Bit 7 bleibt unverändert. Ein Regressionstest
enthält das aufgezeichnete 19-Byte-Telegramm. Die Prüfung am Cockpit steht aus.

## Version 0.6.6 – Personenwerte

Die bisherige Anzeige ignorierte mögliche Füllbytes der C-Struktur. Die neue
Auswertung nimmt 2-Byte-Ausrichtung an und berücksichtigt die verschachtelten
Strukturen. Diese Annahme ergibt 96 Bytes. Die Dokumentation nennt die Typgrößen,
aber keine verbindliche Ausrichtung. Unter Personendaten sind die 96 Rohbytes
zur Prüfung am Cockpit einsehbar. Der Layout-Test verwendet synthetische Daten.

Test der Anzeige-Logik: `node tests/test_person_layout.cjs`.

## Version 0.6.7 – Personenwerte und Einheiten

Die Anzeige interpretiert die zuletzt aufgezeichneten Geschwindigkeitsmittelwerte
mit Faktor 0,1 km/h, Zeit mit 10 Sekunden je Einheit und Distanz in Metern.
Höchstgeschwindigkeit wird als km/h, BMI mit Faktor 0,1 und Gesamtdistanz als Meter
angezeigt. Diese Einheiten sind vorläufig. Die Plausibilitätsprüfung vergleicht
Durchschnittstempo mit Distanz und Zeit. Sie prüft keine unabhängige Cockpitanzeige.
Leistung, Arbeit und Coaching-Werte bleiben bei ungeklärter Skalierung Rohwerte.
Die 96 Bytes bleiben für weitere Vergleiche sichtbar.

Test der Anzeige-Logik: `node tests/test_person_layout.cjs`.

## Version 0.6.8 – Personenprofil und Programmkennzeichen

Unter Konfiguration → Cockpit-Diagnose lassen sich die Daten der gewählten Person
lesen. Die zwölf Bytes ab Offset 8 werden entsprechend den Set_Person-Feldern
interpretiert. Diese Zuordnung passt zum beobachteten 8008-Datensatz und muss
mit den Cockpit-Einstellungen verglichen werden. Körperfett wird in halben
Prozentpunkten, die Leistungsgrenze in 5-W-Schritten interpretiert.
Zeit- und Distanzgrenze bleiben Daum-Werte bis zur Prüfung am Gerät.

Unter Personen den passenden Platz öffnen und „Gelesene Werte übernehmen“
anklicken. Erst „Am Daum übertragen“ sendet das gesamte Profil. Die Übertragung
prüft Person, Stillstand, Steuerstatus und den zuletzt gelesenen Profilstand.
Nach der Quittierung erneut lesen und mit dem Cockpit vergleichen. Namen werden
weiterhin nur lokal auf dem Dongle gespeichert. Die Profildaten werden bei diesem
Ablauf nicht dauerhaft auf dem Dongle gespeichert.

Programmkennzeichen folgen der Übersicht der 8008-TRS-Anleitung auf Seite 25.
Mehrere Programme teilen sich ein Kennzeichen. Die RS232-Nummer bleibt intern
für die Auswahl erforderlich. Die Datenzuordnung ist am Cockpit zu prüfen.



## Version 0.6.9 – Kompakte Konfiguration

Die Konfiguration liest Cockpit-Uhr und das Profil der am Cockpit gewählten
Person beim Öffnen im Stillstand. Das Stiftsymbol öffnet den Editor mit den
gelesenen Werten. Änderungen werden erst mit „Am Daum übertragen“ gesendet.
Bei unvollständiger Antwort lässt sich die Abfrage wiederholen. Die Leseabfrage
kann bei verbundener FTMS-App im Stillstand erfolgen. Schreiben bleibt an die
bisherigen Bedingungen gebunden.

Der Leistungsverlauf auf der Trainingsseite zeigt bis zu fünf Minuten der
während des Seitenbesuchs empfangenen Werte. Er wird im Browser gehalten und
stellt keinen aus dem Cockpit ausgelesenen Programmverlauf dar.

## Automatisierte Builds (GitHub Actions)

[![Firmware CI](https://github.com/50watt/daum-ble/actions/workflows/firmware-ci.yml/badge.svg)](https://github.com/50watt/daum-ble/actions/workflows/firmware-ci.yml)

Der Workflow prüft alle Hosttests (C++17 und JavaScript) und baut beide
PlatformIO-Umgebungen `leotro-c3` und `atoms3-lite`. Bei erfolgreichen
Builds aus `main` sind die beiden getrennten Firmware-Artefakte unter
[Actions](https://github.com/50watt/daum-ble/actions) für 14 Tage verfügbar.
Sie enthalten Firmware, Bootloader, Partitionstabelle, `boot_app0.bin`,
Commit-/Paketinformationen und SHA-256-Prüfsummen. Die Board-Varianten nicht
verwechseln. Die Artefakte sind Entwicklungsbuilds, keine freigegebenen Releases.
Hardwaretests sind separat erforderlich.
Die Build-Zeit wird in die Firmware kompiliert, daher müssen wiederholte Builds
nicht byteidentisch sein.

## Version 0.6.10 – USB-Web-Flasher

Der [Web-Flasher](https://50watt.github.io/daum-ble/) veröffentlicht erfolgreiche
CI-Builds von `main` für den LEOTRO über GitHub Pages. ESP Web Tools installiert
Bootloader, Partitionstabelle, Boot-App und Firmware getrennt per Web Serial.
Das Setup-Passwort wird lokal über USB gelesen. Die separate Setup-Seite lädt
keine externen Skripte und überträgt keine seriellen Daten. Sie öffnet bei Bedarf
den Hotspot erneut. Den USB-Web-Flasher nur bei beendetem Training und vom
Cockpit getrennt verwenden. Die Erstinstallation kann bestehende Einstellungen
löschen, für Updates das lokale Web-Update verwenden. Der Browser muss Web
Serial unterstützen (z.B. Chrome/Edge auf einem Computer). Die Einrichtung
über den danach geöffneten Hotspot ist auch am iPad möglich. Der komplette
Flash- und Setup-Ablauf muss am realen Board noch getestet werden.

## Lizenz

Der eigene Projektcode steht unter der [MIT-Lizenz](../LICENSE). Externe Bibliotheken und referenzierte Projekte unterliegen ihren jeweiligen Lizenzen.

## Version 0.6.11 – RS232 Hardening (Entwicklungsstand)

Nach der Adressermittlung liest der Dongle die Cockpit-Identität (0x73)
automatisch. Die aktuell zugeordneten TRS-Typcodes 0x2A, 0x64 und 0xA0 erwarten
19-Byte-Run-Daten. Diese Zuordnung folgt den referenzierten Classic-Treibern,
nicht einem Hardwaretest aller Modelle. Andere oder nicht antwortende
Cockpits bleiben im Lesemodus. Der ältere 17-Byte-Decoder bleibt für solche
Geräte verfügbar. Die RS232-Diagnose zeigt den Typcode und die Telegrammlänge.
Die Typcode-Zuordnung am konkreten 8008 TRS muss überprüft werden. Die Apple
Watch kann weiterhin gültige Messdaten erhalten, auch ohne Schreibfreigabe.

Alle plausiblen Telegramme werden hinsichtlich Programm, Person,
Geschwindigkeit, Leistung, Trittfrequenz, Puls und Gang geprüft. Die bereits
beobachteten Statusbits und der Pulsstatus-Rohwert bleiben erhalten.
Unvollständige Antworten auf bekannte Befehle warten bis zum Antwort-Timeout
(1,5 s). Nach Fehlern wird die Schnittstelle 1,1 s zur Entgegennahme verspäteter
Daten gesperrt. Kein Schreibbefehl wird automatisch erneut gesendet. Bei einem
Verbindungsfehler geht die FTMS-Steuerberechtigung verloren. Die tatsächliche
Last am Cockpit kann dabei bestehen bleiben.

Personenänderungen benötigen ein innerhalb von fünf Minuten gelesenes Profil.
Vor dem Schreiben werden die aktuelle Person und beide Parameterblöcke
(0x74, Blöcke 0/1) erneut geprüft. Bei Abweichung wird abgebrochen, ohne das
Profil zu schreiben. Die Quittierung muss alle zwölf Parameter unverändert
bestätigen. Anschließend werden die Parameter und die Person erneut geprüft.
Bei fehlender oder abweichender Quittierung erfolgt keine Wiederholung,
sondern eine erneute lesende Diagnose, sofern die gleiche Person im Stillstand
verfügbar ist. Eine gleichzeitige manuelle Bedienung des Cockpits kann das
Protokoll nicht atomar ausschließen. Während der Übertragung nicht am Cockpit
umstellen. Andere Personen müssen weiterhin am Cockpit gewählt werden.
Die alternative gespeicherte Profilübertragung auf einen anderen Platz ist
gesperrt. Das Programmfeld im Personenprofil wird vorläufig als Startprogramm
bezeichnet. Seine konkrete Bedeutung am Cockpit ist noch zu bestätigen.

Die FTMS-Steuerung unterscheidet Start, Pause, Fortsetzen und Stop. Ein Start
bei bereits vorhandenem Trainingsfortschritt verbindet den Client mit dem
laufenden manuellen Training, ohne einen neuen Startbefehl zu senden. Pause
ist bei Stillstand ein lokaler Steuerzustand und sendet weder Stop noch Reset
an das Cockpit. Ein Fortsetzen setzt keine Cockpit-Zähler zurück. Die Last
am Gerät kann bei Pause unverändert bleiben. Eine Reset-Anfrage mit
vorhandenem Trainingsfortschritt wird abgelehnt: Der Daum-Reset ist nicht als
FTMS-Reset verifiziert. Nach ausdrücklich bestätigtem Stop ist ein neuer
Start möglich, der das Cockpit zurücksetzen kann. Alle Zustandsübergänge
sind am Gerät zu prüfen.

Unter Cockpit-Diagnose kann in den bekannten Streckenprogrammen 39–41 und
52–72 bei Stillstand, erkanntem TRS-Cockpit und ohne FTMS-Besitzer ein Gang
von 1–28 ausdrücklich über 0x53 gesetzt werden. Die Antwort und die
nachfolgenden Run-Daten müssen den Gang bestätigen. Der berechnete
Geschwindigkeitswert aus Trittfrequenz, Gangübersetzung und 2,10 m Umfang
erscheint nur als Schätzung, nicht als BLE- oder Steuerungswert.
Die undokumentierten Befehle 0x55 (Steigung) und 0x69 (Fahrradtyp) sind
in 0.6.11 zunächst als Offline-Encoder vorbereitet. Seit 0.6.12
sind sie auch über die lokale WebUI im Stillstand nutzbar (siehe unten).
In 0.6.11 blieb die damalige lokale 200-W-Grenze unverändert. Seit 0.6.13 gilt der dokumentierte Gerätebereich.

Vergleichsquellen:
- [Incyclist Classic – Kommunikation](https://github.com/incyclist/devices/blob/main/src/serial/daum/classic/comms.ts)
- [Incyclist Classic – Modellcodes](https://github.com/incyclist/devices/blob/main/src/serial/daum/classic/utils.ts)
- [GoldenCheetah – Daum](https://github.com/GoldenCheetah/GoldenCheetah/blob/master/src/Train/Daum.cpp)
- [ergoFACE – Daum Classic](https://github.com/sta-hems/daumUSB2BLE/blob/master/USB/daumUSB.js)
- [DaumErgoAnt – 8008 TRS](https://github.com/johanlovgren/DaumErgoAnt/blob/master/src/daumergo/DaumErgo8008TRS.cpp)

Hardware-Abnahme: zunächst reine Messdaten und Cockpit-Typ prüfen. Danach
mit niedriger Last und beendeter App-Steuerung jeweils einen einzelnen
Schreibvorgang prüfen. Nicht während des Trainings flashen oder Profile
schreiben. Die bestehenden Programme und Profile am Cockpit vorher notieren.


## Version 0.6.12 – Native Classic-Steuerung (experimentell)

Unter **Konfiguration → Cockpit-Diagnose → Native Steigung und Fahrradtyp**
stehen jetzt zwei ausdrücklich auszulösende RS232-Schreibaktionen bereit.
Sie verwenden die Befehle, die in Incyclist und ergoFACE übereinstimmend
implementiert sind, aber in der offiziellen Daum-Spezifikation v1.4.4 fehlen.

| Befehl | Sendetelegramm | Erwartete Antwort |
| --- | --- | --- |
| Steigung (−15 bis +15 Prozent, 0,1-%-Schritte) | `55 adr float32-LE` | 6 Byte, Opcode und Adresse müssen passen |
| Fahrradtyp (0 = Rennrad/Triathlon, 1 = MTB) | `69 adr 00 00 typ` | 3 Byte, Opcode und Adresse müssen passen |

Die weiteren Antwortbytes sind nicht als bestätigter Istwert interpretiert.
Die WebUI zeigt die Rohantwort zur Hardwarediagnose an. Alle Befehle
benötigen gültige, aktuelle Run-Daten eines erkannten TRS-Cockpits,
Programm 0, Stillstand, keinen FTMS-Besitzer und eine explizite Bestätigung.
Vor dem Senden wird erneut Run_Data gelesen. Bei Zeitüberschreitung,
abweichender Antwort oder Verbindungsfehler keine automatische Wiederholung.
Es werden weder ein Programmwechsel noch eine Start-/Reset-Sequenz ausgelöst.

Die native Steigung kann die Last ändern. Die bisherige lokale FTMS-Simulation
mit `0x51` (damals maximal 200 W, seit 0.6.13 Gerätebereich und bekanntes Personenlimit) wird **nicht** durch die native Steigung ersetzt.
Beim Senden einer Steigung wird FTMS zuvor gesperrt. Die Sperre wird im NVS
gespeichert, bleibt nach Neustart des Dongles erhalten und kann nach einer
korrekt adressierten Antwort auf 0 % und ausdrücklicher Bestätigung der
Cockpitprüfung aufgehoben werden. Die Antwort belegt noch nicht,
dass das Cockpit den Steigungswert tatsächlich angewendet hat. Vor der
weiteren Nutzung daher Cockpit und Last prüfen. Wenn das Cockpit den Befehl
nicht versteht, kann nach vollständigem Aus-/Einschalten des Cockpits und
manueller Prüfung die Sperre explizit ohne weitere RS232-Schreibaktion
aufgehoben werden. Ohne erfolgreiche NVS-Speicherung wird kein
Steigungsbefehl gesendet. Ein vollständiges Löschen des Flashspeichers
löscht auch die Sperre: vorher stets das Cockpit zurücksetzen und verifizieren.
CPS und lesende Run-Daten bleiben unabhängig von der Sperre verfügbar.

**Hardware-Abnahme noch offen:** Erst Programm 0 auswählen, Training und
App-Steuerung beenden. Zunächst 0 % senden und Rohantwort sichern. Danach
höchstens in kleinen Schritten (z. B. 1 %) testen und Lastverhalten beobachten.
Vor dem Test des Fahrradtyps auf 0 % zurückstellen. Nach jedem Befehl die
Cockpit-Anzeige und Antwort prüfen. Vor einer Firmware-Rückkehr auf 0.6.11
das Cockpit wieder in den normalen Ausgangszustand bringen; ältere Versionen
kennen die NVS-Sperre nicht.


## Version 0.6.13 – Gerätegrenzen, Personenprofil und Messwertqualität

Die willkürliche 200-W-Grenze der ersten FTMS-Version entfällt. Die
[8008-TRS-Bedienungsanleitung, technische Daten](https://daum-electronic.de/wp-content/uploads/2022/02/ergo_bike_8008TRS_3.pdf#page=38),
die [Anleitung des 8008 TRS pro](https://daum-electronic.de/wp-content/uploads/2022/02/8008TRS-pro-bike.pdf)
und die [TRS3-Anleitung](https://manualzz.com/doc/66276777/daum-electronic-8008-trs3-user-manual)
belegen 25–800 W in 5-W-Schritten. Die konkreten Modellcodes werden weiterhin
anhand der Classic-Referenzen erkannt, nicht aufgrund der Leistungsangaben.
Die BLE-Characteristic Supported Power Range (0x2AD8) und der Parser verwenden
dieselben Konstanten aus `include/daum_limits.h`. 800 W beschreibt die
Gerätefähigkeit, nicht eine Empfehlung für die trainierende Person.

- Die Firmware liest bei erkanntem Cockpit und ausgewählter Person im
  manuellen Programm und Stillstand den Block 0 (0x74) automatisch, wenn keine
  App steuert. Ein erneuter Run_Data-Poll bestätigt die Person vor Verwendung.
  Die Feldpositionen entsprechen der bisher verwendeten Profilstruktur.
  Während einer laufenden FTMS-Besitzersitzung wird kein Profil automatisch
  überschrieben oder durch eine neue Annahme ausgetauscht.
- Ein gültiges, positives Wattlimit aus dem Cockpit-Profil begrenzt die
  FTMS-Zielleistung und Simulation zusätzlich. Bei 0 (kein Limit) oder
  fehlender/ungültiger Angabe verbleibt die Gerätegrenze, sofern kein vorher
  gültiges niedrigeres Limit derselben Person bekannt ist. Ein Lesefehler
  darf ein solches Limit nicht erhöhen. Dieses bleibt als zusätzliche
  Bridge-Beschränkung gekennzeichnet. Bei Personen-/Linkwechsel wird der
  Profilcache verworfen. Ein bestätigter Profilwert wird im Stillstand ohne
  App frühestens nach fünf Minuten erneut geprüft. Am Cockpit vorgenommene
  Änderungen während des Trainings sind nicht atomar beobachtbar.
- Die Simulation verwendet das gelesene Körpergewicht plus 10 kg als
  angenommenes virtuelles Fahrrad; ohne gültiges Gewicht werden weiterhin
  80 kg Systemmasse als Ersatzwert verwendet. Das sind Modellannahmen,
  keine Messwerte. Die Konfigurationsseite zeigt die aktuelle Masse,
  Herkunft, Leistungsgrenze und gegebenenfalls das zuletzt bestätigte Limit.
- FTMS-Steigung und -Wind werden im übertragenen signed-16-Bit-Format
  verarbeitet, statt Werte jenseits der früheren ±15 %/±10 m/s abzulehnen.
  Die berechnete Last bleibt auf den gültigen Leistungsbereich begrenzt.
  Für den undokumentierten nativen Befehl 0x55 bleiben ±15 % ausdrücklich
  als experimenteller Testbereich bestehen, mangels bestätigter Gerätegrenze.
  Die native Sperre bleibt unverändert.
- Gemäß [Classic-Spezifikation v1.4.4](https://daum-electronic.de/wp-content/uploads/2022/02/interface_2003_offiz191203.pdf#page=9)
  sind u. a. Drehzahl 0–199, Puls 0–199 und Geschwindigkeit 0–99 gültig.
  Ein fehlerhaftes einzelnes Messfeld bleibt als Rohwert diagnostizierbar,
  wird aber nicht als gültiger Messwert ausgegeben. Web-API-Werte werden
  `null`; CPS benötigt gültige Leistung und lässt ungültige Kurbelwerte aus;
  FTMS lässt ungültige optionale Felder aus und sendet ohne gültige
  Geschwindigkeit kein Indoor Bike Data. Falsche Adresse, Struktur,
  Programm, Person oder nicht akzeptierter Status bleiben Telegrammfehler.
  Bei ungültiger Leistung/Drehzahl oder während aktiver Simulation bei
  ungültiger Geschwindigkeit verliert die App die Steuerberechtigung.
  Die zuletzt eingestellte physische Last kann bestehen bleiben.
- Die dokumentierten Profilgrenzen (z. B. Alter 0 oder 10–99, Gewicht
  10–250 kg und persönliche Limits) und Gang 1–28 bleiben erhalten.
  Sicherheit der Bedienung, Programm 0, Exklusivität des FTMS-Besitzers,
  Stillstandsprüfung für Cockpit-Einstellungen und Setup-Schutz bleiben.

Hardwareabnahme offen: Profilgewicht und -limit mit Cockpit vergleichen,
über den früheren 200-W-Bereich hinaus nur bei ausdrücklich gewünschter
Last testen, die korrekte GATT-Range und einen eventuellen Lesefehler prüfen,
und CPS/FTMS mit dem realen Gerät erneut abnehmen. Der dokumentierte
Leistungsbereich bedeutet nicht, dass er bei jeder Trittfrequenz erreicht
werden kann. Eine automatische Rampe für Leistungssprünge ist nicht
implementiert; die Firmware sendet die gewünschte Leistung im 5-W-Raster.
