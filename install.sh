#!/usr/bin/env bash
set -euo pipefail

PREFIX=/usr
PREFIX_SET=false
DESTDIR=
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

usage() {
  cat <<EOF
Usage: $0 [--prefix PREFIX] [--destdir DESTDIR]

Installs strayneko from an extracted release archive.

Options:
  --prefix PREFIX   Installation prefix (default: /usr; without root falls back to ~/.local)
  --destdir DIR     Temporary staging directory for packaging.
  -h, --help        Show this help message.
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --prefix)
      if [[ $# -lt 2 ]]; then
        echo "Error: --prefix requires a value." >&2
        exit 1
      fi
      PREFIX="$2"
      PREFIX_SET=true
      shift 2
      ;;
    --destdir)
      if [[ $# -lt 2 ]]; then
        echo "Error: --destdir requires a value." >&2
        exit 1
      fi
      DESTDIR="$2"
      shift 2
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "Unknown option: $1" >&2
      usage
      exit 1
      ;;
  esac
done

if [[ $EUID -ne 0 && $PREFIX == "/usr" && $PREFIX_SET == false ]]; then
  PREFIX="$HOME/.local"
  echo "No root privileges detected; installing to $PREFIX instead." >&2
elif [[ $EUID -ne 0 && $PREFIX == "/usr" ]]; then
  echo "Warning: not running as root; installing to $PREFIX may fail unless you have write access." >&2
fi

# Copies "$SCRIPT_DIR/<path>" to "$DESTDIR$PREFIX/<path>" with the given mode.
install_file() {
  local mode="$1"
  local path="$2"

  if [[ ! -f "$SCRIPT_DIR/$path" ]]; then
    echo "Error: $path not found." >&2
    echo "Run install.sh from an extracted release archive." >&2
    exit 1
  fi

  install -Dm"$mode" "$SCRIPT_DIR/$path" "$DESTDIR$PREFIX/$path"
}

install_file 755 bin/strayneko
install_file 644 share/applications/strayneko.desktop
install_file 644 share/icons/hicolor/scalable/apps/strayneko.svg
install_file 644 share/man/man6/strayneko.6

sed -i "s|^Exec=.*|Exec=$PREFIX/bin/strayneko|" \
  "$DESTDIR$PREFIX/share/applications/strayneko.desktop"

if [[ ! -f "$SCRIPT_DIR/uninstall.sh" ]]; then
  echo "Error: uninstall.sh not found." >&2
  exit 1
fi
install -Dm755 "$SCRIPT_DIR/uninstall.sh" "$DESTDIR$PREFIX/bin/strayneko-uninstall"

if [[ -z "$DESTDIR" ]]; then
  if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$PREFIX/share/applications" >/dev/null 2>&1 || true
  fi
  if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q "$PREFIX/share/icons/hicolor" >/dev/null 2>&1 || true
  fi
fi

echo
echo "Strayneko has been installed successfully."
echo
echo "Run it with:"
echo "  strayneko"
echo
echo "For available options:"
echo "  strayneko --help"
echo
echo "To remove it later, run:"
echo "  strayneko-uninstall"
echo
