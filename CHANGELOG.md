# Änderungsprotokoll

## Aktueller Stand – erste GitHub-Veröffentlichung

Dieses Protokoll fasst die Änderungen des aktuellen Projektstands zusammen. Der Projektordner hatte zuvor keine Git-Historie; es werden daher keine früheren Einzel-Commits oder Zeitpunkte vorgetäuscht.

- Tochteruhr-Abgleich über einen eigenen, impulsbasierten Zeitstand ergänzt, damit Korrekturen nicht wiederholt angewendet werden.
- Automatische Umstellung nach EU-Regeln ergänzt: letzter Sonntag im März von 02:00 auf 03:00 und letzter Sonntag im Oktober von 03:00 auf 02:00.
- DST-Automatik und aktive Saison werden im EEPROM gespeichert; der Status bleibt über Neustarts erhalten.
- Serielle Bedienung für Status, DST ein/aus, RTC stellen und Tochteruhr-Abgleich ergänzt.
- Anzeige von `S` (Sommerzeit) beziehungsweise `W` (Winterzeit) am rechten Rand der zweiten Displayzeile ergänzt.
- Bedienungsanleitung für Taster, Display und serielle Befehle in `README.md` ergänzt.
- Rechtschreibung und Verständlichkeit der Projektkommentare geprüft und verbessert; Lizenz- und Urheberrechtshinweise der eingebundenen Bibliotheken beibehalten.
- Beim RTC-Abgleich warten Mutter- und Tochteruhr gemeinsam, wenn die RTC hinterherläuft; die Wartezeit richtet sich nach der RTC.
- Serieller Einmalbefehl `PULSE +N` ergänzt: 1–10 Tochterimpulse mit intern alternierender Polarität, ohne die Mutterzeit zu verändern.

### Verifikation

- Für ATmega328P kompiliert und auf der Hardware programmiert; Flash-Inhalt per avrdude verifiziert.
- Serieller Live-Status auf der Hardware geprüft.
- DST-Grenzfälle für Saisonbestimmung geprüft; ein realer Zeitwechsel wurde nicht ausgelöst.
