# Hanny Motion Control 0.9 – Anschluss und Erstinbetriebnahme

## Hardware und Status
ESP32-S3 N16R8, DM542T für Schlitten, TMC2209 StepStick (VIO/STEP/DIR/EN) für Zoom, zwei mechanische Endschalter COM/NC. Firmware erzeugt echte STEP/DIR-Impulse; optional AS5600 und GC9A01-Runddisplay. Die Software ist am PC mit simulierten GPIOs und Timern getestet, nicht am ESP32 oder den realen Motoren. Es ist eine Inbetriebnahme-Version, keine zertifizierte Sicherheitssteuerung. Die native Android-App ist im Quellcode enthalten; die installierbare APK wird durch GitHub Actions separat gebaut. Die ESP32-Weboberfläche ist nach erfolgreichem Flashen direkt am Tablet verfügbar. Alle Anschlüsse unten sind GPIO-Nummern, keine Positionen am Stecker.

## Anschlussbelegung (fest im Sketch `motion_hw.h`)

| ESP32-S3 | Anschluss | Funktion |
|---|---|---|
| GPIO 4 | DM542T PUL− über NPN-Pegeltreiber | STEP Schlitten |
| GPIO 5 | DM542T DIR− über NPN-Pegeltreiber | DIR Schlitten |
| GPIO 21 | DM542T ENA− über NPN-Pegeltreiber | HIGH = Motorstrom aus (V4.0); LOW = freigegeben |
| GPIO 6 | AS5600 SDA | I²C-Daten 3,3 V |
| GPIO 7 | AS5600 SCL | I²C-Takt 3,3 V |
| GPIO 8 | TMC2209 STEP | STEP Zoom |
| GPIO 9 | TMC2209 DIR | DIR Zoom |
| GPIO 10 | TMC2209 EN / ENN | LOW = aktiviert, HIGH = deaktiviert |
| GPIO 11 | Endschalter A, NC | LOW = geschlossen, HIGH = offen/aktiv |
| GPIO 12 | Endschalter B, NC | LOW = geschlossen, HIGH = offen/aktiv |
| GPIO 13 | NC-Hilfskontakt des unabhängigen Not-Aus-Kreises | LOW = geschlossen, HIGH = offen/Not-Aus |
| GPIO 14 | GC9A01 SCL/SCK | SPI-Takt |
| GPIO 15 | GC9A01 SDA/MOSI | SPI-Daten (kein I²C) |
| GPIO 16 | GC9A01 DC | Data/Command |
| GPIO 17 | GC9A01 CS | Chip Select |
| GPIO 18 | GC9A01 RES/RST | Reset |
| GND | Logik-Masse und trockene Schaltkontakte COM | Bezugspotential |
| 3V3 | TMC2209 VIO, AS5600, GC9A01 (nur 3,3-V-kompatible Module), Pull-ups | 3,3-V-Logik |
| USB | native USB-Datenbuchse oder USB-UART-Buchse passend zu Serial | Tabletverbindung |

GPIO 19/20 bleiben frei für natives USB. GPIO 38/48 bleiben für die Board-RGB-LED reserviert, GPIO 33–37 für die Modul-/Speicherbelegung. LEDs und Pinlage des konkreten Boards anhand des Aufdrucks prüfen; GPIO21 ist neu für DM542T ENA.

## GC9A01(A) – rundes SPI-Display (optional, 240 × 240)
Annahme: übliches 7/8-poliges 1,28-Zoll-Modul mit GND, VCC, SCL, SDA, RES, DC, CS und optional BL/BLK. GND an GND, VCC an 3V3 **sofern das Modul für 3,3 V vorgesehen ist**. SCL/SDA hier sind SPI und gehen an 14/15, nicht an den AS5600-I²C-Bus. BL/BLK nur gemäß Modulbeschriftung/Datenblatt (bei 3,3-V-tauglichem, aktiv-hohem Backlight-Eingang an 3V3; sonst offen lassen und prüfen). Keine 5 V an ESP-Pins. Bei abweichendem Modul, z.B. Touch- oder 4-Pin-Version, erst Foto/Pinbelegung prüfen.

