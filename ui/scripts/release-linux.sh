#!/usr/bin/env bash
set -euo pipefail

# WSL can append Windows programs and inaccessible directories to PATH.
export PATH="$HOME/.local/bin:$HOME/.cargo/bin:/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin"
export CMAKE_BUILD_PARALLEL_LEVEL="${CMAKE_BUILD_PARALLEL_LEVEL:-4}"

for tool in node npm cargo cmake; do
    if ! command -v "$tool" >/dev/null; then
        printf 'Linux release requires %s in the default WSL distribution.\n' "$tool" >&2
        exit 1
    fi
done

bundle_dir="$PWD/ui/src-tauri/target/release/bundle"
build_root=$(mktemp -d /tmp/rvgl-release.XXXXXX)
pending_package=
trap 'rm -rf -- "$build_root"; if [[ -n "$pending_package" ]]; then rm -f -- "$pending_package"; fi' EXIT

# Read Git's file list from Windows and use the working tree contents, including edits.
# Build on the Linux filesystem so CMake, npm and Cargo use Linux-only outputs.
while IFS= read -r -d '' path; do
    case "$path" in
        ui/src-tauri/resources/randomizer.dll|ui/src-tauri/resources/randomizer.so) continue ;;
    esac
    if [[ -f "$path" || -L "$path" ]]; then
        printf '%s\0' "$path"
    fi
done | tar --create --file=- --null --files-from=- | tar --extract --file=- --directory="$build_root"

cd "$build_root/ui"
export CARGO_TARGET_DIR="$PWD/src-tauri/target"
npm ci --no-audit --no-fund
npm run tauri -- build

cd "$CARGO_TARGET_DIR/release/bundle"
shopt -s nullglob
deb_packages=(deb/*.deb)
rpm_packages=(rpm/*.rpm)
appimages=(appimage/*.AppImage)
if (( ${#deb_packages[@]} == 0 || ${#rpm_packages[@]} == 0 || ${#appimages[@]} == 0 )); then
    printf 'Could not find all Linux package formats in %s.\n' "$PWD" >&2
    exit 1
fi

for package in "${deb_packages[@]}" "${rpm_packages[@]}" "${appimages[@]}"; do
    destination="$bundle_dir/${package%/*}"
    mkdir -p -- "$destination"
    pending_package=$(mktemp "$destination/.rvgl-release.XXXXXX")
    cp -- "$package" "$pending_package"
    mv -f -- "$pending_package" "$bundle_dir/$package"
    pending_package=
    printf 'Copied Linux package to %s\n' "$bundle_dir/$package"
done
