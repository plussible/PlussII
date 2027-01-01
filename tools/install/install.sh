#!/bin/sh
# Install PlussII on macOS or Linux and make `pluss` a command:
#
#     curl -fsSL https://plussii.com/install.sh | sh
#
# Options, after `sh -s --`:  --steady | --transient   which builds      --cpu   Apple Silicon without the GPU backend
#                             --dir <folder>           where to put it, instead of ~/.pluss  (or PLUSS_INSTALL_DIR)
# The download is checked against the release's checksums, unpacked into <folder>/sdk/<channel>, and set up with
# `pluss setup`. Running it again replaces that copy with the newest one. `pluss setup --remove` undoes the PATH.

set -eu

steady_url="https://github.com/plussible/PlussII/releases/latest/download"
transient_url="https://github.com/plussible/PlussII/releases/download/transient"

say() { printf '%s\n' "$*"; }
stop() { printf 'PlussII install: %s\n' "$*" >&2; exit 1; }

fetch() { curl --fail --location --silent --show-error --proto '=https' "$@"; }

# The first release whose pluss has `setup`; until a Steady release reaches it, the Transient build is installed.
has_setup() {
  [ "$(printf '%s\n0.0.7\n' "$1" | sort -t . -k1,1n -k2,2n -k3,3n | head -n 1)" = "0.0.7" ]
}

# All of it is inside a function, so that a script cut off while downloading does nothing.
main() {
  channel="${PLUSS_CHANNEL:-}"
  cpu=no
  dir="${PLUSS_INSTALL_DIR:-}"
  while [ "$#" -gt 0 ]; do
    case "$1" in
      --steady) channel=steady ;;
      --transient) channel=transient ;;
      --cpu) cpu=yes ;;
      --dir) [ -n "${2:-}" ] || stop "--dir needs a folder"; dir="$2"; shift ;;
      *) stop "unknown option '$1' (--steady, --transient, --cpu, --dir <folder>)" ;;
    esac
    shift
  done

  command -v curl >/dev/null 2>&1 || stop "curl is needed"
  command -v unzip >/dev/null 2>&1 || stop "unzip is needed; install it and run this again"
  if command -v sha256sum >/dev/null 2>&1; then
    sha() { sha256sum "$1" | cut -d ' ' -f 1; }
  elif command -v shasum >/dev/null 2>&1; then
    sha() { shasum -a 256 "$1" | cut -d ' ' -f 1; }
  else
    stop "sha256sum or shasum is needed to check the download"
  fi
  [ -n "${HOME:-}" ] || stop "HOME is not set"

  case "$(uname -s)-$(uname -m)" in
    Darwin-arm64) system=Darwin-arm64-mps; [ "$cpu" = no ] || system=Darwin-arm64 ;;
    Darwin-x86_64) system=Darwin-x86_64 ;;
    Linux-x86_64) system=Linux-x86_64 ;;
    Linux-aarch64 | Linux-arm64) system=Linux-aarch64 ;;
    *) stop "there is no download for $(uname -s) on $(uname -m); see https://plussii.com/download" ;;
  esac

  if [ "$channel" != transient ]; then
    sums="$(fetch "$steady_url/SHA256SUMS.txt")" || stop "could not read the list of releases"
    version="$(printf '%s\n' "$sums" | sed -n "s/.* plussii-cpp-\([0-9][0-9.]*\)-$system\.zip\$/\1/p" | head -n 1)"
    if [ "$channel" = steady ] || { [ -n "$version" ] && has_setup "$version"; }; then
      channel=steady
      url="$steady_url"
    else
      channel=transient
      say "The latest Steady release has no 'pluss setup' yet, so the Transient build is installed."
    fi
  fi
  if [ "$channel" = transient ]; then
    url="$transient_url"
    sums="$(fetch "$url/SHA256SUMS.txt")" || stop "could not read the list of releases"
  fi

  line="$(printf '%s\n' "$sums" | grep -E " plussii-cpp-([0-9][0-9.]*|transient)-$system\.zip\$" | head -n 1)" || true
  [ -n "$line" ] || stop "the $channel release has no download for $system"
  expected="${line%% *}"
  file="${line##* }"

  if [ -n "$dir" ]; then
    mkdir -p "$dir" || stop "cannot make the folder $dir"
    dir="$(cd "$dir" && pwd)"
  fi
  sdks="${dir:-$HOME/.pluss}/sdk"
  work="$sdks/.incoming-$$"
  trap 'rm -rf "$work"' EXIT INT TERM
  mkdir -p "$work/unpacked"
  say "Downloading $file ..."
  fetch -o "$work/$file" "$url/$file" || stop "the download failed"
  [ "$(sha "$work/$file")" = "$expected" ] || stop "the download does not match its checksum; try again"
  unzip -q "$work/$file" -d "$work/unpacked"
  set -- "$work/unpacked"/*
  [ "$#" -eq 1 ] && [ -x "$1/bin/pluss" ] || stop "the download is not laid out as expected"

  target="$sdks/$channel"
  if [ -e "$target" ]; then mv "$target" "$work/previous"; fi
  mv "$1" "$target"
  say "Installed in $target"

  set --
  if [ -n "$dir" ]; then set -- --dir "$dir"; fi
  if [ -n "${PLUSS_NO_PATH:-}" ]; then set -- "$@" --no-path; fi
  "$target/bin/pluss" setup "$@"
}

main "$@"