In ArduinoDroid die Bibliotheken **Adafruit GC9A01A**, **Adafruit GFX Library** und **Adafruit BusIO** installieren. SPI ist im ESP32-Core. Ohne diese Bibliotheken wird der Sketch mit deaktivierter Display-Ausgabe gebaut. Kein separates Grafikprogramm erforderlich. Display zeigt Steuerclient (USB/WLAN), Brennweite, Schlittenposition und Zustand. Tilde ~ vor einer Brennweite bedeutet Schätzung im Schrittmodus. Anzeige ist kein sicherheitsgerichtetes Signal. Display-Update höchstens 5 Hz, Motor-Timer läuft unabhängig. Initialisierung vor Motorfreigabe. Die reale SPI-Kommunikation und das konkrete Display sind noch nicht getestet.

## AS5600 (optional)
3V3 → VCC nur bei 3,3-V-kompatiblem Modul, GND → GND, SDA → GPIO6, SCL → GPIO7. I²C-Adresse 0x36. Pull-ups müssen zu 3,3 V führen, niemals zu 5 V; falls keine vorhanden, je 4,7 kΩ an SDA/SCL nach 3V3. OUT/DIR bleiben unbenutzt, sofern das konkrete Modul DIR bereits definiert; Datenblatt prüfen. Magnet diametral magnetisiert, mittig über Chip, Sensor fest, Magnet mit Messzahnrad formschlüssig verbunden. Mechanik so übersetzen, dass der gesamte Zoomweg unter einer Sensorumdrehung bleibt; auf ausreichenden Abstand zu mechanischen Anschlägen und Rutschkupplung achten. Keine Fahrt gegen den Objektivanschlag.

In App: **Objektiv → AS5600 EIN / AUS**. Standard AUS, wird im Flash gespeichert. Wechsel nur im Stillstand und mit gesperrten Motoren. Kalibrierbibliotheken getrennt (Schrittmodus behält V06-Daten; Sensorbetrieb benötigt neue Punkte). Bei AUS keine I²C-Sensorabfrage und keine Sensorüberwachung. Im EIN-Modus wird Sensorverlust/Positionsabweichung bei Zoomfahrt als Fehler behandelt, **kein automatischer Wechsel auf Schrittmodus**.

## DM542T – 5-V-Logik, nicht direkt an ESP32 anschließen
Die STEP/DIR-Optoeingänge des DM542T benötigen die passende Eingangsspannung, nicht 3,3-V-GPIO direkt. Bei der V4-Revision den Logikschalter S2 für 5 V einstellen (bei anderen Revisionen anhand des Aufdrucks/Handbuchs prüfen). Verwende eine geregelte 5-V-Logikversorgung, nicht den Motorstromanschluss, und drei NPN-Schalttransistoren (z.B. BC337/2N2222 mit überprüfter Pinbelegung). Pro Signal:

```
ESP GPIO4 -- 1 kΩ -- Basis Q1     Q1 Kollektor -- PUL−
                         |        Q1 Emitter   -- Logik-GND
                       10 kΩ
                         |
                      Logik-GND
5 V Logik ------------------------------------- PUL+

ESP GPIO5 -- 1 kΩ -- Basis Q2     Q2 Kollektor -- DIR−
                         |        Q2 Emitter   -- Logik-GND
                       10 kΩ
                         |
                      Logik-GND
5 V Logik ------------------------------------- DIR+
```

ESP-GND mit Logik-GND verbinden. Die geregelte 5-V-Logikversorgung darf bei USB-Betrieb nicht unkontrolliert in den USB-VBUS zurückspeisen; niemals 5 V an ESP-GPIO. Die 10-kΩ-Basis-Pulldowns verhindern ein unbeabsichtigtes Schalten beim Reset. DM542T V4.0: ENA+ an 5 V (S2 in bestätigter 5-V-Stellung), ENA− an Kollektor Q3. GPIO21 über 1 kΩ an Basis Q3, Emitter an Logik-GND; statt Pulldown einen 4,7-kΩ-Pull-up nach 3,3 V am GPIO21 (vor Basiswiderstand) verwenden. HIGH aktiviert den Optokoppler und deaktiviert den Motorstrom, LOW gibt frei. Datenblatt der tatsächlichen Treiberversion prüfen. Bei Firmware-Start und Sperre ist GPIO21 HIGH; 250 ms Wartezeit nach Freigabe. Die unabhängige physische Sicherheitsabschaltung beider Motorversorgungen bleibt zwingend erforderlich; ENA ist keine sicherheitszertifizierte Abschaltung. Bei abgeschaltetem Haltemoment können ungesicherte geneigte Achsen selbstständig bewegen. Motorleitungen nicht unter Spannung trennen.

