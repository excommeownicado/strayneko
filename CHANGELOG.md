# Changelog

All notable changes to this project are documented here.

## Unreleased

### Added

* Added the `--version` option.
* Added tests for monitor geometry, more parser tests and tests for the cat's behaviour.
* Added the `--scale` option (and the `scale` X resource) to enlarge the cat and the bed.
* The speed and the walking distance now scale together with the cat's size.
* Added a configuration file (`~/.config/strayneko/config`) and the `--no-bed` switch.

### Changed

* Tests now run in every CI build, including with sanitizers.
* Command-line options, the configuration file and X resources now share the same validation, with clearer error messages. The `noshape` X resource now accepts `true`/`false`, `yes`/`no`, `on`/`off`, `1`/`0` and rejects anything else.

### Fixed

* Fixed possible integer overflow in configuration option values.
* Fixed an issue where X11 error handler did not correctly request shutdown.
* Fixed neko clamping on multi-monitor setups. 
- Fixed X resources not being applied when started by full path.
* Fixed the exit code when the animation timer cannot be started.
* Fixed neko intercepting mouse clicks; clicks now pass through.
* Fixed release archive installation.
* Fixed bed window being used before its creation was checked.
* Fixed tests being silently disabled in release builds.
* Fixed bed dragging being limited to the animation frame rate.
* Fixed an inconsistent monitor lookup when clamping the target position.

### Improved

* Improved error handling.
* Improved code robustness.
* Improved monitor geometry arithmetic.
* Replaced the large state `switch` with a state table and compile-time size checks.
* Replaced the SIGALRM-based loop with `poll()` and a monotonic clock.
* Monitor geometry no longer depends on global state and is built without X11 in tests.
* A system without XRandR monitor information is now handled as a single full-screen monitor.
* Moved the cat's behaviour into a separate module independent of X11, with injected time and random numbers.
* Moved sprite data and animation tables into a separate module with compile-time size checks and tests.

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
