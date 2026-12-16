<p align="center">
  <img src="docs/assets/logo.svg" alt="strayneko" width="500">
</p>

<p align="center">

<img alt="linux" src="https://img.shields.io/badge/Linux-262c33?logo=linux&style=for-the-badge&logoColor=white">
<img alt="xwayland" src="https://img.shields.io/badge/X11_·_XWayland-262c33?style=for-the-badge">
<img alt="cmake" src="https://img.shields.io/badge/CMake-3.16+-064F8C?labelColor=262c33&logo=cmake&style=for-the-badge">

</p>

Modern take on the classic neko desktop pet for X11. Works on Wayland through XWayland.

Unlike the original oneko, strayneko doesn't constantly chase your mouse cursor. Instead, it wanders around your desktop on its own.

Originally created for personal use, but shared in case someone else finds it useful or enjoyable.

## Features

<img align="right" src="docs/assets/demo.gif" height="100%">

* Autonomous wandering
* Random spawn position
* Zoomies mode
* Optional draggable bed with saved position
* Several cats that visit and play with each other
* Random cat coats, or a list you choose
* Configurable idle time between walks
* Multi-monitor support
* Optional monitor restriction
* Configuration file
* Autostart at login (XDG)

## Installation

### From a release (recommended)

Download the [latest release](https://github.com/excommeownicado/strayneko/releases/latest), extract the archive, and run the installer:

```bash
tar -xzf strayneko-*-linux.tar.gz
cd strayneko-*-linux
./install.sh
```

The installer will automatically install the binary, desktop entry, application icon, man page, and uninstaller.

To uninstall strayneko later, simply run:

```bash
strayneko-uninstall
```

---

### Build from source

```bash
git clone https://github.com/excommeownicado/strayneko.git
cd strayneko
```

```bash
cmake -B build
cmake --build build
```

<details>
  
<summary>For developers</summary>

Code style: after editing, run `clang-format -i src/*.c src/*.h tests/*.c`.

To enable developer-only options and debug logging, build with:

```bash
cmake -B build \
      -DCMAKE_BUILD_TYPE=Debug \
      -DENABLE_DEBUG=ON

cmake --build build
```

</details>

To install system-wide:

```bash
sudo cmake --install build
```

## Usage

Simply execute `strayneko` to go with a default look and behavior. For customization use the following command-line arguments.

Available command-line options:

* `--fg` – changes the color of neko's outline
* `--bg` – changes the color of neko's body
* `--bed` – shows a draggable bed that neko may occasionally visit
* `--min-wait` – sets the minimum idle time between walks
* `--max-wait` – sets the maximum idle time between walks
* `--speed` – sets neko's movement speed
* `--time` – sets the interval between animation frames
* `--monitor` – restricts neko to a specified monitor
* `--scale` – enlarges neko and the bed by an integer factor (1–8), useful on high-resolution screens
* `--count` – number of cats, 1–8
* `--coats` – coats of the cats, e.g. `black,orange` (default: random)
* `--noshape` – disables the X11 SHAPE extension (neko is drawn in a rectangular window)

<details>
  
<summary>Developer options</summary>

If debug mode is enabled (only available through building from source):
  
* `--debug` – enables debug log output
* `--force-target` – forces neko to move toward the specified coordinates

</details>

<details open>

<summary>Examples</summary>
  
```bash
strayneko --monitor 0 --bed
strayneko --min-wait 10 --max-wait 100
```

</details>

## Configuration

The quickest way to start is `strayneko --write-config`: it creates the file
with every setting listed and commented out. An existing file is never overwritten.

Instead of typing options every time, put them in `~/.config/strayneko/config`
(or `$XDG_CONFIG_HOME/strayneko/config`), one `name = value` per line:

```ini
# ~/.config/strayneko/config
scale = 2
speed = 10
bg = white
bed = true
min-wait = 10
count = 3
coats = black, orange
```

By default a single cat is white, the classic look; with several cats every cat gets a random coat (white, black, gray, peach, orange, caramel, brown, cream, slate, yellow, coral, pink, wine, lavender, indigo, blue, sky, teal, green or mint). `coats = white` makes all of them white, as in older versions. `coats = random` gives a random coat even to a single cat.

`coats` also accepts groups: natural, fantasy, mono, warm, pinks, purples, blues, greens, pastel. A group stands for a random coat of that group, for example `coats = natural` or `coats = black, blues`.

Names can be joined with `+` into one pool: a cat then gets a random coat from the whole pool, and a coat that belongs to several of the groups is counted once. For example `coats = natural+pinks` gives every cat a random natural or pink coat, and `coats = black, blues+greens` makes the first cat black and the second one blue or green.

Names are the command-line options without the leading dashes. Switches take
`true` or `false`. Command-line options override the file; use `--no-bed` to
turn off a switch that the file enables.

## Autostart

To start strayneko automatically at login (XDG autostart), run it once with:

```bash
strayneko --enable-autostart
```

Options are taken from the [configuration file](#configuration). To turn it off:

```bash
strayneko --disable-autostart
```

## Credits

This project is based on **oneko 1.2.sakura.5**.

Original project:    
http://www.daidouji.com/oneko/

See [CREDITS](docs/CREDITS.md) for full attribution.

## License

This fork is released under the MIT License. See the [LICENSE](LICENSE) file for details.

The original upstream code includes portions that are Public Domain; where
applicable, original authors' public-domain notices are preserved in the
source and credits.

> [!NOTE]
> This project is an independent fork and is not affiliated with the original authors.