Motorwicklungen an A+/A− und B+/B− gemäß Motorblatt; Wicklungspaare messen, Farben nicht raten. Motorversorgung an die vom jeweiligen Treiber beschrifteten Leistungsanschlüsse, passende separate Stromversorgung, Stromgrenze/Mikroschritte gemäß Motor und Treiber. Nie Motorstecker bei eingeschalteter Leistung abziehen/stecken. Motorstrom nicht über das ESP-Board führen.

## TMC2209 StepStick – 3,3-V-Logik
- 3V3 → VIO/VDD (nur bei Modul mit separater 3,3-V-kompatibler Logikversorgung; Modulaufdruck prüfen), GND → Logik-GND.
- GPIO8 → STEP, GPIO9 → DIR, je 10 kΩ Pulldown an GND. GPIO10 → EN/ENN, zusätzlich 10 kΩ Pull-up nach VIO (deaktiviert beim Boot).
- VM/VMOT und Leistungs-GND an passende Motorversorgung gemäß StepStick-Datenblatt, Stützkondensator nahe Modul, Kühlung und Motorstromgrenze gemäß konkretem Board und NEMA17. Masseführung und Versorgung gemäß Modul. TMC2209-Chip hat einen anderen zulässigen Versorgungsspannungsbereich als DM542T; niemals aus der DM542T-Maximalspannung auf den StepStick schließen. STEP/DIR-Anschluss direkt nur für dieses 3,3-V-kompatible VIO-Modul. Keine 5-V-Logik auf die ESP-Eingänge zurückführen. UART/DIAG sind nicht benutzt. MS1/MS2 bzw. Treibermodus und Strom passend zum Modul einstellen; Kennlinie in tatsächlichen Pulsen einlernen.
- Die Firmware setzt ENN bei Freigabe LOW und bei Stopp/Fehler HIGH. Dadurch kann der Zoommotor Haltemoment verlieren. Keine vertikalen/lasttragenden Achsen ohne mechanische Sicherung; im Objektivantrieb Rutschkupplung bzw. zuverlässige Drehmomentbegrenzung. Der Zoom hat in dieser Version **keine mechanischen Endschalter**. Softwaregrenzen und Kennlinie schützen nur bei korrekt gesetztem Nullpunkt ohne Schrittverlust.

## Endschalter und Not-Aus
Je Schalter COM → ESP-GND, NC → GPIO11 (A) bzw. GPIO12 (B), NO unbenutzt. Je 4,7 kΩ externer Pull-up nach 3V3; interne Pull-ups aktiv. Normal geschlossen = LOW, gedrückt oder Leitung offen = HIGH. Kurze saubere Signalleitungen, verdrillt, getrennt von Motorleitungen; bei langen/industriellen Leitungen geeignete entstörte 3,3-V-Eingangsschnittstelle. Keine Fremdspannung auf GPIO. GPIO13 analog über separaten potentialfreien NC-Hilfskontakt des Not-Aus. Der Hilfskontakt ist nur Status/Software-Sperre: ein unabhängiger, für die Antriebe dimensionierter Not-Aus-/Sicherheitskreis muss die reale Antriebsenergie sicher unterbrechen und ungewollten Wiederanlauf verhindern. Nicht direkt an Netzspannung anschließen. Nicht den Web-Stopp als physischen Not-Aus verwenden.

