# Changelog

All notable changes to this project are documented here.

## Unreleased

## [1.2.1]

### Added

* Names in `--coats` can be joined with `+` into a pool (`natural+pinks`): a cat gets a random coat from the whole pool.
* Added a `.clang-format` file; the code is now formatted with it.

### Fixed

* Fixed a random cat taking the coat of a cat with a fixed coat that comes later in the list (for example `coats = random, white` could give two white cats).
* Fixed cats freezing or oversleeping after the system clock was changed: the cats now use a monotonic clock.
* Fixed the "Can't open display" message, which showed an empty display name.
* Fixed `strayneko-uninstall` not finding the files of a system-wide installation when run without root: it now uses the prefix it was installed to.
* Fixed comments in the headers that were damaged by stray characters.
* Fixed the cat walking through the empty areas between monitors of different sizes (or with a gap between them): it now only walks where there is screen.

### Changed

* The release workflow now builds with tests and runs them before publishing.
* Removed unused keyboard handling and other dead code.
* README and the credits were brought up to date (the credits no longer mention the BSD Daemon, which is not part of the project).

## [1.2.0]

### Added

* Added `--write-config`, which creates a commented configuration file template.
* Added several cats (`--count` and `count` in the configuration file). They visit each other, sometimes start a game that wakes the neighbours up and share the bed.
* Added cat coats: by default a single cat is white and several cats get random coats; choose them with `--coats` (or `coats` in the configuration file), for example `coats = white` for the classic look. Setting only `--fg`/`--bg` still gives all the cats the same colors.
* Coats are sorted into groups (natural, mono, blues, …); a group can be used in `--coats` instead of a coat name.

### Changed

* The bed is now always drawn behind the cats.

### Fixed

* Fixed `--speed 0` being silently replaced by the default speed.

## [1.1.0]

### Added

* Added a configuration file (`~/.config/strayneko/config`) and the `--no-bed` switch.
* Added the `--scale` option (and the `scale` X resource) to enlarge the cat and the bed.
* Added `--enable-autostart` and `--disable-autostart` to start strayneko at login.
* Added the `--version` option.
* Added tests for monitor geometry, sprite data, the cat's behaviour and settings, and more parser tests.

### Changed

* Command-line options, the configuration file and X resources now share the same validation, with clearer error messages. The `noshape` X resource now accepts `true`/`false`, `yes`/`no`, `on`/`off`, `1`/`0` and rejects anything else.
* The speed and the walking distance now scale together with the cat's size.
* Tests now run in every CI build, including with sanitizers.
* The uninstaller also removes the current user's autostart entry.

### Fixed

* Fixed possible integer overflow in configuration option values.
* Fixed an issue where X11 error handler did not correctly request shutdown.
* Fixed neko clamping on multi-monitor setups.
* Fixed an inconsistent monitor lookup when clamping the target position.
* Fixed X resources not being applied when started by full path.
* Fixed the exit code when the animation timer cannot be started.
* Fixed neko intercepting mouse clicks; clicks now pass through.
* Fixed release archive installation.
* Fixed bed window being used before its creation was checked.
* Fixed tests being silently disabled in release builds.
* Fixed bed dragging being limited to the animation frame rate.

### Improved

* Improved error handling.
* Improved code robustness.
* Improved monitor geometry arithmetic.
* Replaced the large state `switch` with a state table and compile-time size checks.
* Replaced the SIGALRM-based loop with `poll()` and a monotonic clock.
* Moved the cat's behaviour into a separate module independent of X11, with injected time and random numbers.
* Monitor geometry no longer depends on global state and is built without X11 in tests.
* Moved sprite data and animation tables into a separate module with compile-time size checks and tests.
* A system without XRandR monitor information is now handled as a single full-screen monitor.

## [1.0.2]

### Fixed

* Fixed an issue where sprite animation did not update correctly.
* Fixed invalid floating-point configuration values such as `inf` and `nan`.
* Fixed monitor resource cleanup.
* Fixed bed position file handling.
* Fixed movement direction calculation at angle boundaries.

### Improved

* Improved monitor geometry handling.
* Improved configuration validation.
* Improved target and movement handling.

## [1.0.1]

### Added

* Added an uninstaller.

### Changed

* Removed `README.md` and `CREDITS.md` from release archives.

### Improved

* Improved and updated the man page.

## [1.0.0]

Initial release.
