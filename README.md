# Hauptuhr – Bedienungsanleitung

Das Änderungsprotokoll zum veröffentlichten Projektstand steht in [CHANGELOG.md](CHANGELOG.md).

## Display

In der zweiten Displayzeile steht rechts:

- `S` für Sommerzeit
- `W` für Winterzeit

Die Anzeige beschreibt die aktuell geltende Saison. Sie bleibt auch nach einem Neustart erhalten.

## Tasterbedienung

Beim Einschalten kann mit Taste `BUTTON_B` die manuelle Einstellung der Tochteruhr gewählt werden. In diesem Einstellmodus stellt `BUTTON_A` schnell und `BUTTON_B` langsam weiter; `QUITT` bestätigt die Stellung auf 0:00. Anschließend wird die Tochteruhr mit der Mutteruhr abgeglichen.

Im normalen Betrieb öffnet `QUITT` das Menü:

- `BUTTON_B`: RTC über das Menü einstellen
- `BUTTON_A`: Tochteruhr abgleichen
- `QUITT`: Eingabe bestätigen

Während eine RTC-Eingabe im Menü läuft, kann stattdessen ein vollständiger serieller `TIME`-Befehl gesendet werden. Die Tastereingabe wird dann abgebrochen, damit sie den seriell gesetzten RTC-Wert nicht überschreibt.

## Serielle Bedienung

Serielle Verbindung: **9600 Baud, 8 Datenbits, keine Parität, 1 Stoppbit (9600 8N1)**. Befehle mit Zeilenende senden. `HELP` zeigt die Befehlsübersicht.

| Befehl | Funktion |
| --- | --- |
| `HELP` | Befehlsübersicht |
| `STATUS` | RTC-Zeit, DST-Automatik, Saison (`S`/`W`) und den von der Firmware geführten Tochterzeit-Stand anzeigen |
| `DST ON` | Automatische Sommer-/Winterzeitumstellung einschalten und speichern |
| `DST OFF` | Automatische Umstellung ausschalten und speichern |
| `TIME YYYY-MM-DD HH:MM:SS` | RTC mit lokaler Zeit stellen; gültige Jahre: 2000–2099 |
| `SYNC` | Tochteruhr jetzt mit der RTC abgleichen |
| `DAUGHTER HH:MM` | Tatsächlich angezeigte Tochterzeit eingeben; kleine Abweichungen werden automatisch korrigiert |
| `DAUGHTER HH:MM CONFIRM` | Eine zuvor angefragte größere Korrektur bestätigen; dabei die Tochterzeit erneut ablesen und eingeben |
| `DAUGHTER CANCEL` | Eine ausstehende Bestätigung verwerfen |

Beispiel für das Zeitformat: `TIME 2026-12-28 22:50:00`

`TIME` stellt die Mutteruhr/RTC, startet aber nicht automatisch den Tochterabgleich. Danach bei Bedarf `SYNC` senden.

Der Wert für `DAUGHTER HH:MM` muss die aktuell auf der Tochteruhr angezeigte Zeit sein. Die Firmware vergleicht diese mit der RTC-Zeit und sendet bei bis zu 10 Minuten Rückstand automatisch die nötigen Minutenimpulse. Bei mehr als 10 Minuten Rückstand wird zunächst eine Bestätigung verlangt; die Tochterzeit muss dafür erneut abgelesen werden. Abweichungen von 12 Stunden oder mehr werden als vorausliegend/unklar abgelehnt, weil die Firmware nur vorwärts stellen kann und die Tochteruhr keine Datumsanzeige hat. `PULSE +N` wurde entfernt, damit manuelle Impulse den internen Tochterzeit-Stand nicht ohne Kenntnis der tatsächlichen Anzeige verschieben.

Die `Tochter (Modell)`-Zeit in `STATUS` ist der von der Firmware geführte Stand, keine direkte Ablesung der physischen Uhr. Die Firmware kann einen mechanisch nicht ausgeführten Impuls nicht selbst erkennen.

Wenn die RTC beim Abgleich hinter der Mutter-/Tochterzeit liegt, halten beide Uhren gemeinsam an, bis die RTC dieselbe Zeit erreicht. Die Wartezeit wird anhand der RTC bestimmt.

## Automatische Zeitumstellung

Bei aktivierter DST-Automatik gelten die EU-Regeln:

- Letzter Sonntag im März: 02:00 wird auf 03:00 vorgestellt.
- Letzter Sonntag im Oktober: 03:00 wird auf 02:00 zurückgestellt.

Die Automatik ist beim ersten Start aktiviert. `DST ON`/`DST OFF` bleibt über Neustarts gespeichert. Der Wechsel wird auch auf die Tochteruhr angewendet.