## Schnelltest – zuerst ohne Motorleistung
1. In ArduinoDroid den kompletten Ordner `firmware/MotionControl` öffnen (alle sieben Dateien zusammenlassen). Board ESP32S3 Dev Module, Flash 16 MB, OPI PSRAM, CPU 240 MHz, USB CDC On Boot **Enabled** für native USB-Buchse; bei der USB-UART-Buchse ggf. stattdessen CDC On Boot Disabled, damit `Serial` auf UART0 liegt. Upload-Geschwindigkeit bei Schwierigkeiten 115200. Native USB benutzt GPIO19/20, nicht für Motoren verwenden.
2. Kompilieren und flashen. Tablet mit WLAN `Hanny-Motion` verbinden, Passwort `MotionSetup26`, Internetwarnung akzeptieren. Browser `http://192.168.4.1/` öffnen. Die Firmware läuft bereits als Webserver; kein App-Download nötig für WLAN.
3. Board-LED schwach blau. Parameter ändern: doppelt grün bei gültigem Befehl, rot bei abgewiesenem Befehl; in der Softwarefreigabe schwach grün, bei erkanntem Fehler rot. Statusabfragen/Heartbeat blinken nicht.
4. Motorversorgung bleibt zunächst aus. Auf der Schlittenseite beide Endschalter einzeln drücken und ablassen: Anzeige muss offen/geschlossen korrekt wechseln. Not-Aus-Kreis testen. Ohne geschlossenen Not-Aus-Hilfskontakt ist keine Freigabe möglich. Mit Logikanalysator/Oszilloskop STEP/DIR, ENN-Pegel, Stopp, Endschalter und Kabel-/WLAN-Verlust testen. Ohne geprüften physischen Not-Aus keine Motorleistung freigeben.
5. Erst danach mit Motoren **ohne mechanische Last bzw. abgekoppeltem Zoomring** kleine Jog-Schritte testen. GPIO5 Richtung LOW muss Richtung A (negativ) und HIGH Richtung B sein (alternativ `S_INVERT` ändern und neu flashen). GPIO9 separat prüfen, ggf. `Z_INVERT` ändern. Motor erst anschließen/deaktivieren, wenn die Versorgung AUS ist. Endschalterfunktion und mechanischen ausreichenden Brems-/Sicherheitsweg prüfen.
6. Schlittenprofil mit tatsächlicher Riemen-/Rad-/Mikroschritt-Auflösung, geschätzter Strecke, zunächst niedriger Referenz- und Eilganggeschwindigkeit und Rampen speichern. A und B einzeln referenzieren (beliebige Reihenfolge). Der jeweilige NC-Schalter muss stabil öffnen und anschließend wieder schließen. Zwei Anfahrten, abschließendes Freifahren mit etwa 0,5 mm zusätzlichem Abstand, begrenzt auf 5 mm bzw. 500 Pulse. Suchweg höchstens geschätzte Länge plus 10 % (mindestens 20 mm Zusatz), maximal 2 Mio. Pulse und 30 Minuten. Nach beiden Referenzen wird die nutzbare Länge automatisch übernommen. Richtung wählen, Eilgang zum Startpunkt (ohne Zoom) und separat die Aufnahme starten. Beide Referenzen gehen bei Stopp/Fehler/Freigabeverlust oder geändertem Maßstab bzw. Streckenwert verloren.
7. Zum Test einer Schlittenfahrt Zoom deaktivieren, kurze Distanz und niedrige Geschwindigkeit einstellen. Fahrt startet an der aktuellen Position, nicht durch einen Sprung zu A/B. Endschalter, Stopp und Watchdog stoppen die Pulsfolge; nach Fehler, Stopp oder Sperren muss neu referenziert werden. Die Positionsanzeige zählt ausgegebene Schrittpulse, kein Encoder, kein Schrittverlust-Nachweis.
8. Zoomring erst nach korrekter mechanischer Begrenzung/Kupplung vorsichtig einkoppeln. Gewählten Modus kalibrieren:
   - **AS5600 AUS:** Vor jeder Freigabe den Zoomring genau auf dieselbe mechanische Referenzmarke stellen (z.B. 24 mm innerhalb eines sicheren Bereichs). Motorfreigabe, manuellen Nullpunkt setzen (keine Bewegung), kurze Jog-Schritte (max. 100 Pulse je Befehl), markierte Brennweite eingeben und aktuelle Position speichern. Mindestens 2, besser 6 Punkte. Schrittzählung ist keine Rückmeldung; Schrittverluste/Schlupf werden nicht erkannt.
   - **AS5600 EIN:** Motoren sperren, Ring von Hand anfahren, markierte Brennweite eingeben und „Punkt speichern“. Firmware liest aktuellen Sensorwinkel. Mindestens drei monotone Punkte, empfohlen 24/35/50/70/85/105 mm innerhalb der sicheren Grenzen. Zwei benachbarte Messpunkte müssen weniger als 180° auseinanderliegen. Sensorweg unter 3800/4096 Counts. Signierte Pulse pro Sensorumdrehung eingeben, z.B. 200 Vollschritte × 16 Mikroschritte × (40 Zähne Messzahnrad / 20 Zähne Motorritzel) = 6400, negatives Vorzeichen bei entgegengesetztem Drehsinn. Tatsächliche Werte und Vorzeichen ohne Objektivlast prüfen; Standard 0 sperrt Sensor-Zoom. Nach Motorfreigabe übernimmt Firmware die aktuelle Sensorposition, wenn Kennlinie und Übersetzung gültig sind. Manuelle Übernahme ohne Bewegung möglich. Der Button „Zoom automatisch referenzieren / Start anfahren“ synchronisiert die gültige Sensorposition und verfährt zur eingestellten Startbrennweite mit 200 Pulsen/s. Ohne Sensor zuerst die manuelle Referenz an der eingelernten Nullmarke bestätigen, dann Startbrennweite anfahren. Der Sensor erkennt Winkel, nicht native EXIF-Brennweite; diese wird aus den Markierungen interpoliert. Kein aktiv nachregelnder Servoantrieb, sondern Bewegungsüberwachung mit Abbruch.
   - Zoomstart über „Startbrennweite anfahren“ innerhalb der gültigen Kennlinie. Keine automatische Fahrt gegen Objektivanschläge. Erst anschließend Fahrt mit Zoom starten. Schlitten und Zoom werden während der Fahrt synchronisiert. Die Schritt-Kennlinie und Sensor-Kennlinie sind getrennt.

