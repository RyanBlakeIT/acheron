# Fork additions

Everything specific to this fork lives in this folder so the daily sync with
ouwou/acheron rarely conflicts.

- App icon: Acheron's own logo everywhere. Upstream's `acheron.ico` (Qt's placeholder until
  upstream PR #174) is replaced with the logo from `acheron.svg`, and `fork.cmake` builds
  upstream's `acheron.rc` into the .exe until #174 does; the tray uses upstream's SVG as is.
- `AboutPage.cpp/.hpp` - Settings > About: build number and workflow, build date,
  commit, configuration and CPU architecture, Qt/libcurl versions, OS, and a
  "Copy build info" button.
- `fork.cmake` - adds the About page and updater to the build and passes the build information
  (from GitHub Actions' environment, or the local git checkout) to the About page.

- `UpdateChecker.cpp/.hpp` + `updater/` - the built-in updater. `acheron-updater(.exe)` is built
  next to `acheron.exe` (only Qt Core + Qt Network) and does the GitHub lookups, download,
  SHA-256 check, backup, file swap and rollback; Acheron runs `--check` 15 s after launch, every
  6 hours and from "Check for Updates" (tray and View menu), shows the prompt, and on "Update Now"
  starts `--install` and quits. State is shared with the old PowerShell updater
  (`%LOCALAPPDATA%\AcheronUpdater\state.json`); `updater/Retire-PowerShellUpdater.ps1` removes its
  scheduled task and shortcut. Command line: `--check [--manual]`, `--skip <run>`,
  `--install <run> [--wait-pid <pid>] [--relaunch]`, `--rollback`, `--source Upstream|Fork`,
  `--flavor <name>`, `--fork-repo <owner/repo>`.
  Downloads come from the fork's `nightly` release first, then nightly.link, so either one
  being down doesn't stop updates.
- `.github/workflows/publish-nightly.yml` - after each successful master build (x64 and ARM64),
  puts the run's Windows artifact zips on the `nightly` release as `<artifact>-<run id>.zip`
  (the same bytes, so the SHA-256 check still matches), keeping the newest three runs of each.

Fork-only workflows: `.github/workflows/sync-upstream.yml` (daily merge of
ouwou/acheron) and `.github/workflows/build-windows-arm64.yml` (native ARM64 build).

Upstream files touched, kept to a line or two each so syncing rarely conflicts:
- `CMakeLists.txt` - `include(fork/fork.cmake)`
- `acheron.ico` - Acheron's logo instead of Qt's placeholder (same file as upstream PR #174)
- `src/UI/Settings/SettingsWindow.cpp` - include + `addPage(tr("About"), ...)`
- `src/UI/MainWindow.cpp/.hpp`, `src/UI/TrayIcon.cpp/.hpp` - create the update checker, add
  "Check for Updates" to the View and tray menus
- `.github/workflows/build.yml` - `if:` lines skipping the macOS/Linux/AppImage jobs
