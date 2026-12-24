# Hanny Motion Control 0.10 – Pause, Fortsetzen und Motorabschaltung

**Zuerst ANSCHLUSS_UND_ERSTTEST.md lesen.** Motorversorgung für die Erstprüfung abklemmen.
- firmware/MotionControl/: ArduinoDroid-Sketch mit sieben Dateien. Alle Dateien in denselben Sketchordner kopieren.
- mobile/: Android-Quellprojekt (WLAN direkt / Router, USB, Demo).
- .github/workflows/android.yml: vorhandener GitHub-Actions-Workflow. Ein Push auf main baut das Android-Quellprojekt in mobile/ direkt. Das Artefakt MotionControl-Android-APK steht nach erfolgreichem Build unter Actions bereit. MotionControl_V06_GitHub.zip bleibt als früherer Stand erhalten und wird bei vorhandenem mobile/ nicht entpackt.
- Tablet_Vorschau.html: Oberfläche als lokale Demo; reale WLAN-Steuerung direkt über ESP32-Webserver.
- tests/: C++- und JS-Tests, Stubs nicht auf ESP32 installieren.
- USB_STATUS_TEST.txt: Nur-Lese-Test bei ausgeschalteter Motorleistung.

## Neu in 0.10
- Stopp während Aufnahme oder Eilgang: beide Achsen bremsen entlang derselben Bahn; Pause hält die Position und Motorströme. Weiter startet eine neue Rampe für die Reststrecke, ohne auf A/B oder den ersten Zoomwert zu springen. Reset verwirft nur die Fahrt, nicht die Koordinaten.
- Beim normalen Halt von Jog oder Referenzfahrt werden die Motoren dagegen sofort deaktiviert; Referenzen sind danach ungültig.
- A/B-Referenzbuttons einzeln gesperrt, sobald die jeweilige Referenz gültig ist. Zoomreferenz gesperrt, sobald der Nullpunkt gültig ist; Startbrennweite bleibt separat anfahrbar.
- Sofortstopp / physischer Not-Aus: STEP sofort aus, TMC2209 ENN HIGH, neuer DM542T ENA-Ausgang GPIO21 HIGH. Letzte gezählte Position wird gespeichert, aber nach Freigabe der Motoren nicht als tatsächliche Position übernommen. Neue Freigabe und Referenzierung erforderlich; kein automatischer Wiederanlauf. Unabhängiger physischer Not-Aus muss beide Antriebsversorgungen sicher abschalten. ENA allein ist kein Sicherheitskreis.
- **Neu verdrahten:** GPIO21 an DM542T ENA− über den dokumentierten Pegeltreiber, ENA+ an 5 V (nur für bestätigte 5-V-Eingangskonfiguration, V4.0). 250 ms Freigabeverzögerung. Siehe Anschlussanleitung.
- Firmware und App gemeinsam aktualisieren. WLAN und USB unverändert. Hosttests simulieren die Pulsfolgen; echte Mechanik nicht getestet.

## Neu in 0.9
1. Schlittenprofil: ungefähre Schienenlänge und tatsächliche Pulse/mm, Referenzgeschwindigkeit (Standard 2,5 mm/s), Eilgang (Standard 100 mm/s), maximale Fahrgeschwindigkeit (Standard 200 mm/s), Rampen speichern.
2. Motorfreigabe. Auto-Referenz A und Auto-Referenz B in beliebiger Reihenfolge. Beide suchen den NC-Schalter, fahren frei, tasten langsam erneut an und fahren wieder frei. Die gemessene **nutzbare Strecke** zwischen den freigefahrenen Punkten wird automatisch gespeichert. Kein Schnelllauf auf den Schalter.
3. Richtung A→B oder B→A wählen; „Eilgang zu A/B“ bringt den Schlitten mit Rampen zum Start. Zoom bleibt unverändert. „Start“ erst am passenden Punkt (beide Referenzen erforderlich).
4. Zoom: mit AS5600 EIN, eingelernter Kennlinie und gültiger Motorübersetzung „Zoom automatisch referenzieren / Start anfahren“ drücken. Die aktuelle Winkelposition wird übernommen, danach zur gewählten Startbrennweite gefahren (200 Pulse/s). Diese Bewegung wird überwacht. Bei AS5600 AUS zunächst manuell die eingelernte Nullmarke einstellen und bestätigen; anschließend Startbrennweite anfahren. Es gibt keinen blinden Lauf auf den Objektivanschlag.
5. Referenzgeschwindigkeit ist auf 30 mm/s und 2000 Pulse/s begrenzt; Feinanfahrt maximal 100 Pulse/s, Freifahren maximal 200 Pulse/s. Eilgang bleibt unter dem eingestellten Gesamtlimit und Pulsbudget. Einstellungen überleben Neustart; reale Positionsreferenzen nicht.
6. USB, WLAN, magnetischer Sensor optional, RGB-LED und GC9A01 bleiben erhalten. Display zeigt REFERENZ A/B, EILGANG oder ZOOM REFERENZ. Pins unverändert.