## Schlitten bis 200 mm/s (ab V0.8)
- In Schlittenprofil das maximale Tempo auf 200 mm/s setzen und speichern; bestehende niedrigere Limits bleiben beim Firmware-Update erhalten. Danach Wunschgeschwindigkeit unter Fahrt auswählen. Der Startwert bleibt 50 mm/s.
- Bei Standard 3200 Pulse/40 mm = 80 Pulse/mm: 200 mm/s erfordern 16.000 Pulse/s, unterhalb der neuen Sollgrenze von 20.000 Pulse/s. Das tatsächlich nutzbare Limit hängt von der eingetragenen Kalibrierung ab und wird angezeigt. Keine Mikroschritt-Einstellung am Treiber automatisch geändert.
- Drehzahl und Drehmoment unter Last, die echte Pulsqualität, Schrittverluste sowie Not-Aus-Abstände müssen gemessen werden. Test mit niedriger Geschwindigkeit beginnen und erst nach erfolgreicher Prüfung schrittweise erhöhen. Bei 80 mm/s² benötigt die reguläre Bremsrampe von 200 mm/s auf null rechnerisch 250 mm; ein Endschalter-Stopp ist kein geregelter Bremsvorgang. Bei kurzer Distanz reduziert das Profil die erreichte Spitze automatisch.
- Die Geschwindigkeit des Zoommotors bleibt begrenzt. Bei einer schnellen Dolly-Zoom-Fahrt kann die Kennlinie/Zoomstrecke ein langsameres Fahrprofil erfordern.
- Hosttests bestätigen 800 mm mit 200 mm/s Spitzengeschwindigkeit in beiden Richtungen (6,5 s inklusive Rampen) bei 80 Pulsen/mm, auch synchron mit einem simulierten Zoommotor. Kein Nachweis der realen mechanischen Leistung.

## Motorfreigabe, USB und WLAN
- Keine Bewegung beim Start/Reset/WLAN-Verbindungsaufbau. Motorfreigabe ist explizit und an einen Steuerclient/Transport gebunden (kein kryptografisches Authentifizierungssystem). Nur mit vertrauenswürdigem, nicht öffentlich erreichbarem WLAN nutzen, Testpasswort vor produktiver Nutzung ändern. Ein anderer Client kann den Stopp auslösen, nicht die laufende Fahrt übernehmen.
- Firmware-Watchdog sperrt die Pulsausgabe und verliert Referenzen, wenn der Steuerclient etwa 1,5 s keinen Heartbeat liefert. Separater Motion-Watchdog überwacht den Planer. Bei Fehler oder Sofortstopp werden TMC ENN und DM542T ENA HIGH; nur bei korrekt angeschlossenem ENA wird auch das Haltemoment des DM542T aufgehoben. Normaler Fahrt-Stopp bremst und hält beide Motoren aktiv; Weiter setzt die ursprüngliche Fahrt fort. Keine automatische Wiederaufnahme nach Not-Aus. Das ist keine sicherheitsgerichtete Abschaltzeit; wegen mechanischer Trägheit, möglichem Ausfall und fehlender Schlitten-Encoder unabhängigen Not-Aus und Sicherheitsabstände vorsehen.
- Über WLAN direkt oder Router: im Browser Controller-Webseite nutzen. In der Hauptansicht sind `WLAN direkt`, `WLAN Router`, `USB` und `Demo` auswählbar. Der Button für WLAN Router bzw. die Statusanzeige öffnet die IP- und Netzwerk-Einstellungen. Das Tablet muss manuell im Ziel-WLAN sein. USB und der Android-WLAN-Einstellungsbutton benötigen die native App (nach APK-Build). USB nutzt das gleiche Protokoll und die gleiche Steueroberfläche, WLAN des Tablets bleibt für LUMIX Flow frei. Transportwechsel sperrt spätestens beim fehlenden Heartbeat; erneut mechanisch prüfen, Freigabe und Referenzen setzen.
- USB: Datenkabel/OTG, Tablet muss Host sein, USB-Berechtigung erlauben. ArduinoDroid-Serial-Monitor vorher schließen, da nur eine App den Port gleichzeitig öffnen sollte. 115200, 8N1. Für einen reinen Protokolltest mit Motorleistung AUS kann ein USB-Serial-Terminal die Zeile in `USB_STATUS_TEST.txt` (echte Tabs, abschließender LF) senden. Erwartet: `@1<TAB>200<TAB>{...}` mit Hardwarestatus. Der Browser allein unterstützt in diesem Paket keinen USB-Transport.
- APK bauen: auf Computer Android Studio öffnen, Ordner `mobile` importieren, SDK 35, JDK 17 und Gradle 8.9 installieren/auswählen, Gradle synchronisieren (Google/Maven Central/JitPack), Debug-APK bauen. Alternativ `gradle assembleDebug` im Ordner `mobile`, wenn Gradle 8.9 installiert ist. Ausgabe `mobile/app/build/outputs/apk/debug/app-debug.apk`. APK separat aus dem aktuellen GitHub-Actions-Artefakt beziehen; nicht auf Android-Hardware verifiziert.

