# Verbrauchsstatistik für Tessera

Wie viel Wasser wurde heute verbraucht? Wie hoch war der PV-Ertrag gestern? Die Kachel liest die Tageswerte der ausgewählten Quelle aus den Langzeitstatistiken von Home Assistant. Mehrere Kacheln können unterschiedliche Zähler zeigen.

## Einrichten

1. Öffne in Tessera **Plugins**, füge **Verbrauchsstatistik** einem Display hinzu und warte auf den Firmware-Build. Zum Testen vor der Katalogaufnahme wähle **Mit Link hinzufügen** und verwende die URL dieses Repositorys.
2. Platziere in **Layout** die Kachel **Verbrauchsstatistik**. Wähle unter **Dashboard-Quelle** beispielsweise **Wasser**, **Gas**, **Netzbezug** oder **PV-Ertrag**. Die Kachel findet die konfigurierten Zähler und summiert sie je Quelle.
3. Für einen Einzelzähler wähle unter **Zähler** den gewünschten Sensor. Für externe Statistiken kannst du die **Statistik-ID** eintragen. Eine eingetragene ID hat Vorrang. Du findest sie in Home Assistant unter **Entwicklerwerkzeuge → Statistik**.
4. Gib der Kachel bei Bedarf einen kurzen Namen, etwa **Heizgas** oder **Warmwasser**. Speichere das Layout und sende es an das Display.

## Anzeige

| Größe | Inhalt |
|---|---|
| 2×2 | Heutiger Tageswert, gestriger Vergleichswert und kompakter Verlauf bei ausreichender Höhe |
| Ab 2×3 | Größerer Verlauf mit Platz für mehr Zahlen und einer eigenen Zeile für den gewählten Tag |

Ein dünner Balken steht für einen gemessenen Nullverbrauch. Eine Lücke kennzeichnet einen fehlenden Tageswert. Bei m³ zeigt die Kachel drei Nachkommastellen. So bleibt ein Liter sichtbar. Der laufende Tag umfasst die bereits von Home Assistant verarbeiteten Statistikintervalle. Eine sichtbare Kachel fragt alle 15 Minuten neu ab.

## Quellen

Netzbezug und Einspeisung, PV-Ertrag, Akkuladung und Akkuentladung lassen sich einzeln anzeigen. Stromwerte erscheinen in kWh. Mehrere PV- oder Gaszähler werden je Tag addiert. **Hausverbrauch** verwendet einen Hauszähler, sofern vorhanden. Sonst berechnet die Kachel Netzbezug + PV-Ertrag + Akkuentladung − Einspeisung − Akkuladung. Fehlt ein benötigter Tageswert, bleibt der Tag offen. Gasvolumen und Gasenergie lassen sich ohne Umrechnungsgrundlage nur getrennt anzeigen.

**Diagramm einstellen:** Wähle zwei bis sieben abgeschlossene Tage, Balken oder Linie und eine Farbe. Gib die Schwelle in der Anzeigeeinheit ein, z. B. `0,300` für m³ oder `10` für kWh. Leer oder `0` schaltet die Markierung aus. Ab der Schwelle wird der Balken oder Linienpunkt hervorgehoben. Zahlen stehen bei ausreichend Platz im Balken, über kurzen Balken oder über den Linienpunkten. Tippe auf eine Tagesposition für den genauen Wert. Bei 2×2 ersetzt er die Zeile für gestern. Erneutes Antippen stellt den gestrigen Vergleich wieder her. −1 d steht für gestern.

Die Kommunikation läuft über Tessera und Home Assistant. Für die Kachel sind keine zusätzlichen YAML-Helfer oder Zugangsschlüssel erforderlich. Display und Home Assistant sollten dieselbe Zeitzone verwenden.

## Auf Hardware getestet

Plugin 0.2.1 wurde mit Tessera 0.68.0 auf Guition-Displays mit 4, 7 und 10 Zoll im Hell- und Dunkelmodus erfolgreich getestet. Die Ergebnisse und die Schritte für die Veröffentlichung im Community Store stehen im [Prüfprotokoll](VALIDATION.md).
