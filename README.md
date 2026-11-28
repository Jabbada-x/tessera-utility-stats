<a href="https://www.buymeacoffee.com/Jabbada" target="_blank"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy Me a Coffee" style="height: 60px !important;width: 217px !important;" ></a>

# Utility statistics for Tessera

Read the day’s electricity, solar, battery, gas or water total on a Tessera screen. A second line compares yesterday. The chart shows two to seven completed calendar days, oldest on the left. Each tile shows a dashboard category or a chosen meter. Electricity is displayed in kWh. Use this tile to compare completed days across meters, including gas and water.

## Set up

1. In Tessera under **Plugins**, select **Utility statistics**, add it to a screen and wait for its firmware build and installation.
2. In **Layout**, place a **Utility statistics** tile, choose a dashboard source and save the layout. A custom tile name is optional.
3. Place more tiles for other meters. Choose **2×2** for today, yesterday and a compact chart where space permits. Use **2×3** or larger for a larger chart with room for more labels.
4. To override the sum of matching meters, select the desired sensor under **Meter**. Alternatively enter the exact **Statistic ID**, which takes priority over the picker. Home Assistant lists IDs under Developer tools → Statistics. This option also supports external statistics, or a dedicated house-consumption meter.

| Source | What is counted |
|---|---|
| Grid import / export | Electricity drawn from / returned to the grid, separately |
| Solar yield | Energy produced by the configured PV meters |
| Home use | Direct home meter, otherwise grid import + solar + battery discharge − export − charge |
| Battery charge / discharge | The battery’s respective total energy counters |
| Gas | Metered gas volume or energy, as recorded |
| Water | Metered water volume |

## Where the values come from

The screen asks Tessera to read the Energy dashboard preferences, then asks Recorder for the chosen meter’s metadata and daily **change**. An explicit ID skips discovery. No extra integration, YAML helper, long-lived token or external service is required. The three declared Home Assistant WebSocket commands are read-only. Data stays in Home Assistant and Tessera.

The current day is provisional and can lag the meter by a statistics interval. Data refreshes every 15 minutes while the tile is on screen. Keep the screen and Home Assistant in the same time zone. A gap in the chart means missing data, a thin bar means a measured zero. Choose the number of days, bars or line, and a theme colour. Enable value labels and type a highlight threshold in the display unit. Leave it blank or enter zero to turn highlighting off. Tall bars carry their value inside. Short bars and points have labels above them when space permits. Tap a day to read its exact value. On a 2×2 tile, this replaces yesterday’s line until you tap that day again. Missing contributions leave that day blank. Gas volume and gas energy require separate tiles.

“Select a meter” means there is no matching configured counter. “Choose a meter” means an automatic ID reaches Tessera’s transport text limit. For very large Energy configurations, specifying the ID also bypasses truncation. “Check source” means the request failed, the meter lacks cumulative statistics, or its display unit is missing. A dash for today can occur before Recorder has a first interval.

## Hardware validation

Plugin 0.2.1 was tested with Tessera 0.68.0 on 4-, 7- and 10-inch Guition displays in light and dark mode. See [validation and publication](VALIDATION.md) for the results and Community listing steps.