## Geprüfte Software und Grenzen
Host-C++-Syntaxprüfung des vollständigen Sketches gegen Test-Stubs; C++-Tests mit simulierten GPIOs/Timern für Freigabe, beide Endschalter, Not-Aus-Eingang, A-Referenz, STEP/DIR-Zähler, Zoom, Grenzen und beide Watchdogs; JavaScript-Tests für reale Statuszustände, Freigabe, USB-Protokoll-Simulation und Objektivverwaltung. Die echte ESP32-Toolchain und der physische Test fehlen hier; keine Messung realer Pulsjitter, Signale, Treiber, thermischer Grenzen oder mechanischer Sicherheit. Timer-Ticks 20 µs, begrenzte Schlitten-Sollpulsrate 20.000/s, Zoom 800/s, Jog/Referenz 200/s, Feinreferenz 100/s. Die Pulsausgabe arbeitet mit zeitdiskreten Sollpositionen und ist noch nicht auf Jitter/Filmqualität gemessen. Keine Strom-/Drehmomentregelung über das ESP, kein Schlitten-Encoder; optional AS5600 am Zoomring. Sensor-/Display-Tests nur mit simulierten Schnittstellen. Anlage erst nach schrittweiser tatsächlicher Prüfung produktiv verwenden.

## Quellen zu den elektrischen Schnittstellen
- Adafruit GC9A01A: https://github.com/adafruit/Adafruit_GC9A01A
- AS5600: https://ams-osram.com/products/sensor-solutions/position-sensors/ams-as5600-position-sensor
- Espressif ESP32-S3-DevKitC-1 v1.1 Pinbelegung: https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html
- STEPPERONLINE DM542T V4.0: https://www.omc-stepperonline.com/download/DM542T_V4.0.pdf
- STEPPERONLINE DM542T ältere Version: https://www.omc-stepperonline.com/download/DM542T.pdf
- Trinamic/Analog Devices TMC2209: https://www.analog.com/media/en/technical-documentation/data-sheets/TMC2209_datasheet_rev1.08.pdf
- Arduino-ESP32 Timer API: https://docs.espressif.com/projects/arduino-esp32/en/latest/api/timer.html

Zusätzlich getestet: Referenzsuche mit simuliertem NC-Kontakt, Freifahren mit bereits offenem A, zweite langsame Annäherung, fehlender Kontakt und blockierter Freifahrweg. Der Browser-Layouttest konnte hier mangels Chromium-Binary nicht starten.

## Pause und Referenzsperren (0.10)
- Normaler Stopp bremst mit der eingestellten Verzögerung bis zum Stillstand. Weiter fährt ab der gespeicherten Stelle; Fahrt verwerfen behält die Position.
- Bereits gültige A/B- und Zoom-Referenzen sind ausgegraut. Nach Sofortstopp/Not-Aus oder Referenzverlust werden sie wieder verfügbar.
- Not-Aus speichert die letzte gezählte Position (NVS) und deaktiviert die Treiber. Bei nachlassendem Haltemoment kann die Mechanik nachlaufen oder von Hand verstellt werden; alte Koordinaten werden nie als bestätigte Referenz zurückgeladen.
