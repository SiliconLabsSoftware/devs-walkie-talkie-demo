#!/bin/bash
# Install CI tools without a container or writes to system toolchain directories.

set -euo pipefail

# Platform requirements, tool releases and installation paths.
DEFAULT_INSTALL_SONAR=false
REQUIRED_OS=Linux
REQUIRED_MACHINE=x86_64

usage() {
    cat <<EOF
Usage: ${0##*/} [--with-sonar|-s] [--sonar-host-url URL] [--help|-h]
  --with-sonar, -s       Install SonarScanner and the CFamily build wrapper.
  --sonar-host-url URL  SonarQube server URL (overrides SONAR_HOST_URL).
  --help, -h            Show this help.
EOF
}

ARM_GCC_VERSION=12.2.rel1
ARM_GCC_TARGET=arm-none-eabi
ARM_RELEASE="arm-gnu-toolchain-${ARM_GCC_VERSION}-${REQUIRED_MACHINE}-${ARM_GCC_TARGET}"
ARM_GCC_URL="https://developer.arm.com/-/media/Files/downloads/gnu/${ARM_GCC_VERSION}/binrel/${ARM_RELEASE}.tar.xz"
ARM_GCC_SHA256=84be93d0f9e96a15addd490b6e237f588c641c8afdf90e7610a628007fc96867
ARM_GCC_EXECUTABLE="bin/${ARM_GCC_TARGET}-gcc"
ARM_ARCHIVE_NAME=arm-gcc.tar.xz

# The platform-specific scanner distribution includes its own Java runtime.
SCANNER_VERSION=6.1.0.4477
SCANNER_PLATFORM=linux-x64
SCANNER_RELEASE="sonar-scanner-${SCANNER_VERSION}-${SCANNER_PLATFORM}"
SCANNER_URL="https://binaries.sonarsource.com/Distribution/sonar-scanner-cli/sonar-scanner-cli-${SCANNER_VERSION}-${SCANNER_PLATFORM}.zip"
SCANNER_SHA256=aa985eacaa4155a064647370b62fc82d1b0e06caf1d493e04c2389dd5ac74fcb
SCANNER_EXECUTABLE=bin/sonar-scanner
SCANNER_ARCHIVE_NAME=sonar-scanner.zip

SONAR_HOST_URL=${SONAR_HOST_URL:-}
WRAPPER_EXECUTABLE=build-wrapper-linux-x86/build-wrapper-linux-x86-64
WRAPPER_ARCHIVE_NAME=build-wrapper.zip

TOOLS_DIRECTORY=firmware-tools
DOWNLOAD_DIRECTORY_TEMPLATE=firmware-downloads.XXXXXX
SONAR_HOME_DIRECTORY=sonar-user-home

INSTALL_SONAR=$DEFAULT_INSTALL_SONAR
while [ "$#" -gt 0 ]; do
    case "$1" in
        -s|--with-sonar)
            INSTALL_SONAR=true
            ;;
        --sonar-host-url)
            if [ -z "${2:-}" ] || [[ "$2" == -* ]]; then
                echo "Error: --sonar-host-url requires a URL." >&2
                usage >&2
                exit 2
            fi
            SONAR_HOST_URL=$2
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            printf 'Error: Unknown argument: %s\n' "$1" >&2
            usage >&2
            exit 2
            ;;
    esac
    shift
done
if [ "$INSTALL_SONAR" == true ] && [ -z "$SONAR_HOST_URL" ]; then
    echo "Error: --sonar-host-url or SONAR_HOST_URL is required to install Sonar tools." >&2
    exit 1
fi
if [[ "$(uname -s)" != "$REQUIRED_OS" || "$(uname -m)" != "$REQUIRED_MACHINE" ]]; then
    echo "Error: Native CI tools require a $REQUIRED_OS $REQUIRED_MACHINE runner."
    exit 1
fi

: "${RUNNER_TEMP:?RUNNER_TEMP must be set}"
: "${GITHUB_ENV:?GITHUB_ENV must be set}"
: "${GITHUB_PATH:?GITHUB_PATH must be set}"