## Geschwindigkeitsänderungen aus 0.8
- Schlitten: neues Standard-Geschwindigkeitslimit 200 mm/s, Wunschgeschwindigkeit zunächst weiterhin 50 mm/s. Bestehende gespeicherte Limits bleiben absichtlich erhalten: Schlitten → Max. Geschwindigkeit → 200 → Schlittenprofil speichern.
- Reale Firmware-Sollpulsrate bis 20.000 Pulse/s (vorher 3.500); bei 80 Pulsen/mm entsprechen 200 mm/s 16.000 Pulsen/s. App und Weboberfläche berücksichtigen den vom Controller gemeldeten Pulsraten-Grenzwert; höhere Schrittauflösung senkt das nutzbare Limit. Alte Firmware bleibt auf 3.500 Pulse/s begrenzt.
- Rampen, Zoom-Pulsgrenze und Watchdog-Zeiten aus 0.8 beibehalten; Anschlusspins bleiben gleich. 200 mm/s erst nach schrittweiser mechanischer Prüfung und Messung der Pulsausgabe einsetzen. Bei 80 mm/s² braucht allein die Bremsrampe aus 200 mm/s 250 mm.
- Host-Simulation: 800 mm hin und zurück, je 6,5 s einschließlich Rampen, 16.000 Pulse/s in der Konstantfahrt, synchronisierter Zoom; kein Realhardware-Nachweis.

## Funktionen aus 0.7
- Objektiv: AS5600 EIN/AUS, gespeicherte Wahl. Standard AUS. Zwei getrennte Kalibrierbibliotheken; V06-Schrittkennlinien bleiben erhalten, Sensorwerte neu einlernen. Umschaltung nur mit gesperrten Motoren.
- EIN: absolute Winkelmessung am Zoomring, aktuelle Brennweite aus der Kennlinie, tatsächliche Position überwacht die Motorschritte. Fehler führt bei Zoomfahrt zum Abbruch; keine automatische Umschaltung ohne Sensor.
- AUS: manuelle Referenz und Schrittzählung, kein Magnet erforderlich; Brennweite nur geschätzt.
- Rundes GC9A01-SPI-TFT falls Adafruit GC9A01A, Adafruit GFX und Adafruit BusIO installiert sind. Sonst kompilierbarer Display-freier Modus. GPIO14–18. AS5600 SDA/SCL GPIO6/7. Motorpins unverändert.

## Sofortiger WLAN-Test nach Firmware-Flash
Motorleistung AUS. Mit Hanny-Motion (Testpasswort MotionSetup26) verbinden, Browser http://192.168.4.1/ öffnen. Motoren bleiben gesperrt. Kein Android-Build notwendig für WLAN.
USB erfordert die native APK: Android Studio, SDK 35, JDK 17, Gradle 8.9, Ordner mobile importieren, Debug-APK bauen, oder GitHub-Workflow verwenden. Die installierbare APK wird von GitHub Actions erzeugt; siehe Actions-Artefakt der aktuellen Version.

## Prüfstatus
Host-C++-Syntaxprüfung mit und ohne gemockte Display-Bibliothek, C++-Tests zu Encoder, Display-Texten, Referenzen, Grenzen, Watchdogs, JS-Regressionsprüfungen. Keine echte ESP32-Toolchain hier und kein physischer Motor-/Sensor-/Display-Test. Erst sichere mechanische und elektrische Inbetriebnahme. Für das tatsächliche Display-Modul ggf. Foto/Pinaufdruck prüfen. Unabhängiger physischer Not-Aus notwendig.
