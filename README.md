# Daum Connect

**Bewährte Technik. Neue Möglichkeiten.**

Daum Connect ist eine Firmware für den **LEOTRO ESP32-C3 RS232 Adapter V1.1**, der als Bluetooth- und WLAN-Dongle den bewährten Daum 8008 TRS mit moderner Trainingssoftware und Fitnessuhren verbindet. Dein Daum-Ergometer funktioniert noch – warum solltest du es wegen einer veralteten Schnittstelle ersetzen? Die Originalfunktionen des Cockpits bleiben erhalten.

## Was bringt dir Daum Connect?

- **Ergometer weiterverwenden:** Hochwertige, funktionierende Daum-Hardware erhalten statt ersetzen.
- **Apple Watch und Trainingsarchiv:** Leistung in Watt und Trittfrequenz über Bluetooth an die Apple Watch übertragen. Ab Version 0.6.17 steht zusätzlich der Puls vom Daum über den standardisierten Heart Rate Service bereit (in MyWhoosh mit Daum-Herzfrequenz praktisch geprüft). So lassen sich bei unterstützter Aufzeichnung Leistungsdaten gemeinsam mit Puls und Trainingsdauer in Apple Health auswerten.
- **Apple Fitness+ einfacher bedienen:** Vier individuell einstellbare Wattstufen (Easy, Moderate, Hard, All Out) im lokalen Webinterface direkt auswählen – weniger Drehen am Jog-Dial. Fitness+ steuert den Widerstand dabei **nicht automatisch**.
- **Andere Fitness-Apps anbinden:** Standardisierte Bluetooth-Leistungsdaten bereitstellen. Kompatible Apps können über FTMS eine Zielleistung vorgeben, soweit die jeweilige App und der Adapter dies unterstützen.
- **Digitales Zusatz-Cockpit:** Trainingswerte auf Smartphone oder Tablet übersichtlich darstellen und unterstützte Einstellungen bedienen. Besonders hilfreich, wenn das originale Display schlechter ablesbar wird. **Kein Ersatz für einen defekten Cockpit-Controller.**

> **Entwicklungsstand:** Das Projekt befindet sich in der Hardware-Erprobung. Apple Watch und MyWhoosh wurden am echten Daum 8008 TRS erfolgreich gekoppelt. Insbesondere Langzeitstabilität, vollständige Trainingsaufzeichnung, digitale Bedienung und FTMS-Steuerung sind noch nicht umfassend am echten Gerät abgenommen. Die Beschreibung der Anwendungsfälle ist daher kein Versprechen bereits verifizierter Kompatibilität.

## Voraussetzungen

