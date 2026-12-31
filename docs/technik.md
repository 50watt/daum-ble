# Technik und Entwicklung

[Zurück zur README](../README.md) · [Bedienung und Hilfe](bedienung.md)

## Hardware und RS232

### Warum braucht es den 4,7-kΩ-Widerstand?

Das ältere Daum-Cockpit verwendet eine optokopplergekoppelte serielle Schnittstelle. Seine Sendeleitung benötigt eine externe Vorspannung, damit der Empfänger am Dongle das Signal zuverlässig auswerten kann. Der Widerstand wirkt daher als **Pull-up am RS232-Empfangseingang (RXD)**, nicht als separate Adaptererkennung.

Die Firmware setzt GPIO 0 (MCU_RTS) auf LOW. Der invertierende SP3232E erzeugt dadurch am DB9-Pin 7 (RTS) eine positive RS232-Spannung. Über den 4,7-kΩ-Widerstand wird damit Pin 2 (RXD) vorgespannt. Der Widerstand bildet mit dem Eingangswiderstand des SP3232E (typisch 5 kΩ, siehe [Datenblatt](https://www.maxlinear.com/ds/sp3222e_sp3232e.pdf)) einen Spannungsteiler.

### Warum nicht das originale Daum-Updatekabel?

Das originale Daum-Cockpit-Updatekabel (M8090604) nutzt die am getesteten 8008 TRS an Cockpit-Pin 8 gemessenen ca. +5 V für die Vorspannung der Empfangsleitung. Diese Beschaltung funktioniert mit dem getesteten LEOTRO V1.1 nicht: Pin 8 war am getesteten Adapter nach der praktischen Prüfung nicht durchkontaktiert; der für das Updatekabel benötigte +5-V-Pfad steht damit nicht zur Verfügung. Im LEOTRO-Schaltplan ist Pin 8 als CTS-Eingang ausgewiesen, nicht als Spannungsversorgung oder aktiver Ausgang.

Die Kombination aus Pin 7 (RTS) und 4,7 kΩ ersetzt diese Vorspannung direkt am Dongle. Dadurch ist kein separates Updatekabel erforderlich. Die Stromversorgung des LEOTRO erfolgt weiterhin über USB-C.

Hintergrund: [Daum RS232-Schnittstellenbeschreibung](https://daum-electronic.de/wp-content/uploads/2022/02/interface_2003_offiz191203.pdf) und [Praxisbeispiel zur optokopplergekoppelten Schnittstelle mit Pull-up](https://stefan.box2code.de/2025/01/02/ble-sensoren-mit-micropython-daum-ergometer-als-sensor/).

```text
LEOTRO RS232 V1.1 – elektrische Verbindung
(keine Ansicht der Löt- oder Steckerseite)

Pin 2 (RX)  o────[ 4,7 kΩ ]────o  Pin 7 (RTS)
Pin 3 (TX)  o
Pin 5 (GND) o
```

Pin-Nummern anhand des [LEOTRO-Schaltplans V1.1](https://github.com/Leotro-Engineering/ESP32-C3-RS232-Adapter/blob/main/Hardware/Schematic_ESP32-C3_RS232_Adapter_V1.1.pdf) und der tatsächlichen Steckerorientierung prüfen. Pin 4 bleibt frei, Pin 8 wird nicht gebrückt. Keine 5 V auf den DB9-Anschluss legen. Vor dem Anschluss am Daum die RS232-Spannung am geflashten, separat per USB versorgten Adapter kontrollieren. Geräte vor dem Stecken ausschalten.

## Architektur und Kompatibilität

Daum Connect verbindet ältere Daum-Ergometer über ihre serielle RS232-Schnittstelle mit modernen Trainings-Apps und Fitnessuhren. Die Firmware läuft auf dem **LEOTRO ESP32-C3 RS232 Adapter V1.1**, nicht im Daum-Cockpit. Sie überträgt Leistung und Trittfrequenz über Bluetooth Low Energy (BLE) und ermöglicht kompatiblen Apps die Steuerung der Zielleistung. Optional bietet sie eine lokale WLAN-Bedienoberfläche mit Fitness+-Modus.

Entwickelt für den Daum 8008 TRS. Andere Classic-Cockpits müssen hinsichtlich Protokoll und Schreibzugriff separat geprüft werden. Der Repository-Name `daum-ble` bleibt erhalten. Ab 0.6.29 nutzen Bluetooth und DHCP denselben stabilen Gerätenamen `daum-xxxxxx` (letzte drei Bytes der Basis-MAC). Der Name steht unter Konfiguration → Bluetooth. Bereits gekoppelte Apps können den früheren Namen zwischenspeichern.

Bluetooth-Name und DHCP-Hostname: `daum-xxxxxx`. Bis zu zwei gleichzeitige BLE-Verbindungen; nur ein Controller darf die Last steuern. Die Kurbelereignisse werden aus den tatsächlichen Drehzahlwerten geschätzt.

## Hardwaretests

**Praxistest (0.6.38, 28.12.2026):** Vollständiger USB-Installationsablauf mit Löschen der Einstellungen und anschließender direkter WLAN-Einrichtung am LEOTRO erfolgreich. Das Daum-Cockpit musste beim ersten Anschluss einmal über seine Reset-Taste aktiviert werden (siehe [Ergometer verbinden](../README.md#4-ergometer-verbinden)). Personendaten, Programm und Uhrzeit wurden automatisch geladen. Apple Watch, FTP-Berechnung und Speicherung der vier Leistungsstufen sowie Fitness+-Training mit Leistungsstufen, Trittfrequenz, Herzfrequenz und Diagramm funktionierten. Der vereinfachte Web-Flasher ab 0.6.39 und die alternative Einrichtung ohne WLAN bzw. per Hotspot sind noch separat am Gerät zu prüfen.

Der Aufbau und die App-Kompatibilität wurden am Daum 8008 TRS erprobt. Weitere Classic-Cockpits sowie Garmin und Polar sind noch nicht praktisch geprüft. Ein einstündiges Training mit Apple Watch und iPad wurde am 28.12.2026 erfolgreich absolviert (vor Version 0.6.34). Die automatische FTMS-Laststeuerung in MyWhoosh ist separat zu verifizieren. Ein erfolgreicher Build ersetzt keine Hardware-Abnahme.

**Praxistests (Stand 0.6.52, 31.12.2026, 8008 TRS / LEOTRO):** Vom Anwender bestätigt:
- Cardio-Zielpuls und temporäre Watt-/Pulsgrenzen, Wattgrenze beim Treten einschließlich Diagrammlinie, ohne Änderung dauerhafter Personendaten.
- Personenwechsel (Name, Profil und Grenzen), Programmwechsel Manuell/Cardio/Wattprogramm, relative Cardio-Leistungsänderungen ±5/±15 W und abwechselnde Bedienung per iPhone, iPad, FTMS-App und Cockpit ohne unerwünschte Sperren oder automatische Wattänderungen.
- WLAN- und Bluetooth-Wiederverbindung sowie Cockpit aus-/einschalten bei weiter versorgtem Dongle.
- Cockpit-Daten aktualisieren ohne Verlaufsverlust, Verlauf während des Tretens löschen bei weiterlaufendem Apple-Watch-Training, Pulszustandsanzeige mit Originalcockpit verglichen.

Nach Wechsel der Cockpit-Stützbatterie blieb bei diesem 8008 TRS auch der zuletzt gewählte Personenplatz nach Aus-/Einschalten erhalten (Anwenderbeobachtung). Zuvor startete das Cockpit mit Person 1 und falscher Uhrzeit. Der Dongle schreibt den Personenplatz beim Start nicht.

## Programmvorschau und temporäre Grenzen

Die Programmdetails nutzen die [8008 TRS-Anleitung, S. 25 und 32–47](https://daum-electronic.de/wp-content/uploads/2022/02/TRS_8008.pdf). Die Kurve für Programm 1 folgt dem beschriebenen 25-W-Stufenschema. Programme 2–44 und 52–72 nutzen Stützpunkte aus den Vektorlinien der Originaldiagramme, anhand der jeweiligen Achsen kalibriert (5 W/bpm bzw. 10 m). Programme 45–46 nutzen die beschrifteten Stützpunkte der Conconi-Grafiken. Zeichnung und Text können abweichen (z. B. Programm 18: ca. 11 Minuten gezeichnet, 20 Minuten im Text). Keine fehlenden Abschnitte extrapolieren. Die Vorschau hat keinerlei Einfluss auf die Steuerung. Browser-Canvas wird an CSS-Größe und Device Pixel Ratio (max. 3) angepasst, nicht der ESP32.

Die Training-Seite verwendet für Watt-/Pulsgrenzen denselben 0x24-Transaktionspfad mit frischen 0x74-Profilblöcken wie der Fitness+-Start. Nur die beiden Limitbytes werden verändert. Person, Programm, Stillstand, freier serieller Schreibpfad und gültige Quittierung werden geprüft. Die zuletzt quittierten Werte werden nur flüchtig für die aktuelle Person und das Programm geführt, bei Personen-/Programmwechsel oder Ende der RS232-Sitzung verworfen. Keine Rücklesung temporärer Limits möglich.

## Fitness-Steuerung und Trainingsverlauf

FTP und alle vier Stufen werden ausschließlich auf dem Adapter pro Cockpit-Person (einschließlich Gast) gespeichert. Eine FTP-Berechnung oder Profilspeicherung sendet keine Wattbefehle. Es erfolgt kein automatischer FTP-Abgleich mit der Watch. Eine Stufe wird nur nach ausdrücklicher Bedienung übertragen, ausschließlich bei frischen gültigen Daten und im manuellen Programm. Die jeweils angeforderte Sollleistung wird sofort nach Annahme durch den Dongle mit einem gestrichelten Rahmen und „Soll angenommen“ markiert. Nach gültiger RS232-Quittierung erhält die Stufe den durchgezogenen Rahmen und „Soll quittiert“. „Ist“ bezeichnet die tatsächliche gemessene Leistung und erscheint auf der passenden Stufe, wenn die Messung exakt dem Stufenwert entspricht. Die Live-Kacheln zeigen Ist-Leistung, Kadenz und den vom Cockpit gemeldeten Puls (fehlende oder ungültige Werte als Strich). Die Soll-Kachel entfällt. Liegt der quittierte Sollwert zwischen den vier Stufen, erscheint er als kompakter Text unter den Tasten. Die expliziten ±5-/±15-W-Tasten verwenden nur eine frische, gültige Ist-Leistung bei aktiver Tretbewegung in Manuell und Cardio. In Cardio wird kein dauerhaftes Wattziel angezeigt und die Pulsregelung nicht verändert. Der Server prüft dabei den vom Browser angezeigten Bezugswert und vor dem Senden erneut den aktuellen Wert sowie die Leistungsgrenze. Im manuellen Programm sind bei abweichendem quittiertem Soll die relativen Tasten bis zur Klärung gesperrt. Nach drei aufeinanderfolgenden gültigen Run-Antworten mit abweichender Last wird die gemeinsame Soll-Markierung einschließlich Diagrammreferenz zurückgenommen; dies beweist keinen manuellen Eingriff und erfolgt ohne Wattbefehl. Die Ist-Leistung wird nicht als quittierter Sollwert ausgegeben. Im Stillstand bleiben die vier Stufen verfügbar, relative Tasten sind ohne verlässliche Ist-Leistung gesperrt. Eine RS232-Quittierung ist keine unabhängige Messung der tatsächlichen Last.

**Fitness+-Trainingsstart:** Für Person 1–4 lädt der Dongle die dauerhaft gespeicherten Watt- und Pulsgrenzen automatisch. Beide Werte sind vor dem Start für dieses Training änderbar (0 = kein Limit). „Starte Training“ wählt bei Bedarf Programm 0, wartet auf die Bestätigung, liest die benötigten Profilfelder erneut und überträgt die zwei Limits zusammen mit unveränderten übrigen Profilfeldern. Erst bei gültiger Quittierung und bestätigtem Cockpit-Kontext wird die Grafik zurückgesetzt. Es wird kein physischer Start- oder Wattbefehl ausgelöst. Die temporären Limits sind nicht über die Personenabfrage zurücklesbar; Wirkung am Cockpit prüfen. Zeit-, Distanz- und Kaloriengrenzen werden nicht angezeigt und ihre ursprünglichen Werte bleiben unverändert. Gastbetrieb bleibt ohne Profilgrenzen möglich.

Ab 0.6.50 bedienen alle angemeldeten Browser dieselbe Steuerung. Eine FTMS-App und das Cockpit können ebenfalls die Leistung ändern. RS232-Befehle laufen einzeln mit Quittierung; ein gleichzeitig eintreffender Befehl kann während einer laufenden Transaktion abgelehnt werden. Automatisch sendende FTMS-Apps können manuelle Änderungen anschließend überschreiben. Neuladen, Seitenwechsel, Browser schließen und WLAN-Verlust senden keine neuen Wattbefehle und setzen den Verlauf nicht zurück. Ungesendete Web-Wattanforderungen werden bei WLAN-/Cockpit-Verlust verworfen. Ein bestätigter Wattwert ist nur eine Quittierung, kein ausgelesener Sollwert. Die FTMS-Kontrollberechtigung bleibt zwischen BLE-Clients exklusiv. Ein Programmwechsel gibt sie frei; Die gemeinsame Bedienung wurde mit iPhone, iPad, FTMS-App und Cockpit erfolgreich getestet (0.6.52).

Im Trainingsdisplay zeigt ein Diagramm Leistung (W), Puls (bpm) und optional Trittfrequenz (U/min) auf zwei beschrifteten Achsen. Die Zeitachse wächst von 5 bis 60 Minuten und zeigt danach die letzten 60 Minuten. Der Dongle erfasst während des Trainings alle zwei Sekunden einen Messpunkt in einem flüchtigen RAM-Ringpuffer (maximal 1800 Punkte, rund 14 KiB). Die Anzeige ist auch in Fitness+ unter „Trainingsverlauf“ verfügbar. Browserwechsel, Neuladen und iPad-Hintergrundbetrieb unterbrechen die Erfassung nicht. Fehlende Werte und Pausen erscheinen als Lücken. Personenwechsel, erkannter Rücksprung der Cockpit-Trainingszeit oder Dongle-Neustart leeren den Verlauf. Keine Speicherung im Flash oder Übertragung ins Internet. Die Zeitbeschriftung passt sich der verfügbaren Breite an. Gestrichelte Referenzlinien zeigen, soweit verfügbar, das aktuell quittierte Wattziel bzw. den gespeicherten oder quittierten Cardio-Zielpuls. Die separate gestrichelte Wattgrenze zeigt die zuletzt quittierte temporäre Grenze, sonst die bekannte Profilgrenze. Bei unbekannter oder deaktivierter Grenze erscheint keine Linie. Die zuletzt gelesenen Profilreferenzen bleiben auch nach Ablauf der fünfminütigen Profilgültigkeit während des Trainings sichtbar, bis Person oder RS232-Sitzung wechselt. Sie sind keine Freigabe für Schreibbefehle und kein historischer Sollverlauf.

## WLAN und Sitzungen

Der Setup-Hotspot ist der alternative USB-Einrichtungsweg und kein Trainings-WLAN. In der verbundenen Konfiguration wird er nur angezeigt, solange er aktiv ist. Er ist auf zehn Minuten begrenzt und verwendet bei jeder Öffnung ein neues Passwort. Bei Bedarf per USB mit `portal on` erneut öffnen. Die Weboberfläche verwendet HTTP und gehört nur in ein vertrauenswürdiges lokales Netz, nicht hinter eine Internet-Portweiterleitung. Die Anmeldung erfordert nur das Web-Passwort. Der feste Benutzername `daum` bleibt ein unsichtbarer Hinweis für Passwortmanager und gilt weiterhin für HTTP-Basic-Zugriffe auf die lesenden Status-APIs. Eine DHCP-Reservierung für den Dongle sorgt für eine gleichbleibende URL. Sitzungen liegen nur im RAM und enden bei Neustart, Passwortänderung, Abmeldung oder zwölf Stunden Inaktivität. Die lesenden Status-APIs akzeptieren weiterhin explizite HTTP-Basic-Anmeldung.

## Konfiguration und Cockpit-Protokoll

Die Weboberfläche bietet Training, Fitness+ und Konfiguration: Live-Messwerte, Programmauswahl, Personenprofil, Cockpit-Einstellungen, Verbindungsdiagnose und Firmware-Update. Programmwechsel und temporäre Pulsgrenze am Cockpit nur im Stillstand. Wattgrenze auch beim Treten, siehe unten. Personenstammdaten (Alter, Geschlecht, Größe, Gewicht, Körperfett, Einstufung und Trainingstage) sind schreibgeschützt. Unter Fitness+ können Watt- und Pulsgrenze für ein Training übertragen werden: Die Schnittstelle 0x24 benötigt den vollständigen Datensatz, dessen Stammdaten unverändert aus dem Cockpit übernommen werden. Die Limits werden laut Hardwaretest nicht dauerhaft im Personenprofil gespeichert. Eine Quittierung bestätigt nur die Telegrammübertragung, nicht die tatsächliche Wirkung im nächsten Training. Programmwechsel (0x23) und Ziel-/Limitpuls (0x52, 80–199 bpm) betreffen die aktuelle Sitzung. Die persönliche Drehzahl bleibt schreibgeschützt, da kein eindeutiger Schreibbefehl dokumentiert ist (0x54 setzt Geschwindigkeit). Beim Übertragen der Limits zeigt Fitness+ den Quittierungsstatus an. Die RS232-Telegramme und das Ergebnis stehen im authentifizierten `/api/diagnostics` unter `profileWriteState`, `profileWriteReason`, `profileWriteBusy` und `profileTrace`. Die Diagnose liegt nur im RAM und kann persönliche Daten enthalten. Keine Rohdaten öffentlich posten. Unter Konfiguration → Wartung stehen zwei Neustarts ohne beabsichtigtes Löschen von Einstellungen zur Verfügung: Daum-Cockpit (Classic-Software-Reset 0x12, kein Hardware-Reset) und Dongle (ESP32-Neustart). Beide nur nach Trainingsende verwenden. Hardwarewirkung des Cockpit-Resets separat prüfen. Experimentelle native Befehle nur nach Prüfung verwenden.

### Uhrabgleich beim Dongle-Start

Ab 0.6.53 ist der einmalige Startabgleich standardmäßig eingeschaltet. Zeitzone (POSIX-Auswahl) und Aktivierung liegen als ein Byte in NVS (`daum-clock/settings`). Der ESP32 wartet auf eine bestätigte SNTP-Zeitsynchronisation des aktuellen Starts. Innerhalb von fünf Minuten und bei gültigen Stillstandsdaten eines unterstützten Cockpits liest er die vorhandene Uhr (0x63/0x65) vor der Korrektur. Bei mehr als fünf Sekunden Abweichung oder ungültigem Datum/Uhrzeit überträgt er Datum und Uhrzeit (0x64/0x62) über die vorhandene quittierte Einstellungstransaktion. Vor beiden Schreibbefehlen wird ein neues Run-Telegramm geprüft. Kein Schreibvorgang beim Treten, bei aktiver FTMS-Steuerung, beim Update oder ohne gültige Cockpit-Verbindung bzw. NTP-Zeit. Bei fehlender Quittierung keine automatische Wiederholung. Kein automatischer Personen-/Programmwechsel oder Trainingsstart.

Ein Batteriewarnhinweis im Webinterface wird nur nach vollständig empfangener Uhr-/Datumantwort bei ungültigen Werten oder mindestens zwei Stunden Abweichung erzeugt. Er bleibt für diesen Dongle-Start sichtbar, auch nach Korrektur der Uhr. Keine Spannungsmessung und kein eindeutiger Batteriedefektnachweis. Falsche Zeitzone oder manuell verstellte Uhr können denselben Hinweis auslösen. Bei fehlender Antwort erfolgt kein Batteriehinweis. Diese neue Automatik erfordert noch Hardware-Abnahme.

## Diagnose und Webserver

Die Konfiguration trennt Alltagsfunktionen von technischen Details. Der lokale Support-Export (JSON Schema 1) verwendet eine explizite Feld-Allowlist, enthält UTC-Zeitstempel der Abfragen und unbekannte Werte als null. Er nutzt vorhandene Statusdaten, setzt keine Cockpit-Werte, enthält keine Rohtelegramme, Personenprofile, Gerätenamen, WLAN-Namen, Peer-Adressen oder Zugangsdaten und wird nur auf Anforderung im Browser erzeugt. Die Diagnosehistorie bleibt flüchtig (RAM). Vor Neustart herunterladen.

Das Gewicht des 8008 TRS wird in 0,5-kg-Schritten angezeigt (30–150 kg). Der Classic-Rohwert 10–250 wird beim Lesen entsprechend umgerechnet und auch für die FTMS-Steigungssimulation verwendet. Der Webserver verwirft mindestens 250 ms alte, noch datenlose Verbindungen nur bei einem wartenden weiteren TCP-Client. Der RAM-Zähler `httpIdleConnectionsDropped` in `/api/status` zählt diese Fälle seit dem Neustart. Die Konfiguration zeigt unter Verbindungen die Ladezeit und den WLAN-Pegel an; die HTTP-Antworten der drei Dashboard-Seiten enthalten zusätzlich `Server-Timing` für die serverseitige Seitenerstellung.

Der Versuch mit deaktiviertem WLAN-Energiesparen in 0.6.34 führte im ersten Gerätetest zu einem nicht erreichbaren Webinterface. Ab 0.6.35 bleibt daher wieder die Standardeinstellung des WLAN-Treibers unverändert. Die tatsächliche Ursache muss am Gerät bestätigt werden. Bei Verbindungsproblemen können über die USB-Konsole (115200 Baud) mit `wifi status` der WLAN-Zustand und die aktuelle IP sowie mit `web status` der Webserverzustand ohne Zugangsdaten ausgegeben werden. Unter Verbindungen werden HTML-Abruf, Zeit bis zur ersten Antwort, serverseitige Erstellung, Zeitpunkt der geladenen Anzeige, Cache-Treffer und WLAN-Powersave angezeigt. Gemeinsames Dashboard-CSS und die statischen Skripte für Training und Konfiguration sind versions- und inhaltsgebunden im privaten Browser-Cache wiederverwendbar. Live-Daten, HTML mit Sitzungstokens, Zugangsdaten und API-Antworten bleiben nicht cachebar. Zusätzlich zeigt die Konfiguration freien/minimalen Heap, größten freien Block, Ringpufferbelegung sowie seit Dongle-Start beantwortete CSS-/JS-Anfragen und deren Nutzbytes. Diese Zähler sind browserübergreifend, keine individuellen Cache-Treffer. Verbesserung der Latenz und BLE-Koexistenz sind am Gerät zu messen.

## Firmware-Update und Rollback

**Firmware-Update:** Unter „Firmware-Update“ in der Konfiguration stehen „Online-Update“ und ein separater Bereich „Manuelles Update (Datei)“ zur Verfügung. „Auf Update prüfen“ liest nur die veröffentlichte Versionsinformation im Browser über HTTPS. Das Training und Bluetooth bleiben unverändert. Erst beim Klick auf „Update installieren“ oder „Firmware installieren“ (Datei) im Stillstand gibt DAUM Connect eine aktive Steuerung frei und trennt Bluetooth vorübergehend. Die Cockpit-Last bleibt unverändert. Falls die Installation nicht gestartet wird, wird Bluetooth automatisch wieder verfügbar, spätestens nach 30 Sekunden ohne Installation. Es wird kein Training auf der Watch oder in einer externen App automatisch beendet und kein Update automatisch installiert. Ohne angeschlossenes Cockpit ist die Installation bei fehlenden Bluetooth-Verbindungen und inaktiver Steuerung möglich.

In der lokalen Konfiguration kann über „Auf Update prüfen“ nach einer neueren Version gesucht und diese direkt installiert werden. Für die Suche braucht der Browser Internetzugang, für die Installation der Dongle. Download über TLS und SHA-256-Prüfung erfolgen auf dem Dongle. Beim Online-Update zeigt die Oberfläche den anhand der tatsächlich geschriebenen Bytes berechneten Fortschritt, beim manuellen Update den Datei-Upload. Nach dem Neustart prüft der Browser automatisch Erreichbarkeit, einen neuen Boot-Vorgang und die Firmware-Version. Bei bestätigtem Erfolg lädt er die Oberfläche neu. Eine erneute Anmeldung kann notwendig sein. Bei älteren manuell installierten Versionen ohne Boot-Prüf-API oder bei unklarer Versionsrückmeldung wird kein Erfolg behauptet. Nur für die Installation das Training beenden und aufhören zu treten. Bluetooth wird automatisch getrennt. Alternativ ist das lokale Update per Firmware-Datei im separaten manuellen Bereich möglich. ArduinoOTA (PlatformIO-Upload über WLAN) wird nicht mehr unterstützt.

Neue Versionen werden über den [Web-Flasher](https://50watt.github.io/daum-ble/) veröffentlicht, wenn der GitHub-Build erfolgreich war. Bei einem bereits eingerichteten Adapter die passende `firmware.bin` aus dem Installer ([LEOTRO-Firmware](https://50watt.github.io/daum-ble/firmware/firmware.bin)) herunterladen, das Training beenden und in der lokalen Konfiguration „Firmware-Update“ → „Manuelles Update (Datei)“ nutzen. Nach dem Neustart Version und Verbindung prüfen. USB bleibt der Wiederherstellungsweg.

### Ältere Firmware und Wiederherstellung (ab 0.6.41)

- [GitHub Releases](https://github.com/50watt/daum-ble/releases) archivieren verifizierte LEOTRO-Binärdateien, SHA256SUMS und Build-Metadaten dauerhaft pro Versions-Tag. Tags und veröffentlichte Dateien werden vom CI-Job nicht überschrieben. Ein erfolgreicher Build ist noch keine vollständige Hardware-Abnahme.
- Der USB-Web-Flasher bietet die aktuelle Firmware standardmäßig und zusätzlich ausdrücklich für einen Rückwechsel freigegebene ältere Versionen an. Für den Rückwechsel die Einstellungen nicht löschen, sofern kein bewusster Werksreset gewünscht ist.
- Im lokalen Webinterface unter **Firmware-Update → Ältere Firmware installieren** zuerst auf „Verfügbare Versionen suchen“ klicken. Die Suche beendet kein Training. Dann eine freigegebene ältere Version auswählen und die Installation bestätigen. Der Dongle prüft die Freigabe und SHA-256 selbst, beendet die temporäre Steuerung und trennt Bluetooth wie beim Update erst nach ausdrücklicher Installation im Stillstand.
- Die Versionsliste enthält nur explizit geprüfte Rückfallkandidaten mit identischer Partitionstabelle und kompatiblen NVS-Einstellungen. Neuere Einstellungen können beim Wechsel trotzdem verloren gehen oder anders interpretiert werden. WLAN-Zugangsdaten und wichtige Einstellungen vorher sichern bzw. notieren. Der erste freigegebene Rückfallpunkt ist 0.6.40, dessen Original-Binärdateien als rollback-0.6.40-* im Release 0.6.41 archiviert werden. Ein automatischer Bootloader-Rollback ist nicht implementiert.
- Nach dem Wechsel Erreichbarkeit, Firmware-Version, WLAN, Apple Watch und Training prüfen. Bei einem nicht mehr erreichbaren Gerät bleibt der USB-Flasher der Rückweg.

Für Maintainer: ältere Versionen nur nach Hardware-Abnahme und Prüfung der persistenten Daten in `scripts/rollback_releases.json` mit Commit und Kompatibilitätskennung freigeben. Versionsnummer bei neuen Firmware-Releases erhöhen. Bei inkompatiblen NVS-Änderungen die Kompatibilitätskennung in Packager und Firmware gemeinsam ändern und alte Freigaben überprüfen. Gleiche Firmware-Versionen werden nicht mit neuen Commit-Inhalten überschrieben.

## Danksagung und Quellen

Diese Brücke profitiert von der Vorarbeit der Daum-Community:

- [Incyclist / devices](https://github.com/incyclist/devices) – Classic-Kommunikation und Modellcodes.
- [ergoFACE / daumUSB2BLE](https://github.com/sta-hems/daumUSB2BLE) – Classic-Kommandos und Steuerung.
- [GoldenCheetah](https://github.com/GoldenCheetah/GoldenCheetah) – Classic-Messdaten und Telegramme.
- [DaumErgoAnt](https://github.com/johanlovgren/DaumErgoAnt) – Messdatenanbindung des 8008 TRS.
- [Daum RS232-Spezifikation](https://daum-electronic.de/wp-content/uploads/2022/02/interface_2003_offiz191203.pdf) und [Bedienungsanleitung 8008 TRS](https://daum-electronic.de/wp-content/uploads/2022/02/TRS_8008.pdf).
- [Bluetooth SIG Cycling Power Service](https://www.bluetooth.com/specifications/specs/cycling-power-service/) und [Fitness Machine Service](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0-1/).

Eigener Code: [MIT-Lizenz](../LICENSE). Externe Projekte behalten ihre jeweiligen Lizenzen.

## Entwicklung

[Technische Dokumentation und Versionshistorie bis 0.6.13](development-through-0.6.13.md) · [GitHub Actions](https://github.com/50watt/daum-ble/actions) · [Feedback](https://github.com/50watt/daum-ble/issues).

Ab 0.6.52 ist eine explizite Wattgrenzenänderung per Web auch beim Treten als Watt-only-Transaktion möglich. Sie liest Profilblöcke 0/1 neu, prüft Person, Programm und frische Run-Daten vor dem Schreiben und übernimmt nur die Wattgrenze. Eine bekannte temporäre Pulsgrenze bleibt erhalten. Das Echo muss in allen Feldern übereinstimmen, Bewegungsstatus 0/1 ist für diese Transaktion zulässig. Keine Wiederholung bei fehlender Quittierung. Die tatsächliche Übernahme und die Aktualisierung der Diagrammlinie beim Treten wurden mit 0.6.52 erfolgreich am 8008 TRS geprüft. Andere Personenschreibvorgänge bleiben auf den Stillstand beschränkt.

### Experimenteller Personenwechsel (0.6.54)

Nur für den 8008 TRS, noch nicht am Gerät bestätigt. Unter Konfiguration → Cockpit-Diagnose und erweiterte Funktionen → Personenwechsel testen. Zwei belegte Personen am Cockpit auswählen, jeweils Personendaten neu lesen und binnen 30 Sekunden vormerken. Nur validierte 12 Profilbytes werden im RAM für fünf Minuten gehalten. Keine Profilbearbeitung während des Tests. Ohne aktive App-Steuerung, temporäre Limits oder Bewegung den expliziten Wechsel zur vorgemerkten anderen Person auslösen. Vor dem einzigen 0x24-Schreibbefehl wird ein neues Run-Telegramm geprüft; die exakte Echoquittierung, aktive Person und zurückgelesenen 12 Profilbytes werden getrennt geprüft. Bei Fehler keine Wiederholung, am Cockpit kontrollieren. Die Profilwerte und Trainingshistorie vor/nach dem Test am Cockpit vergleichen und nach einem Neustart beider Geräte erneut kontrollieren. Die dauerhafte Wirkung des Befehls ist noch nicht verifiziert.