PACKAGES=()
PREREQUISITES=(make:make curl:curl tar:tar xz:xz-utils unzip:unzip sha256sum:coreutils)
if [ "$INSTALL_SONAR" == true ]; then
    PREREQUISITES+=(jq:jq)
fi
for prerequisite in "${PREREQUISITES[@]}"; do
    if ! command -v "${prerequisite%%:*}" > /dev/null; then
        PACKAGES+=("${prerequisite#*:}")
    fi
done
if [ "${#PACKAGES[@]}" -gt 0 ]; then
    if [ "$(id -u)" -eq 0 ]; then
        APT=(env DEBIAN_FRONTEND=noninteractive apt-get)
    else
        APT=(sudo -n env DEBIAN_FRONTEND=noninteractive apt-get)
    fi
    "${APT[@]}" update
    "${APT[@]}" install --yes --no-install-recommends "${PACKAGES[@]}"
fi

TOOLS_DIR="$RUNNER_TEMP/$TOOLS_DIRECTORY"
DOWNLOAD_DIR=$(mktemp -d "$RUNNER_TEMP/$DOWNLOAD_DIRECTORY_TEMPLATE")
trap 'rm -rf "$DOWNLOAD_DIR"' EXIT
mkdir -p "$TOOLS_DIR"

download() {
    curl \
        --proto '=https' --tlsv1.2 --fail --silent --show-error --location \
        --retry 3 --connect-timeout 15 --max-time 300 \
        "$1" -o "$2"
}

ARM_GCC_DIR="$TOOLS_DIR/$ARM_RELEASE"
ARM_COMPILER="$ARM_GCC_DIR/$ARM_GCC_EXECUTABLE"
ARM_ARCHIVE="$DOWNLOAD_DIR/$ARM_ARCHIVE_NAME"
if [ ! -x "$ARM_COMPILER" ]; then
    download "$ARM_GCC_URL" "$ARM_ARCHIVE"
    printf '%s  %s\n' "$ARM_GCC_SHA256" "$ARM_ARCHIVE" | sha256sum --check
    tar -xf "$ARM_ARCHIVE" -C "$TOOLS_DIR"
fi
"$ARM_COMPILER" --version
printf 'ARM_GCC_DIR=%s\n' "$ARM_GCC_DIR" >> "$GITHUB_ENV"
printf '%s\n' "${ARM_COMPILER%/*}" >> "$GITHUB_PATH"

if [ "$INSTALL_SONAR" == true ]; then
    printf 'SONAR_USER_HOME=%s\n' "$RUNNER_TEMP/$SONAR_HOME_DIRECTORY" >> "$GITHUB_ENV"
    SCANNER_DIR="$TOOLS_DIR/$SCANNER_RELEASE"
    SCANNER_BINARY="$SCANNER_DIR/$SCANNER_EXECUTABLE"
    SCANNER_ARCHIVE="$DOWNLOAD_DIR/$SCANNER_ARCHIVE_NAME"
    if [ ! -x "$SCANNER_BINARY" ]; then
        download "$SCANNER_URL" "$SCANNER_ARCHIVE"
        printf '%s  %s\n' "$SCANNER_SHA256" "$SCANNER_ARCHIVE" | sha256sum --check
        unzip -q "$SCANNER_ARCHIVE" -d "$TOOLS_DIR"
    fi
    "$SCANNER_BINARY" --version
    printf '%s\n' "${SCANNER_BINARY%/*}" >> "$GITHUB_PATH"

    # Always get the wrapper from this server to match its CFamily analyzer.
    WRAPPER_URL="${SONAR_HOST_URL%/}/static/cpp/build-wrapper-linux-x86.zip"
    download "$WRAPPER_URL" "$DOWNLOAD_DIR/$WRAPPER_ARCHIVE_NAME"
    unzip -qo "$DOWNLOAD_DIR/$WRAPPER_ARCHIVE_NAME" -d "$TOOLS_DIR"
    printf 'BW_PATH=%s\n' "$TOOLS_DIR/$WRAPPER_EXECUTABLE" >> "$GITHUB_ENV"
fi
