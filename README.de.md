# Verbrauchsstatistik für Tessera

Wie viel Wasser wurde heute verbraucht? Wie hoch war der PV-Ertrag gestern? Die Kachel liest die Tageswerte eines Zählers aus den Langzeitstatistiken von Home Assistant. Mehrere Kacheln können unterschiedliche Zähler zeigen.

## Einrichten

1. Öffne in Tessera **Plugins**, füge **Verbrauchsstatistik** einem Display hinzu und warte auf den Firmware-Build. Zum Testen vor der Katalogaufnahme wähle **Mit Link hinzufügen** und verwende die URL dieses Repositorys.
2. Platziere in **Layout** die Kachel **Verbrauchsstatistik**. Wähle unter **Dashboard-Quelle** beispielsweise **Wasser**, **Gas**, **Netzbezug** oder **PV-Ertrag**. Bei genau einem passenden Zähler findet die Kachel ihn automatisch.
3. Bei mehreren passenden Quellen wähle unter **Zähler** den gewünschten Sensor. Für externe Statistiken kannst du die **Statistik-ID** eintragen. Eine eingetragene ID hat Vorrang. Du findest sie in Home Assistant unter **Entwicklerwerkzeuge → Statistik**.
4. Gib der Kachel bei Bedarf einen kurzen Namen, etwa **Heizgas** oder **Warmwasser**. Speichere das Layout und sende es an das Display.

## Anzeige

| Größe | Inhalt |
|---|---|
| 2×2 | Heutiger Tageswert in der Einheit des Zählers und gestriger Vergleichswert |
| Ab 2×3 | Bei ausreichender Höhe zusätzlich sieben Balken für die abgeschlossenen Tage, von links nach rechts |

Ein dünner Balken steht für einen gemessenen Nullverbrauch. Eine Lücke kennzeichnet einen fehlenden Tageswert. Bei m³ zeigt die Kachel drei Nachkommastellen. So bleibt ein Liter sichtbar. Der laufende Tag umfasst die bereits von Home Assistant verarbeiteten Statistikintervalle. Eine sichtbare Kachel fragt alle 15 Minuten neu ab.

## Quellen

Netzbezug und Einspeisung, PV-Ertrag, Akkuladung und Akkuentladung lassen sich einzeln anzeigen. Gas und Wasser behalten die von Home Assistant gemeldete Einheit. **Hausverbrauch** verwendet einen expliziten Hauszähler oder eine ausgewählte Gesamtverbrauchsstatistik. Für eine rechnerische Hausbilanz aus mehreren Energieflüssen wird eine passende Gesamtstatistik benötigt.

Die Kommunikation läuft über Tessera und Home Assistant. Für die Kachel sind keine zusätzlichen YAML-Helfer oder Zugangsschlüssel erforderlich. Display und Home Assistant sollten dieselbe Zeitzone verwenden.

Den Stand der Hardwaretests und die Schritte zur Veröffentlichung findest du im [Prüfprotokoll](VALIDATION.md).
