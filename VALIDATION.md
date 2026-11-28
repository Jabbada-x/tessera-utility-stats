# Validation and publication

1. Run the official catalog check and the host tests below. The latter exercise the plugin C++ with ArduinoJson 7.4.2 and a small Tessera transport/display double. They cover different units, routing replies to multiple tiles, a deleted tile, ambiguous or missing sources, a retry, legacy grid configuration, chart gaps and a 25-hour local day.
2. Run the official simulator in light and dark and inspect its report and rendered tiles. Use the fixture in preview.yaml. Confirm compact and tall layouts, missing intervals and large readings. Record warnings and correct layout defects.
3. Install from the repository link in Tessera. Start with one display and allow the build to finish. Check today, yesterday and seven dates against the same individual meter, unit and time zone in Home Assistant. Repeat with solar, grid, gas and water, including a second meter of one kind. Check reconnection and the first hour after midnight.
4. Record actual board, Tessera version, build result, date and visual result here and in README. Previous tests of another plugin do not verify this one.

The maintainer tested plugin 0.2.1 with Tessera 0.68.0 on 28 November 2026.

| Physical board | Run on hardware | Light mode | Dark mode |
|---|---|---|---|
| Guition 4 inch | Passed | Passed | Passed |
| Guition 7 inch | Passed | Passed | Passed |
| Guition 10 inch | Passed | Passed | Passed |

## Commands

From the repository root, with the official tessera-plugins checkout alongside it:

~~~sh
python3 ../tessera-plugins/tools/check.py .
bash tests/run.sh
python3 ../tessera-plugins/tools/preview.py --setup
python3 ../tessera-plugins/tools/preview.py . --strict
python3 ../tessera-plugins/tools/store_image.py .
~~~

Inspect the generated store.png and include it in the release commit. Review flash and memory estimates against the firmware build. Keep the issue tracker enabled. Match the tag and changelog to the manifest version, then create a GitHub release. Submit the prepared publishing/community/utility_stats.yaml as community/utility_stats.yaml in MaxGramser/tessera-plugins from the maintainer account. The catalog follows subsequent releases.

## Test results for 0.1.0

The official catalog check and host regression tests passed on GitHub. A private local replay exercised the tile with eight daily intervals from each of nine real Home Assistant meter statistics. Public test fixtures are synthetic.

The official strict preview built all four reference screen profiles. The catalog image comes from the simulator. After a green validation run, the maintainer can use **Actions → Import verified store image** with its run ID to copy its image into the repository.

## 0.2.0 field feedback

The first physical test of 0.1.0 confirmed water, battery charge and discharge. Grid readings arrived in Wh. Multiple PV and gas meters and a calculated house balance are covered in 0.2.0.

On 28 November 2026, the official catalog check and host tests passed. The strict simulator rendered all four reference screen profiles in light and dark with zero warnings. Its fixture exercises seven water bars (including a zero) and a three-day line with a threshold. [Validation run](https://github.com/Jabbada-x/tessera-utility-stats/actions/runs/46128057681)

## Test results for 0.2.1

The catalog check and host tests passed. The host tests verify the default title, the compact chart’s tap behavior and a typed decimal-comma threshold. The strict simulator rendered all four reference profiles in light and dark with zero warnings. The preview fixture includes both bar and line charts at 2×2. [Validation run](https://github.com/Jabbada-x/tessera-utility-stats/actions/runs/46134024124)

The three Guition tests preceded the release preparation change to the bar-label colours. The release candidate uses documented Tessera colour roles for the labels. The catalog check, host tests and strict simulator passed again after that change. The simulator rendered four reference profiles in both modes with zero warnings. [Release validation](https://github.com/Jabbada-x/tessera-utility-stats/actions/runs/46157701223)

The largest chart creates 24 LVGL objects, including 11 labels, seven blocks and six line segments. The 4,608-byte tile budget leaves room for the tile state and the meter list. The flash declaration is an estimate.
