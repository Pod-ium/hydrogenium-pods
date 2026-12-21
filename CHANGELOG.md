# Changelog

## Unreleased

### Repository split
- The PicoPods tree is split into the Pod-ium repositories: this one keeps
  the libraries, the examples, the library tests and the docs; the pods move
  to helium-pods (PodCraft, The Last Bell), carbo-pods (Pod Writer, Pod Files) and
  aurum-pods (PodBoy, PicoPods Web). Their scripted host tests moved with them.
- `cmake/picopods_import.cmake`: pod repositories find the libraries through
  `PICOPODS_PATH` or fetch them with git (`PICOPODS_FETCH_FROM_GIT_TAG`).
- Each repository has its own CI (G-host, G-fw, G-web on pushes and pull
  requests) and release workflow; a pushed tag `v*` now creates the release.
- `tools/build_web.sh` became `tools/build_web_pods.sh` (this repository's
  pods only); the site build is `tools/build_web.sh` in aurum-pods.
  `tools/ci_ref.sh` picks the sibling repository's ref in CI.

### Libraries
- `pd_net`: the radio now comes up with country code `IT` (ETSI, 2.4 GHz
  channels 1-13 active) instead of the worldwide locale, which leaves
  channels 12-14 passive — APs on those channels were listed by a scan but
  could never be joined, so connecting always timed out (and scans were
  slower). Override with `country=XX` in the Wi-Fi credentials file or
  `net::radio_set_country()` before the radio is first used
  (`lib/services/net/src/net_country.h`, host-tested in
  `tests/net_country_test.cpp`). A connect that still fails now reports the
  link state (`Timed out (link joining)` / `(link no ip)`) plus a timestamped
  trail of the link-state transitions (`; trail joining@210ms no-ip@3400ms`),
  and the two auth modes (WPA2 first, WPA2/WPA3 second) share the one
  connect timeout instead of the first hang eating it all; a scan waits up to
  20 s and reports how many networks it found when it times out.
- `pd_bt`: the watchdog no longer re-inits the radio while a Remote Name
  Request is pending (it can legitimately block the command queue for up to
  the page timeout, ~15 s); only a longer unanswered command counts as deaf.
- `pd_bt`: the radio is now recovered with a full re-init (radio hold released
  and re-acquired, so `cyw43_arch_deinit`/`init` run and the CYW43's BT
  firmware is reloaded) both when the watchdog finds the controller deaf and
  when `start()` does not reach WORKING — a bare HCI power off/on leaves the
  CYW43 answering commands but with page/inquiry scan dead, which made the
  PicoCalc undiscoverable and later "Bluetooth did not start".
- `pd_bt`: `scan_start()` while a search is still running no longer fails
  with "search could not start (0x0C)". The CYW43 refuses a second HCI
  Inquiry (Command Disallowed) and Inquiry Cancel is unreliable there, so
  the search is now left running and waited for (`lib/services/bt/src/bt_scan.h`,
  host-tested in `tests/bt_scan_test.cpp`). Symptom: "Search failed" when
  sending a file right after a cancelled or previous search. A search that
  times out without INQUIRY_COMPLETE is now logged in the diagnostics.
- Host terminal: interactive SDL2 window for every pod (screen, live
  keyboard, sound; F12 saves a screenshot). Opens when `PD_KEYS` is not set;
  `PD_WINDOW`, `PD_SCALE`; built when SDL2 is found (`-DPD_HOST_SDL`).
  Headless runs and the tests are unchanged.

- PicoPods Web: the pods in a browser (the page is now in aurum-pods), with
  a touch PicoCalc keyboard, sound, an IndexedDB SD card and pod files that
  load like cartridges. `pd::sys` yields to the page from its sleeps and
  clock (Asyncify); `pd_net` has no Wi-Fi there.

### Build and CI
- New "Pod test build" workflow (`.github/workflows/pod-test.yml`,
  `tools/package_test.sh`): run by hand from the Actions tab on any branch to
  build the pods for a board and attach them to the `test` pre-release as
  `<pod>-test.uf2` (e.g. `pd_demo-test.uf2`) plus `SHA256SUMS-test.txt`, for
  flashing and testing on hardware.
- G-host installs `libsdl2-dev`, so the window code is compiled on every push.
- G-web builds the browser pods on every push; PicoPods Web and its
  GitHub Pages workflow are now in aurum-pods.

## PicoPods 1.0.0 (2026-10-24)

First release of the PicoPods tree: the common PicoCalc libraries and three
pods, assembled from PicoCalc Writer 2.1.0, PicoBoy 1.0 and picodev 1–2
(see `docs/ROADMAP.md` for how, and `docs/MIGRATION.md` for the file map).

### Libraries
- picodev 2 renamed PicoPods: `cmake/picopods_init.cmake`,
  `cmake/picopods.cmake`, `picopods_add_pod()`. Targets (`pd_*`),
  headers (`pd/...`), the `pd::` namespace and `PD_*` options unchanged.
- `lib/` grouped by layer: `hardware/`, `services/`, `interface/`,
  `content/` (catalogue in `lib/README.md`).
- `pd::epub::Options::generator` (OPF generator metadata, default
  "PicoPods"); it was fixed to "PicoCalc Writer".
- Outward-facing identifiers say PicoPods: HTTP/Git user agent,
  USB drive vendor/manufacturer, default Bluetooth key file
  `/.picopods/bt_keys.bin`.

- UF2 Loader on RP2040: `pd_flash_cache` used the whole flash and could
  overwrite the loader in its top 16 KB (the demo's flash test on a Pico /
  Pico W). It now honours the loader's marker in the app's vector table and
  leaves the top 16 KB free even without it (`pd/uf2loader.h`, host-tested).
  The RP2350 path already stayed inside the app partition.

### Pods
- **PodBoy 1.1** (was PicoBoy 1.1): `pods/podboy`, `podboy.uf2`. Rename only.
- **Pod Writer 3.0.0** (was PicoCalc Writer 3.0.0): `pods/podwriter`,
  `podwriter.uf2`, Wi-Fi host name `PodWriter`, ePub generator
  "Pod Writer". Data stays in `/.fwedit/`.
- **Pod Files 1.3.0** (was PicoCalc Files 1.2.11): `pods/podfiles`,
  `podfiles.uf2`. Work folder `/.podfiles/`; an existing
  `/.picocalc_files/` is renamed on first start.

### Examples
- `pd_demo`, `pd_template`, `pd_usbprobe` moved to `examples/`, with
  PicoPods names; the demo's Wi-Fi file is `/.picopods/wifi.txt`.

### Build and CI
- `tools/gate.sh`: the merge gates (host build + tests, firmware build
  per board) in one command.
- GitHub Actions run both gates on every push and pull request and keep
  the `.uf2` files of each board as artifacts.
- Prebuilt `.uf2` files are no longer committed; take them from CI.
- Release workflow: every published release gets `podboy_<version>.uf2`,
  `podwriter_<version>.uf2`, `podfiles_<version>.uf2` and a SHA256SUMS file
  as release assets (`tools/package_release.sh` builds them locally too).
