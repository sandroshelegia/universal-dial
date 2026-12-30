#!/bin/bash
# Install only for the logged-in user. No firmware or system settings are changed.
set -eu
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
[[ "$(uname -s)" == Darwin && "$EUID" != 0 ]] || { echo "Run this on your Mac as your usual user."; exit 1; }
case "${1:-}" in
  ""|--check|--remove) ;;
  *) echo "Use --check, --remove or no arguments to install."; exit 1 ;;
esac
if [[ "${1:-}" == --remove ]]; then
  exec python3 macos/install.py --remove
fi
packages=()
command -v python3.13 >/dev/null || packages+=(python@3.13)
command -v media-control >/dev/null || packages+=(media-control)
if (( ${#packages[@]} )); then
  if [[ "${1:-}" == --check ]] || ! command -v brew >/dev/null; then
    echo "Install Homebrew from https://brew.sh and run brew install ${packages[*]}"
    exit 1
  fi
  read -r -p "Install ${packages[*]} using Homebrew? [y/N] " reply
  [[ "$reply" == [yY] ]] || exit 1
  brew install "${packages[@]}"
fi
exec python3.13 macos/install.py "$@"