- Daum 8008 TRS mit RS232-Anschluss.
- LEOTRO ESP32-C3 RS232 Adapter **V1.1** ([Bezugsquelle TinyTronics, SKU 007406](https://www.tinytronics.nl/en/development-boards/microcontroller-boards/with-wi-fi/esp32-c3-rs232-adapter)), ein 4,7-kΩ-Widerstand und Lötausrüstung.
- USB-Datenkabel und Laptop/Computer mit Chrome oder Edge für die initiale Installation.
- Danach ein USB-Netzteil zur Versorgung des Adapters am Ergometer.
- Optional: 2,4-GHz-WLAN für Weboberfläche, Fitness+-Modus und Firmware-Updates.
- Optional: Apple Watch oder andere kompatible Bluetooth-Leistungsuhren sowie eine Trainings-App (z. B. Apple Fitness+ oder Incyclist).

**Quellen und Software:** [LEOTRO auf GitHub – Hardware, Schaltplan und ESPHome-Beispiele](https://github.com/Leotro-Engineering/ESP32-C3-RS232-Adapter). Die LEOTRO-Beispiele sind nicht die Daum-Firmware. Für dieses Projekt den [Daum Connect Web-Flasher](https://50watt.github.io/daum-ble/) verwenden. Der [Quellcode von Daum Connect](https://github.com/50watt/daum-ble) ist öffentlich.

## Schnellstart: In sechs Schritten zum ersten Training

1. **Dongle vorbereiten:** Am stromlosen LEOTRO ESP32-C3 RS232 Adapter V1.1 einen 4,7-kΩ-Widerstand zwischen DB9-Pin 2 und Pin 7 einlöten. Pinbelegung und Spannungen wie in [Abschnitt 1](#1-adapter-vorbereiten) prüfen.
2. **Am Laptop anschließen:** Den Dongle **noch nicht** an den Daum stecken. Stattdessen per USB-Datenkabel an einen Computer mit Chrome oder Edge anschließen.
3. **Firmware flashen:** Den [USB-Web-Flasher](https://50watt.github.io/daum-ble/) öffnen, „Firmware installieren“ wählen und den USB-Port freigeben. Im Installationsdialog „Erase device“ nur für eine bewusste vollständige Neuinstallation oder einen Werksreset auswählen. Dadurch werden sämtliche Einstellungen gelöscht. Für Updates Einstellungen behalten und bevorzugt das lokale Web-Update verwenden.
4. **WLAN einrichten oder überspringen:** Nach dem Flashen USB angeschlossen lassen, Installationsdialog schließen und „Zum WLAN-Setup“ öffnen. Ein 2,4-GHz-WLAN auswählen, WLAN-Passwort und eigenes Passwort für die Weboberfläche eingeben und „WLAN-Einstellungen speichern und testen“ wählen. Zur Anmeldung genügt das eigene Web-Passwort. **Nur Bluetooth gewünscht?** Auf „WLAN überspringen“ klicken. Die Auswahl verändert vorhandene WLAN-Einstellungen nicht.
5. **Dongle am Ergometer anschließen:** USB vom Laptop trennen. Bei **ausgeschaltetem Daum** den Dongle an die RS232-Buchse stecken, über USB mit Strom versorgen und danach den Daum einschalten.
6. **Verbindung prüfen und trainieren:** Bei eingerichtetem WLAN das lokale Webinterface öffnen. Dort werden Daum-RS232-Status, Anzahl verbundener Bluetooth-Geräte und WLAN-Signalstärke (RSSI in dBm) angezeigt. Ohne WLAN den Bluetooth-Sensor **daum-xxxxxx** auf der Apple Watch oder in einer kompatiblen Trainings-App koppeln.

**Praxistest (0.6.38, 28.12.2026):** Vollständiger USB-Installationsablauf mit Löschen der Einstellungen und anschließender direkter WLAN-Einrichtung am LEOTRO erfolgreich. Das Daum-Cockpit musste beim ersten Anschluss einmal über seine Reset-Taste aktiviert werden (siehe Abschnitt 4). Personendaten, Programm und Uhrzeit wurden automatisch geladen. Apple Watch, FTP-Berechnung und Speicherung der vier Leistungsstufen sowie Fitness+-Training mit Leistungsstufen, Trittfrequenz, Herzfrequenz und Diagramm funktionierten. Der vereinfachte Web-Flasher ab 0.6.39 und die alternative Einrichtung ohne WLAN bzw. per Hotspot sind noch separat am Gerät zu prüfen.

**Selbstbau-Hinweis:** Die derzeitige Variante erfordert eine Lötarbeit. Ein fertig montiertes Gerät im Gehäuse ist noch nicht verfügbar.



## Technischer Überblick

Daum Connect verbindet ältere Daum-Ergometer über ihre serielle RS232-Schnittstelle mit modernen Trainings-Apps und Fitnessuhren. Die Firmware läuft auf dem **LEOTRO ESP32-C3 RS232 Adapter V1.1**, nicht im Daum-Cockpit. Sie überträgt Leistung und Trittfrequenz über Bluetooth Low Energy (BLE) und ermöglicht kompatiblen Apps die Steuerung der Zielleistung. Optional bietet sie eine lokale WLAN-Bedienoberfläche mit Fitness+-Modus.

Entwickelt für den Daum 8008 TRS. Andere Classic-Cockpits müssen hinsichtlich Protokoll und Schreibzugriff separat geprüft werden. Der Repository-Name `daum-ble` bleibt erhalten. Ab 0.6.29 nutzen Bluetooth und DHCP denselben stabilen Gerätenamen `daum-xxxxxx` (letzte drei Bytes der Basis-MAC). Der Name steht unter Konfiguration → Bluetooth. Bereits gekoppelte Apps können den früheren Namen zwischenspeichern.

## 1. Adapter vorbereiten

| Vorderseite mit USB-C-Anschluss | Rückseite mit eingelötetem 4,7-kΩ-Widerstand |
|---|---|
| <img src="docs/images/leotro-front.jpg" width="280" alt="LEOTRO ESP32-C3 RS232 Adapter V1.1 mit USB-C-Kabel"> | <img src="docs/images/leotro-resistor.jpg" width="280" alt="Lötseite des LEOTRO V1.1 mit 4,7-kΩ-Widerstand"> |

Die Fotos zeigen den tatsächlich verwendeten Adapter. Die Platine ist klein, lässt sich direkt am Cockpit anschließen und erfordert nur einen zusätzlich eingelöteten Widerstand. Ein separates RS232-Kabel ist nicht erforderlich.

Am LEOTRO V1.1 einen **4,7-kΩ-Widerstand zwischen DB9-Pin 2 (RXD) und Pin 7 (RTS)** einlöten. Ausschließlich am stromlosen Adapter löten.

<img src="docs/images/leotro-rs232-pinout.webp" width="640" alt="LEOTRO V1.1, Lötseite: Pin 1 quadratisch, Pin 2 RXD und Pin 7 RTS über 4,7 kΩ verbunden, Pin 3 TXD und Pin 5 GND">

*Beschriftete Illustration auf Basis eines Fotos des Adapters. Maßgeblich für die Pinbelegung sind der Schaltplan und die tatsächlichen Lötpads.*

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

## 2. Firmware installieren

1. Adapter vom Daum trennen und mit dem USB-Datenkabel am Computer anschließen.
2. **[USB-Web-Flasher öffnen](https://50watt.github.io/daum-ble/)**.
3. In Chrome oder Edge „Firmware installieren“ auswählen und den USB-Port bestätigen.
4. „Install DAUM Connect“ wählen. Wenn „Erase device“ angeboten wird, nur für einen bewussten Werksreset oder eine vollständige Neuinstallation aktivieren. Vor dem Löschen vorhandene Einstellungen sichern. Bestätigen und die Installation abwarten.
5. Nach „Installation complete!“ den Dialog schließen und den Adapter angeschlossen lassen, wenn WLAN eingerichtet werden soll.

| USB-Port auswählen | Installation wählen | Optional: Einstellungen löschen |
|---|---|---|
| <img src="docs/images/install-port.webp" width="260" alt="Browserdialog zur Auswahl des USB-Ports"> | <img src="docs/images/install-menu.webp" width="200" alt="Install DAUM Connect auswählen"> | <img src="docs/images/install-erase.webp" width="280" alt="Erase device im Installationsdialog, hier für den Werksreset ausgewählt"> |

| Installation läuft | Installation abgeschlossen |
|---|---|
| <img src="docs/images/install-progress.webp" width="240" alt="Installationsfortschritt"> | <img src="docs/images/install-complete.webp" width="200" alt="Installation complete"> |

*Die Dialogbilder stammen aus dem erfolgreichen Installationsversuch mit 0.6.38. Der COM-Port ist anonymisiert. Die gezeigte Löschoption wurde für den vollständigen Neuinstallationstest gewählt.*

Nur für das angegebene LEOTRO-Board flashen. Eine Neuinstallation kann lokale Einstellungen löschen. Bei bestehender Installation das Web-Update bevorzugen.

## 3. Optional: WLAN einrichten

Im USB-Setup kann mit **„WLAN überspringen“** direkt zur Inbetriebnahme am Daum übergegangen werden. Diese Aktion ändert keine bereits gespeicherten Zugangsdaten. Bluetooth funktioniert ohne WLAN. Für das WebUI und Fitness+ mit den vier Leistungsstufen ist WLAN erforderlich.

**Empfohlen – direkt über USB (Chrome oder Edge am Computer):**

1. Im Web-Flasher „Zum WLAN-Setup“ öffnen und den Installationsdialog sowie andere serielle Monitore schließen.
2. Die nummerierten Formularfelder ausfüllen: sichtbare 2,4-GHz-WLANs suchen und ein Netz auswählen (oder Namen manuell eingeben), WLAN-Passwort und eigenes Passwort für die Weboberfläche (8–64 Bytes) eingeben.
3. „WLAN-Einstellungen speichern und testen“ wählen. Falls nötig den LEOTRO-USB-Port freigeben. Der Flasher speichert die Zugangsdaten lokal per Web Serial und prüft dann die Verbindung.
4. Auf die Bestätigung der WLAN-Verbindung warten. Der Flasher zeigt die IP-Adresse als anklickbaren Link an. Zur Anmeldung das eigene Web-Passwort eingeben. Bei Fehler WLAN-Name und Passwort prüfen oder die Hotspot-Alternative nutzen.

**WLAN später ändern:** Im verbundenen Webinterface unter Konfiguration → WLAN ändern erscheint beim Öffnen die Suche nach erreichbaren 2,4-GHz-Netzen. Netz auswählen (oder SSID manuell eingeben), WLAN-Passwort eingeben und Verbinden wählen. Nur bei beendetem Training und freigegebener Steuerung. Sollte sich die IP-Adresse ändern, die neue Adresse im Router nachsehen. Bei fehlgeschlagener Verbindung versucht der Dongle nach etwa 40 Sekunden das bisherige WLAN wiederherzustellen. Ein Setup-Hotspot ist dafür nicht nötig und bleibt separat als Wiederherstellungsoption verfügbar. Zugangsdaten werden wie die übrige lokale Bedienung über HTTP übertragen, daher nur im vertrauenswürdigen Heimnetz verwenden.

Die USB-Seite sendet keine Zugangsdaten an einen Webserver. Der Dongle speichert sie lokal. Der Flasher meldet Erfolg erst nach einer bestätigten WLAN-Verbindung mit IP-Adresse.

**Alternative – temporärer Setup-Hotspot:**

1. Auf derselben Seite „Setup-Passwort anzeigen“ wählen und den USB-Port verbinden.
2. Mit `Daum-Setup-XXXXXX` und dem zufälligen zwölfstelligen Passwort verbinden.
3. `http://192.168.4.1/` öffnen, WLAN auswählen und ein Web-Passwort mit mindestens acht Zeichen festlegen.
4. Nach erfolgreicher Verbindung zum eingerichteten WLAN wechseln und die angezeigte IP öffnen.

Der Setup-Hotspot ist auf zehn Minuten begrenzt und verwendet bei jeder Öffnung ein neues Passwort. Bei Bedarf per USB mit `portal on` erneut öffnen. Die Weboberfläche verwendet HTTP und gehört nur in ein vertrauenswürdiges lokales Netz, nicht hinter eine Internet-Portweiterleitung. Die Anmeldung erfordert nur das Web-Passwort. Der feste Benutzername `daum` bleibt ein unsichtbarer Hinweis für Passwortmanager und gilt weiterhin für HTTP-Basic-Zugriffe auf die lesenden Status-APIs. Eine DHCP-Reservierung für den Dongle sorgt für eine gleichbleibende URL. Sitzungen liegen nur im RAM und enden bei Neustart, Passwortänderung, Abmeldung oder zwölf Stunden Inaktivität. Die lesenden Status-APIs akzeptieren weiterhin explizite HTTP-Basic-Anmeldung.

Im Trainingsdisplay zeigt ein Diagramm Leistung (W), Puls (bpm) und optional Trittfrequenz (U/min) auf zwei beschrifteten Achsen. Die Zeitachse wächst von 5 bis 60 Minuten und zeigt danach die letzten 60 Minuten. Der Dongle erfasst während des Trainings alle zwei Sekunden einen Messpunkt in einem flüchtigen RAM-Ringpuffer (maximal 1800 Punkte, rund 14 KiB). Die Anzeige ist auch in Fitness+ unter „Trainingsverlauf“ verfügbar. Browserwechsel, Neuladen und iPad-Hintergrundbetrieb unterbrechen die Erfassung nicht. Fehlende Werte und Pausen erscheinen als Lücken. Personenwechsel, erkannter Rücksprung der Cockpit-Trainingszeit oder Dongle-Neustart leeren den Verlauf. Keine Speicherung im Flash oder Übertragung ins Internet.

## 4. Ergometer verbinden

Den Adapter nach Beendigung des USB-Setups bei ausgeschaltetem Ergometer an die RS232-Buchse des Cockpits stecken und über USB versorgen. Das Cockpit einschalten. Die Abfrage der Messwerte beginnt automatisch. Personendaten, aktuelles Trainingsprogramm und Cockpit-Uhrzeit werden ohne zusätzlichen Klick eingelesen.

**Cockpit startet nicht?** Stromversorgung prüfen. Im Praxistest half ein kurzer Druck auf die Reset-Taste am Cockpit (unten), um das Display wieder zu aktivieren. Das ist kein Werksreset des Dongles. Falls das Problem wiederkehrt, den Daum ausschalten, Dongle trennen und die Ursache prüfen.

| RS232-Buchse am Cockpit | Direkt eingesteckter Adapter | Mit USB-C-Stromversorgung |
|---|---|---|
| <img src="docs/images/daum-rs232-port.jpg" width="240" alt="Versenkte RS232-Buchse am Daum 8008 TRS"> | <img src="docs/images/leotro-direct-fit.jpg" width="240" alt="LEOTRO direkt in der RS232-Buchse ohne Zwischenkabel"> | <img src="docs/images/leotro-connected-usb.jpg" width="240" alt="Am Cockpit eingesteckter LEOTRO mit USB-C-Kabel"> |

Der Adapter passt direkt in die Vertiefung des Cockpits. Die Führung des USB-C-Kabels ist individuell und sollte so erfolgen, dass kein Zug auf die Steckverbindungen kommt. Eine isolierende mechanische Abdeckung der offenen Platine ist für den dauerhaften Betrieb empfehlenswert.

Bluetooth-Name: **daum-xxxxxx** (entspricht dem DHCP-Hostnamen). Die Brücke unterstützt bis zu zwei gleichzeitige BLE-Verbindungen; nur ein Controller darf die Last steuern.

## 5. Apple Watch und Apple Fitness+

Auf der Apple Watch:

1. **Einstellungen → Bluetooth → Gesundheitsgeräte** öffnen.
2. **daum-xxxxxx** auswählen.
3. In der Trainings-App „Rad indoor“ wählen. Im getesteten watchOS-Dialog vor dem Start links oben auf das Symbol mit zwei übereinanderliegenden Seiten tippen und die gewünschten Messwerte (Leistung und Trittfrequenz) anzeigen lassen. Je nach watchOS-Version kann die Anordnung abweichen.
4. Indoor-Radfahrtraining bzw. Apple-Fitness+-Radtraining starten.

| Rad indoor vor Trainingsbeginn | Messwerte während des Trainings |
|---|---|
| <img src="docs/images/watch-indoor-start.png" width="220" alt="Apple Watch Rad indoor, oben links Symbol für Trainingsansichten"> | <img src="docs/images/watch-indoor-metrics.png" width="220" alt="Apple Watch zeigt Trainingszeit, Puls, Kadenz und Leistung"> |

*Gerätetest: Apple Watch zeigt 95 U/min und 30 W vom Daum über BLE sowie die Herzfrequenz. Fitness+ auf dem iPad wurde mit den vier Leistungsstufen und dem Diagramm ebenfalls praktisch erprobt.*


Die Watch kann über den Dongle Leistung und Kadenz vom Daum erfassen. Dadurch zeigt Apple Fitness+ beim Radtraining auch die tatsächliche Trittfrequenz (RPM) dieses Daum-Ergometers an, die ohne den Dongle nicht aus dem Daum-Cockpit an die Watch übertragen wird. Die Kurbelereignisse werden aus den tatsächlichen Drehzahlwerten geschätzt. Apple Fitness+ gibt Intensitäten und Trittfrequenz vor, steuert die Wattlast dieses Adapters aber nicht automatisch.

### FTP (funktionelle Schwellenleistung) finden

FTP ist eine individuelle Schätzung der über etwa eine Stunde aufrechterhaltbaren Leistung. Apple Watch kann nach Radfahrtrainings mit kompatiblem Leistungsmesser Leistungsbereiche auf Basis einer FTP-Schätzung bestimmen. Geburtsdatum, Größe und Gewicht müssen in der Fitness-App hinterlegt sein.

- **Apple Watch:** Einstellungen → Training → Radfahrleistung.
- **iPhone:** Watch-App → Meine Watch → Training → Radfahrleistung.

Dort die Einstellungen zu Leistungsbereichen und FTP prüfen. Die von Apple Watch geschätzte FTP lässt sich auch in der **Health-App auf dem iPhone** ansehen: in der Suche nach „Schwellenleistung“ suchen und den Radfahr-Datentyp öffnen. Den aktuellsten verfügbaren Wattwert übernehmen. Unter „Eigene“ lässt sich laut Apple auch eine bereits bekannte FTP manuell eingeben. Falls noch keine Schätzung verfügbar ist, können die vier Wattwerte direkt eingetragen werden. Die automatische Schätzung nicht durch einen erfundenen Wert ersetzen.

[Apple-Anleitung: Radfahren mit der Apple Watch](https://support.apple.com/de-de/guide/watch/apd4cbc876c7/watchos) · [Apple Watch Benutzerhandbuch (watchOS 10), FTP in der Health-App, S. 331](https://help.apple.com/pdf/watch/10/en_US/apple-watch-user-guide-watchos10.pdf#page=331)

### Fitness+-Modus (vier Leistungsstufen)

1. Im Daum-Cockpit die gewünschte Person wählen.
2. Im lokalen WebUI **Fitness+** öffnen. Unter „Persönliche Leistungsstufen“ optional die FTP in Watt angeben und „Stufen berechnen“ wählen.
3. Die vorgeschlagenen Wattwerte prüfen und bei Bedarf anpassen. Im Stillstand mit der personalisierten Schaltfläche speichern (z. B. „Für Dieter speichern“ bzw. „Für Person 2 speichern“).
4. Fitness+ auf dem iPad starten. Das Video kann z. B. im Bild-in-Bild-Modus neben der Steuerseite laufen, sofern die iPadOS-Version und App dies erlauben. Alternativ die Steuerseite auf einem zweiten Gerät öffnen.
5. In Daum Connect die beiden Limits prüfen und bei Bedarf ändern, dann „Starte Training“ wählen. Programm 0 wird automatisch gewählt und die Steuerung erst nach Quittierung übernommen. Während des Trainings mit einem Tippen zwischen Easy, Moderate, Hard und All Out wechseln. Plus/Minus verändern das zuletzt vom Cockpit quittierte Ziel um jeweils 5 W.
6. Nach dem Training „Freigeben“ wählen. Die Last am Cockpit bleibt unverändert.

<img src="docs/images/fitness-ipad-diagram.jpg" width="920" alt="Apple Fitness+ und Daum Connect nebeneinander auf einem iPad, 93 RPM, 105 W Soll und Ist sowie Trainingsverlauf mit Leistung, Herzfrequenz und Kadenz">

*Praxistest auf dem iPad: Fitness+ und Safari nebeneinander. Links in Apple Fitness+ sind 93 RPM und 130 bpm sichtbar. Die tatsächliche Trittfrequenz des Daum wird dank LEOTRO-Dongle über Bluetooth an die Apple Watch übertragen. Rechts in Daum Connect: Moderate gewählt, 105 W quittiert und 105 W gemessen, dazu der Trainingsverlauf mit Leistung, Herzfrequenz und Kadenz. Name und lokale IP-Adresse wurden anonymisiert. Das Fitness+-Video ist im Screenshot nicht sichtbar.*

| Stufe | Berechnungsvorschlag | Beispiel FTP 140 W |
|---|---:|---:|
| Easy | 55 % FTP | 75 W |
| Moderate | 75 % FTP | 105 W |
| Hard | 95 % FTP | 135 W |
| All Out | 115 % FTP | 160 W |

Die Berechnung rundet auf 5 W und begrenzt den Vorschlag auf den Gerätebereich und die bekannte persönliche Cockpit-Grenze. Dies ist eine eigene Annäherung an die Intensitäten, angelehnt an die [Leistungszonen nach Andrew Coggan](https://www.trainingpeaks.com/blog/power-training-levels/), keine offizielle Apple-Vorgabe. All Out ist hier eine wiederholbare hohe Intervallintensität, kein maximaler Sprint. Je nach Belastungsempfinden und Intervalllänge anpassen.

FTP und alle vier Stufen werden ausschließlich auf dem Adapter pro Cockpit-Person (einschließlich Gast) gespeichert. Eine FTP-Berechnung oder Profilspeicherung sendet keine Wattbefehle. Es erfolgt kein automatischer FTP-Abgleich mit der Watch. Eine Stufe wird nur nach ausdrücklicher Bedienung übertragen, ausschließlich bei frischen gültigen Daten und im manuellen Programm. Die jeweils angeforderte Sollleistung wird sofort nach Annahme durch den Dongle mit einem gestrichelten Rahmen und „Soll angenommen“ markiert. Nach gültiger RS232-Quittierung erhält die Stufe den durchgezogenen Rahmen und „Soll quittiert“. „Ist“ bezeichnet die tatsächliche gemessene Leistung und erscheint auf der passenden Stufe, wenn die Messung exakt dem Stufenwert entspricht. Bei Zwischenwerten (z. B. nach +5 W oder −5 W) werden Soll und Ist weiterhin oben in Watt angezeigt. Eine RS232-Quittierung ist keine unabhängige Messung der tatsächlichen Last.

**Fitness+-Trainingsstart:** Für Person 1–4 lädt der Dongle die dauerhaft gespeicherten Watt- und Pulsgrenzen automatisch. Beide Werte sind vor dem Start für dieses Training änderbar (0 = kein Limit). „Starte Training“ wählt bei Bedarf Programm 0, wartet auf die Bestätigung, liest die benötigten Profilfelder erneut und überträgt die zwei Limits zusammen mit unveränderten übrigen Profilfeldern. Erst bei gültiger Quittierung und erfolgreicher Steuerungsübernahme wird die Grafik zurückgesetzt. Es wird kein physischer Start- oder Wattbefehl ausgelöst. Die temporären Limits sind nicht über die Personenabfrage zurücklesbar; Wirkung am Cockpit prüfen. Zeit-, Distanz- und Kaloriengrenzen werden nicht angezeigt und ihre ursprünglichen Werte bleiben unverändert. Gastbetrieb bleibt ohne Profilgrenzen möglich.

Steuerung über FTMS und Fitness+ ist gegenseitig exklusiv. BLE-Messdaten bleiben für die Watch verfügbar. Bei Personen-/Programmwechsel, Kommunikationsfehler, WLAN-Verlust oder 30 Minuten ohne Browserkontakt endet die Web-Steuerung. iPadOS kann Safari im Hintergrund pausieren; beim Zurückwechseln wird der Status sofort neu abgefragt. Während der Browserpausen werden keine neuen Wattbefehle automatisch gesendet. Eine geschlossene Steuerseite kann die exklusive Steuerung bis zum Timeout reservieren. Deshalb nach dem Training ausdrücklich „Freigeben“ wählen. Die tatsächliche Cockpit-Last bleibt unverändert, auch bei Freigabe. Die lokale Cockpit-Bedienung bleibt verfügbar. Ein einstündiges Training mit Apple Watch und iPad wurde am 28.12.2026 erfolgreich absolviert (vor Version 0.6.34). Weitere Hardwaretests bleiben offen.

## 6. Garmin, Polar und andere Fitnessuhren

Daum Connect stellt den standardisierten Bluetooth Cycling Power Service (CPS, UUID 0x1818) bereit. Uhren, die Bluetooth-Radleistungssensoren unterstützen, sind daher grundsätzlich Kandidaten. ANT+ wird nicht angeboten. FTP ist eine Funktion der jeweiligen Uhr, nicht des Bluetooth-Leistungsprofils.

| Uhr | FTP-Funktion laut Hersteller | Vorgehen |
|---|---|---|
| Apple Watch | Automatische Schätzung / eigene FTP | Siehe oben |
| Garmin fēnix 8 | FTP-Schätzung mit Leistungsmesser und Rad-VO₂max | Einstellungen → Konnektivität → Sensoren und Zubehör → Neu hinzufügen. FTP in der Leistungsübersicht. |
| Garmin Forerunner 965 | FTP-Schätzung mit Leistungsmesser und Rad-VO₂max | Sensor koppeln, FTP in der Leistungsübersicht prüfen. |
| Polar Vantage V3 | Rad-Leistungstest mit kompatiblem Leistungsmesser | Sensor koppeln, Tests → Radtest → Letztes Ergebnis. |

Herstellerinformationen: [Garmin fēnix 8 – Sensoren](https://www8.garmin.com/manuals/webhelp/GUID-EECCAC99-90D6-4AB1-9A3A-EC433D3365E2/DE-DE/GUID-1E3CECCF-0343-431C-95F0-5716E0341C75.html), [Garmin fēnix 8 – FTP](https://www8.garmin.com/manuals/webhelp/GUID-EECCAC99-90D6-4AB1-9A3A-EC433D3365E2/EN-GB/GUID-B40A5128-C382-4F10-AD38-39649C42EF35.html), [Garmin Forerunner 965 – FTP](https://www8.garmin.com/manuals/webhelp/GUID-0221611A-992D-495E-8DED-1DD448F7A066/EN-US/GUID-B40A5128-C382-4F10-AD38-39649C42EF35.html), [Polar Vantage V3 – Rad-Leistungstest](https://support.polar.com/e_manuals/vantage-v3/polar-vantage-v3-user-manual-deutsch/cycling-performance-test.htm).

Die FTP-Funktionen sind anhand der Herstellerdokumentation bestätigt. Die konkrete Kopplung dieser Garmin- und Polar-Modelle mit Daum Connect wurde noch nicht praktisch geprüft. Ältere Uhren, die Radleistung nur über ANT+ empfangen, sind nicht kompatibel.

## 7. Trainings-Apps

Daum Connect bietet BLE Cycling Power (Messwerte) und BLE Fitness Machine Service (FTMS, gesteuerte Leistung im manuellen Programm). **[Incyclist](https://incyclist.com/)** unterstützt laut Hersteller FTMS- und Bluetooth-Leistungssensoren; die Brücke kann deshalb als Bluetooth-Trainer ausprobiert werden. Auch andere FTMS-kompatible Apps sind Kandidaten, nicht automatisch hardwaregeprüft.

**Praktischer Kompatibilitätstest am Daum 8008 TRS (LEOTRO):** MyWhoosh erkennt Leistung, Puls, Trittfrequenz und den steuerbaren Trainer über BLE. Die erfolgreiche Bluetooth-Kopplung ist bestätigt; die automatische Widerstandssteuerung in einer Fahrt ist separat zu verifizieren. Die Apple Watch wurde ebenfalls erfolgreich verbunden.

Incyclist unterstützt außerdem WiFi-Direct-Connect-Trainer. Das ist jedoch ein anderes Protokoll: Daum Connect stellt derzeit über WLAN die lokale Weboberfläche bereit, **keinen** Direct-Connect-Trainer für Apps. Für die Anbindung externer Apps BLE verwenden.

## 8. Konfiguration und Updates

**Firmware-Update:** Unter „Firmware-Update“ in der Konfiguration stehen „Online-Update“ und ein separater Bereich „Manuelles Update (Datei)“ zur Verfügung. „Auf Update prüfen“ liest nur die veröffentlichte Versionsinformation im Browser über HTTPS. Das Training und Bluetooth bleiben unverändert. Erst beim Klick auf „Update installieren“ oder „Firmware installieren“ (Datei) im Stillstand gibt DAUM Connect eine aktive Steuerung frei und trennt Bluetooth vorübergehend. Die Cockpit-Last bleibt unverändert. Falls die Installation nicht gestartet wird, wird Bluetooth automatisch wieder verfügbar, spätestens nach 30 Sekunden ohne Installation. Es wird kein Training auf der Watch oder in einer externen App automatisch beendet und kein Update automatisch installiert. Ohne angeschlossenes Cockpit ist die Installation bei fehlenden Bluetooth-Verbindungen und inaktiver Steuerung möglich.

Die Weboberfläche bietet Training, Fitness+ und Konfiguration: Live-Messwerte, Programmauswahl, Personenprofil, Cockpit-Einstellungen, Verbindungsdiagnose und Firmware-Update. Programmwechsel und temporäre Trainingsvorgaben am Cockpit nur im Stillstand. Personenstammdaten (Alter, Geschlecht, Größe, Gewicht, Körperfett, Einstufung und Trainingstage) sind schreibgeschützt. Unter Fitness+ können Watt- und Pulsgrenze für ein Training übertragen werden: Die Schnittstelle 0x24 benötigt den vollständigen Datensatz, dessen Stammdaten unverändert aus dem Cockpit übernommen werden. Die Limits werden laut Hardwaretest nicht dauerhaft im Personenprofil gespeichert. Eine Quittierung bestätigt nur die Telegrammübertragung, nicht die tatsächliche Wirkung im nächsten Training. Programmwechsel (0x23) und Ziel-/Limitpuls (0x52, 80–199 bpm) betreffen die aktuelle Sitzung. Die persönliche Drehzahl bleibt schreibgeschützt, da kein eindeutiger Schreibbefehl dokumentiert ist (0x54 setzt Geschwindigkeit). Beim Übertragen der Limits zeigt Fitness+ den Quittierungsstatus an. Die RS232-Telegramme und das Ergebnis stehen im authentifizierten `/api/diagnostics` unter `profileWriteState`, `profileWriteReason`, `profileWriteBusy` und `profileTrace`. Die Diagnose liegt nur im RAM und kann persönliche Daten enthalten. Keine Rohdaten öffentlich posten. Unter Konfiguration → Wartung stehen zwei Neustarts ohne beabsichtigtes Löschen von Einstellungen zur Verfügung: Daum-Cockpit (Classic-Software-Reset 0x12, kein Hardware-Reset) und Dongle (ESP32-Neustart). Beide nur nach Trainingsende und Freigabe der Steuerung verwenden. Hardwarewirkung des Cockpit-Resets separat prüfen. Experimentelle native Befehle nur nach Prüfung verwenden.

Das Gewicht des 8008 TRS wird in 0,5-kg-Schritten angezeigt (30–150 kg). Der Classic-Rohwert 10–250 wird beim Lesen entsprechend umgerechnet und auch für die FTMS-Steigungssimulation verwendet. Der Webserver verwirft mindestens 250 ms alte, noch datenlose Verbindungen nur bei einem wartenden weiteren TCP-Client. Der RAM-Zähler `httpIdleConnectionsDropped` in `/api/status` zählt diese Fälle seit dem Neustart. Die Konfiguration zeigt unter Verbindungen die Ladezeit und den WLAN-Pegel an; die HTTP-Antworten der drei Dashboard-Seiten enthalten zusätzlich `Server-Timing` für die serverseitige Seitenerstellung.

Der Versuch mit deaktiviertem WLAN-Energiesparen in 0.6.34 führte im ersten Gerätetest zu einem nicht erreichbaren Webinterface. Ab 0.6.35 bleibt daher wieder die Standardeinstellung des WLAN-Treibers unverändert. Die tatsächliche Ursache muss am Gerät bestätigt werden. Bei Verbindungsproblemen können über die USB-Konsole (115200 Baud) mit `wifi status` der WLAN-Zustand und die aktuelle IP sowie mit `web status` der Webserverzustand ohne Zugangsdaten ausgegeben werden. Unter Verbindungen werden HTML-Abruf, Zeit bis zur ersten Antwort, serverseitige Erstellung, Zeitpunkt der geladenen Anzeige, Cache-Treffer und WLAN-Powersave angezeigt. Gemeinsames Dashboard-CSS und die statischen Skripte für Training und Konfiguration sind versions- und inhaltsgebunden im privaten Browser-Cache wiederverwendbar. Live-Daten, HTML mit Sitzungstokens, Zugangsdaten und API-Antworten bleiben nicht cachebar. Zusätzlich zeigt die Konfiguration freien/minimalen Heap, größten freien Block, Ringpufferbelegung sowie seit Dongle-Start beantwortete CSS-/JS-Anfragen und deren Nutzbytes. Diese Zähler sind browserübergreifend, keine individuellen Cache-Treffer. Verbesserung der Latenz und BLE-Koexistenz sind am Gerät zu messen.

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

Eigener Code: [MIT-Lizenz](LICENSE). Externe Projekte behalten ihre jeweiligen Lizenzen.

## Entwicklung

[Technische Dokumentation und Versionshistorie bis 0.6.13](docs/development-through-0.6.13.md) · [GitHub Actions](https://github.com/50watt/daum-ble/actions) · [Feedback](https://github.com/50watt/daum-ble/issues)
