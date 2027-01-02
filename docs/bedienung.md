# Bedienung und Hilfe

[Zurück zur README](../README.md) · [Technik und Entwicklung](technik.md)

## 2. Firmware installieren

1. Adapter vom Daum trennen und mit dem USB-Datenkabel am Computer anschließen.
2. **[USB-Web-Flasher öffnen](https://50watt.github.io/daum-ble/)**.
3. In Chrome oder Edge „Firmware installieren“ auswählen und den USB-Port bestätigen.
4. „Install DAUM Connect“ wählen. Wenn „Erase device“ angeboten wird, nur für einen bewussten Werksreset oder eine vollständige Neuinstallation aktivieren. Vor dem Löschen vorhandene Einstellungen sichern. Bestätigen und die Installation abwarten.
5. Nach „Installation complete!“ den Dialog schließen und den Adapter angeschlossen lassen, wenn WLAN eingerichtet werden soll.

| USB-Port auswählen | Installation wählen | Optional: Einstellungen löschen |
|---|---|---|
| <img src="images/install-port.webp" width="260" alt="Browserdialog zur Auswahl des USB-Ports"> | <img src="images/install-menu.webp" width="200" alt="Install DAUM Connect auswählen"> | <img src="images/install-erase.webp" width="280" alt="Erase device im Installationsdialog, hier für den Werksreset ausgewählt"> |

| Installation läuft | Installation abgeschlossen |
|---|---|
| <img src="images/install-progress.webp" width="240" alt="Installationsfortschritt"> | <img src="images/install-complete.webp" width="200" alt="Installation complete"> |

*Die Dialogbilder stammen aus dem erfolgreichen Installationsversuch mit 0.6.38. Der COM-Port ist anonymisiert. Die gezeigte Löschoption wurde für den vollständigen Neuinstallationstest gewählt.*

Nur für das angegebene LEOTRO-Board flashen. Eine Neuinstallation kann lokale Einstellungen löschen. Bei bestehender Installation das Web-Update bevorzugen.

## 3. Optional: WLAN einrichten

Im USB-Setup kann mit **„WLAN überspringen“** direkt zur Inbetriebnahme am Daum übergegangen werden. Diese Aktion ändert keine bereits gespeicherten Zugangsdaten. Bluetooth funktioniert ohne WLAN. Für das WebUI und Fitness+ mit den vier Leistungsstufen ist WLAN erforderlich.

**Empfohlen – direkt über USB (Chrome oder Edge am Computer):**

1. Im Web-Flasher „Zum WLAN-Setup“ öffnen und den Installationsdialog sowie andere serielle Monitore schließen.
2. Die nummerierten Formularfelder ausfüllen: sichtbare 2,4-GHz-WLANs suchen und ein Netz auswählen (oder Namen manuell eingeben), WLAN-Passwort und eigenes Passwort für die Weboberfläche (8–64 Bytes) eingeben.
3. „WLAN-Einstellungen speichern und testen“ wählen. Falls nötig den LEOTRO-USB-Port freigeben. Der Flasher speichert die Zugangsdaten lokal per Web Serial und prüft dann die Verbindung.
4. Auf die Bestätigung der WLAN-Verbindung warten. Der Flasher zeigt die IP-Adresse als anklickbaren Link an. Zur Anmeldung das eigene Web-Passwort eingeben. Bei Fehler WLAN-Name und Passwort prüfen oder die Hotspot-Alternative nutzen.

**WLAN später ändern:** Im verbundenen Webinterface unter Konfiguration → Verbindungen und Zugang → WLAN erscheint beim Öffnen die Suche nach erreichbaren 2,4-GHz-Netzen. Netz auswählen (oder SSID manuell eingeben), WLAN-Passwort eingeben und Verbinden wählen. Nur bei beendetem Training und freigegebener Steuerung. Sollte sich die IP-Adresse ändern, die neue Adresse im Router nachsehen. Bei fehlgeschlagener Verbindung versucht der Dongle nach etwa 40 Sekunden das bisherige WLAN wiederherzustellen. Ein Setup-Hotspot ist dafür nicht nötig. Er bleibt für die alternative Einrichtung per USB verfügbar und erscheint in der lokalen Konfiguration nur, wenn er aktiv ist. Zugangsdaten werden wie die übrige lokale Bedienung über HTTP übertragen, daher nur im vertrauenswürdigen Heimnetz verwenden.

Die USB-Seite sendet keine Zugangsdaten an einen Webserver. Der Dongle speichert sie lokal. Der Flasher meldet Erfolg erst nach einer bestätigten WLAN-Verbindung mit IP-Adresse.

**Alternative – temporärer Setup-Hotspot:**

1. Auf derselben Seite „Setup-Passwort anzeigen“ wählen und den USB-Port verbinden.
2. Mit `Daum-Setup-XXXXXX` und dem zufälligen zwölfstelligen Passwort verbinden.
3. `http://192.168.4.1/` öffnen, WLAN auswählen und ein Web-Passwort mit mindestens acht Zeichen festlegen.
4. Nach erfolgreicher Verbindung zum eingerichteten WLAN wechseln und die angezeigte IP öffnen.

Den Hotspot nur dann nutzen, wenn das direkte USB-WLAN-Setup nicht funktioniert. Er benötigt weiterhin einen USB-Zugang zum Lesen des Setup-Passworts und dient zur Einrichtung, nicht zum Training ohne WLAN. Er ist auf zehn Minuten begrenzt und verwendet bei jeder Öffnung ein neues Passwort. Bei Bedarf per USB mit `portal on` erneut öffnen. Die Weboberfläche nur in einem vertrauenswürdigen lokalen Netz verwenden, nicht per Internet-Portweiterleitung veröffentlichen.



## 4. Ergometer verbinden

Den Adapter nach Beendigung des USB-Setups bei ausgeschaltetem Ergometer an die RS232-Buchse des Cockpits stecken und über USB versorgen. Das Cockpit einschalten. Die Abfrage der Messwerte beginnt automatisch. Personendaten, aktuelles Trainingsprogramm und Cockpit-Uhrzeit werden ohne zusätzlichen Klick eingelesen.

**Cockpit startet nicht?** Stromversorgung prüfen. Im Praxistest half ein kurzer Druck auf die Reset-Taste am Cockpit (unten), um das Display wieder zu aktivieren. Das ist kein Werksreset des Dongles. Falls das Problem wiederkehrt, den Daum ausschalten, Dongle trennen und die Ursache prüfen.

| RS232-Buchse am Cockpit | Direkt eingesteckter Adapter | Mit USB-C-Stromversorgung |
|---|---|---|
| <img src="images/daum-rs232-port.jpg" width="240" alt="Versenkte RS232-Buchse am Daum 8008 TRS"> | <img src="images/leotro-direct-fit.jpg" width="240" alt="LEOTRO direkt in der RS232-Buchse ohne Zwischenkabel"> | <img src="images/leotro-connected-usb.jpg" width="240" alt="Am Cockpit eingesteckter LEOTRO mit USB-C-Kabel"> |

Der Adapter passt direkt in die Vertiefung des Cockpits. Die Führung des USB-C-Kabels ist individuell und sollte so erfolgen, dass kein Zug auf die Steckverbindungen kommt. Eine isolierende mechanische Abdeckung der offenen Platine ist für den dauerhaften Betrieb empfehlenswert.

Bluetooth-Name: **daum-xxxxxx** (entspricht dem DHCP-Hostnamen). Die Brücke unterstützt bis zu vier gleichzeitige BLE-Verbindungen (Hardwaretest offen); nur ein Controller darf die Last steuern.

### Training im Webinterface

Im Kopf stehen die aktive Cockpit-Person und die Verbindungen. „Cockpit-Daten aktualisieren“ liest im Stillstand die Personendaten neu, ohne das Training zu verändern. „Verlauf löschen“ leert nach Bestätigung nur den gemeinsamen RAM-Verlauf, auch beim Treten. Die Puls-Kachel zeigt den dokumentierten Cockpit-Pulszustand, sofern bekannt. Die Verbindungssymbole öffnen bei Bedarf die Verbindungsdetails. Das Zahnrad öffnet die Konfiguration. Unter dem aktuellen Programm erscheinen die dazu passenden Messwerte und verfügbaren Optionen. In Manuell und Cardio stehen beim Treten ±5/±15 W zur Verfügung. Cardio regelt weiterhin selbstständig, der letzte quittierte Wattbefehl ist kein dauerhafter Sollwert. Cardio-Leistungsänderungen per RS232 sind bis zum Hardwaretest experimentell. Beim Cardio-Programm kann der Zielpuls direkt im Feld geändert und im Stillstand explizit übertragen werden. Der gespeicherte Profilwert bzw. zuletzt quittierte Wert bleibt als Referenz erkennbar. Das Programm lässt sich im Stillstand direkt über die Favoriten oder die nach Kategorien filterbare Auswahl wechseln. Bis zu sechs Favoriten lassen sich unter „Programm wechseln“ hinzufügen oder entfernen. Sie werden im jeweiligen Browser gespeichert (Vorgabe: Manuell, Cardio, The Alpes). Die Anzeige bestätigt den Wechsel erst nach Rückmeldung des Cockpits. Der Trainingsverlauf bleibt beim Programmwechsel erhalten. In Cardio zeigt die Puls-Kachel zusätzlich die rechnerische Abweichung vom zuletzt quittierten Zielpuls oder Profilwert, unabhängig vom Cockpit-Pulszustand. Die Vorschau zeigt dokumentierte Dauer, maximale Last, Zielgruppe und Trainingscharakter sowie nach Möglichkeit eine Leistungsgrafik. Die Vorschau enthält digitalisierte Originaldiagramme für Programme 1–46 und die 21 Tour-Etappen. Je nach Programm sind es Watt, Zielpuls oder Höhenmeter. Die grafisch abgelesenen Werte können von den gedruckten Eckdaten abweichen. Die Originaldiagramme sind in der verlinkten Herstelleranleitung zu finden.

Watt- und Pulsgrenze direkt in den Feldern einstellen und „Temporäre Limits übertragen“ wählen. Die Profilwerte dienen als Vorgabe, 0 bedeutet kein Limit. Die Wattgrenze kann für Person 1–4 auch beim Treten übertragen werden. Die Pulsgrenze bleibt nur im Stillstand änderbar. Der serielle Schreibpfad muss frei sein. Eine Quittierung bestätigt den Empfang, nicht die tatsächliche Wirkung oder dauerhafte Speicherung. Nicht verfügbare oder veraltete Cockpit-Daten werden nicht als gültige Messwerte angezeigt.

## 5. Apple Watch und Apple Fitness+

Auf der Apple Watch:

1. **Einstellungen → Bluetooth → Gesundheitsgeräte** öffnen.
2. **daum-xxxxxx** auswählen.
3. In der Trainings-App „Rad indoor“ wählen. Im getesteten watchOS-Dialog vor dem Start links oben auf das Symbol mit zwei übereinanderliegenden Seiten tippen und die gewünschten Messwerte (Leistung und Trittfrequenz) anzeigen lassen. Je nach watchOS-Version kann die Anordnung abweichen.
4. Indoor-Radfahrtraining bzw. Apple-Fitness+-Radtraining starten.

| Rad indoor vor Trainingsbeginn | Messwerte während des Trainings |
|---|---|
| <img src="images/watch-indoor-start.png" width="220" alt="Apple Watch Rad indoor, oben links Symbol für Trainingsansichten"> | <img src="images/watch-indoor-metrics.png" width="220" alt="Apple Watch zeigt Trainingszeit, Puls, Kadenz und Leistung"> |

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
5. Im manuellen Programm 0 lassen sich die vier Leistungsstufen direkt wählen. Optional unter „Training vorbereiten · temporäre Limits“ die beiden Limits prüfen und „Starte Training“ wählen. Dies wählt bei Bedarf Programm 0 und setzt nach Quittierung den Verlauf zurück. Mit ±5 W und ±15 W die Leistung beim Treten auf Basis frischer, gültiger Ist-Werte ändern.
6. Training wie gewohnt am Cockpit bzw. in der Trainings-App beenden. Im Webinterface ist keine Freigabe erforderlich.

<img src="images/fitness-ipad-diagram.jpg" width="920" alt="Apple Fitness+ und Daum Connect nebeneinander auf einem iPad, 93 RPM, 105 W Soll und Ist sowie Trainingsverlauf mit Leistung, Herzfrequenz und Kadenz">

*Praxistest auf dem iPad: Fitness+ und Safari nebeneinander. Links in Apple Fitness+ sind 93 RPM und 130 bpm sichtbar. Die tatsächliche Trittfrequenz des Daum wird dank LEOTRO-Dongle über Bluetooth an die Apple Watch übertragen. Rechts in Daum Connect: Moderate gewählt, 105 W quittiert und 105 W gemessen, dazu der Trainingsverlauf mit Leistung, Herzfrequenz und Kadenz. Name und lokale IP-Adresse wurden anonymisiert. Das Fitness+-Video ist im Screenshot nicht sichtbar.*

| Stufe | Berechnungsvorschlag | Beispiel FTP 140 W |
|---|---:|---:|
| Easy | 55 % FTP | 75 W |
| Moderate | 75 % FTP | 105 W |
| Hard | 95 % FTP | 135 W |
| All Out | 115 % FTP | 160 W |

Die Berechnung rundet auf 5 W und begrenzt den Vorschlag auf den Gerätebereich und die bekannte persönliche Cockpit-Grenze. Dies ist eine eigene Annäherung an die Intensitäten, angelehnt an die [Leistungszonen nach Andrew Coggan](https://www.trainingpeaks.com/blog/power-training-levels/), keine offizielle Apple-Vorgabe. All Out ist hier eine wiederholbare hohe Intervallintensität, kein maximaler Sprint. Je nach Belastungsempfinden und Intervalllänge anpassen.

FTP und die vier Stufen werden auf dem Adapter pro Cockpit-Person gespeichert. Eine FTP-Berechnung oder Profilspeicherung sendet keine Wattbefehle. Es erfolgt kein automatischer FTP-Abgleich mit der Watch.

**Soll angenommen** bedeutet, dass der Dongle die Anforderung erhalten hat. **Soll quittiert** bedeutet, dass das Cockpit den Befehl bestätigt hat. **Ist** ist der gemessene Wattwert. Die Quittierung ist keine unabhängige Messung der tatsächlichen Last. Bei drei gültigen, aufeinanderfolgenden Laufdaten mit abweichender Leistung wird die Soll-Markierung ausgeblendet. Der Dongle ändert die Last dabei nicht automatisch. Die Puls-Kachel zeigt die vom Daum gemeldete Herzfrequenz, nicht direkt die Apple-Watch-Messung.

Ab 0.6.50 bedienen alle angemeldeten Browser dieselbe Steuerung. Eine FTMS-App und das Cockpit können ebenfalls die Leistung ändern. RS232-Befehle laufen einzeln mit Quittierung; ein gleichzeitig eintreffender Befehl kann während einer laufenden Transaktion abgelehnt werden. Automatisch sendende FTMS-Apps können manuelle Änderungen anschließend überschreiben. Neuladen, Seitenwechsel, Browser schließen und WLAN-Verlust senden keine neuen Wattbefehle und setzen den Verlauf nicht zurück. Ungesendete Web-Wattanforderungen werden bei WLAN-/Cockpit-Verlust verworfen. Ein bestätigter Wattwert ist nur eine Quittierung, kein ausgelesener Sollwert. Die FTMS-Kontrollberechtigung bleibt zwischen BLE-Clients exklusiv. Ein Programmwechsel gibt sie frei; ein Hardwaretest der neuen gemeinsamen Bedienung steht noch aus.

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

## Firmware aktualisieren und wiederherstellen

In Konfiguration → Wartung → Firmware-Update gibt es drei Wege:

- **Online-Update:** „Auf Update prüfen“, anschließend bei Bedarf „Update installieren“. Die Suche unterbricht das Training nicht. Browser und Dongle benötigen Internetzugang für Suche bzw. Download.
- **Manuelles Update (Datei):** die passende [LEOTRO-Firmware](https://50watt.github.io/daum-ble/firmware/firmware.bin) herunterladen und als Datei hochladen.
- **Ältere Firmware installieren:** ab 0.6.41 freigegebene ältere Versionen anzeigen lassen und bei Bedarf installieren. Zuvor Zugangsdaten und wichtige Einstellungen notieren.

Die Installation ist auch beim Treten möglich. Bluetooth und externe Leistungssteuerung werden erst bei ausdrücklicher Installation vorübergehend getrennt. Der Dongle sendet keinen Stopp- oder Wattbefehl an das Cockpit. Sein RAM-Trainingsverlauf und quittierte temporäre Anzeigen gehen beim Neustart verloren; die App muss sich erneut verbinden. Das Webinterface zeigt Fortschritt an und prüft nach dem Neustart Version und Erreichbarkeit. Eine erneute Anmeldung kann notwendig sein. Ein Training auf Apple Watch oder in einer externen App wird nicht automatisch beendet.

Falls der Dongle nicht mehr erreichbar ist, bleibt der [USB-Web-Flasher](https://50watt.github.io/daum-ble/) die Wiederherstellungsoption. Einstellungen nicht löschen, sofern kein Werksreset gewünscht ist. Nach einem Versionswechsel WLAN, Bluetooth und Training prüfen. [Releases und Prüfsummen](https://github.com/50watt/daum-ble/releases) · [Technische Details zum Update](technik.md#firmware-update-und-rollback).

## Konfiguration und Diagnose

Über das Zahnrad sind Personen und Cockpit-Uhr, WLAN, Bluetooth und Web-Passwort, Firmware-Update und Neustarts erreichbar.

**Cockpit-Uhr stellen:** Im Stillstand „Uhr stellen“ öffnen. Datum und Uhrzeit eingeben oder mit „Aktuelle Gerätezeit einsetzen“ vom iPhone, iPad oder Computer übernehmen. Mit „Cockpit-Uhr stellen“ übertragen. Alternativ lässt sich die über NTP synchronisierte Internetzeit des Dongles direkt übertragen. Unter „Automatische Synchronisierung“ ist der einmalige Abgleich beim Dongle-Start standardmäßig aktiv (Zeitzone Mitteleuropa). Andere Zeitzonen sind auswählbar. Der Abgleich erfolgt nur in den ersten fünf Minuten, im Stillstand und nach erfolgreichem NTP-Abgleich. Ohne WLAN oder Internet bleibt die Cockpit-Uhr unverändert. Ist die Cockpit-Uhr beim Start sehr stark verstellt, erscheint auf der Training- und Konfigurationsseite ein Hinweis auf eine möglicherweise schwache Stützbatterie. Die Uhr nach erneutem Ausschalten prüfen.

Bei einer Störung zuerst die Verbindungssymbole prüfen. „Diagnose und Support“ enthält die technische Ansicht und einen lokalen JSON-Download. Der Bericht enthält Firmware, Betriebszeit, Speicher, WLAN-Signal, RS232- und Bluetooth-Zähler, Trennungsgründe und Web-Latenz. Persönliche Daten, WLAN-Name, Adressen, Passwörter und Rohtelegramme werden nicht exportiert. Vor einer Weitergabe prüfen. Der Bericht wird nicht automatisch übertragen.

## Bei Problemen

- **Cockpit bleibt dunkel:** Stromversorgung prüfen. Im Praxistest half ein kurzer Druck auf die Reset-Taste am Cockpit (unten), um das Display wieder zu aktivieren. Kein Werksreset des Dongles. Falls es wieder passiert, Daum ausschalten, Dongle trennen und Ursache prüfen.
- **Webinterface nicht erreichbar:** IP-Adresse im Router nachsehen. Dongle bei beendetem Training neu starten oder USB-Konsole nutzen (siehe [Diagnose](technik.md#diagnose-und-webserver)).
- **WLAN ändern:** siehe [WLAN einrichten](#3-optional-wlan-einrichten).
- **Bluetooth-Sensor nicht sichtbar:** in der jeweiligen App bzw. auf der Uhr nach `daum-xxxxxx` suchen. Ein bereits gekoppeltes Gerät kann noch den früheren Namen anzeigen.

[Fehler melden](https://github.com/50watt/daum-ble/issues).

In Training und Fitness+ zum Personenwechsel im Stillstand auf den aktuellen Namen tippen und Person 1–4 wählen. Die Profildaten werden automatisch neu am Cockpit gelesen. Bestehende Trainingsverlaufsdaten im Dongle werden beim Wechsel zurückgesetzt.
