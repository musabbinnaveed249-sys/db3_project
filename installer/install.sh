#!/usr/bin/env sh
set -eu

REPO="${DB3_REPO:-musabbinnaveed249-sys/db3_project}"
VERSION="${DB3_VERSION:-latest}"
INSTALL_DIR=""
USE_SYSTEM=0
FROM_SOURCE=0
BIN_NAME="db3-1"
TMP_DIR=""

usage() {
    cat <<'EOF'
Install db3-1 (DB3 TUI).

Usage: install.sh [options]

Options:
  --version <tag>     Release tag to install (default: latest)
  --repo <owner/repo> GitHub repository (default: musabbinnaveed249-sys/db3_project)
  --dir <path>        Installation directory
  --system            Install to /usr/local/bin (uses sudo when needed)
  --source            Build from source instead of downloading a release
  -h, --help          Show this help

Environment:
  DB3_REPO, DB3_VERSION, DB3_INSTALL_DIR, DB3_FROM_SOURCE=1
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --version) VERSION="$2"; shift 2 ;;
        --repo) REPO="$2"; shift 2 ;;
        --dir) INSTALL_DIR="$2"; shift 2 ;;
        --system) USE_SYSTEM=1; shift ;;
        --source) FROM_SOURCE=1; shift ;;
        -h|--help) usage; exit 0 ;;
        *) echo "Unknown option: $1" >&2; usage >&2; exit 1 ;;
    esac
done

if [ -n "${DB3_INSTALL_DIR:-}" ] && [ -z "$INSTALL_DIR" ]; then
    INSTALL_DIR="$DB3_INSTALL_DIR"
fi
if [ "${DB3_FROM_SOURCE:-0}" = "1" ]; then
    FROM_SOURCE=1
fi

OS_NAME=$(uname -s 2>/dev/null || echo unknown)
ARCH_NAME=$(uname -m 2>/dev/null || echo unknown)

case "$OS_NAME" in
    Linux*) OS=linux ;;
    Darwin*) OS=macos ;;
    MINGW*|MSYS*|CYGWIN*) OS=windows ;;
    *) echo "Unsupported operating system: $OS_NAME" >&2; exit 1 ;;
esac

case "$ARCH_NAME" in
    x86_64|amd64|AMD64) ARCH=x64 ;;
    aarch64|arm64|ARM64) ARCH=arm64 ;;
    *) echo "Unsupported architecture: $ARCH_NAME" >&2; exit 1 ;;
esac

if [ -z "$INSTALL_DIR" ]; then
    if [ "$OS" = "windows" ]; then
        if [ -n "${LOCALAPPDATA:-}" ]; then
            INSTALL_DIR="$LOCALAPPDATA/Programs/$BIN_NAME"
            if command -v cygpath >/dev/null 2>&1; then
                INSTALL_DIR=$(cygpath -u "$INSTALL_DIR")
            fi
        else
            INSTALL_DIR="$HOME/.local/bin"
        fi
    elif [ "$USE_SYSTEM" = "1" ] || [ "$(id -u)" -eq 0 ]; then
        INSTALL_DIR="/usr/local/bin"
    else
        INSTALL_DIR="${XDG_BIN_HOME:-$HOME/.local/bin}"
    fi
fi

have() { command -v "$1" >/dev/null 2>&1; }

download() {
    url="$1"
    out="$2"
    if have curl; then
        curl -fL --retry 3 -o "$out" "$url"
    elif have wget; then
        wget -O "$out" "$url"
    else
        echo "curl or wget is required to download $url" >&2
        return 1
    fi
}

run_privileged() {
    if [ "$(id -u)" -eq 0 ]; then
        "$@"
    elif have sudo; then
        sudo "$@"
    else
        echo "Administrator privileges are required for: $*" >&2
        return 1
    fi
}

install_binary() {
    src="$1"
    target_name="$2"
    dest="$INSTALL_DIR/$target_name"
    if ! mkdir -p "$INSTALL_DIR" 2>/dev/null; then
        run_privileged mkdir -p "$INSTALL_DIR"
    fi
    if [ "$OS" != "windows" ]; then
        chmod +x "$src" 2>/dev/null || true
    fi
    if ! cp "$src" "$dest" 2>/dev/null; then
        run_privileged cp "$src" "$dest"
    fi
    if [ "$OS" != "windows" ]; then
        chmod 755 "$dest" 2>/dev/null || run_privileged chmod 755 "$dest"
    fi
    echo "Installed $dest"
    case ":$PATH:" in
        *":$INSTALL_DIR:"*) ;;
        *)
            echo "Add $INSTALL_DIR to your PATH to run '$BIN_NAME':"
            echo "  export PATH=\"$INSTALL_DIR:\$PATH\""
            ;;
    esac
}

ensure_cargo() {
    if have cargo; then
        return 0
    fi
    echo "cargo not found; installing Rust toolchain..."
    if [ "$OS" = "macos" ] && have brew; then
        brew install rust
    else
        if ! have curl; then
            echo "curl is required to install Rust. Install Rust from https://rustup.rs and retry." >&2
            return 1
        fi
        curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y
    fi
    if [ -x "$HOME/.cargo/bin/cargo" ]; then
        PATH="$HOME/.cargo/bin:$PATH"
        export PATH
    fi
    have cargo || { echo "Rust installation failed; install cargo and retry." >&2; return 1; }
}

ensure_cc() {
    if have cc || have gcc || have clang; then
        return 0
    fi
    if [ "$OS" = "macos" ]; then
        echo "A C compiler is required. Run 'xcode-select --install' or 'brew install llvm', then retry." >&2
        return 1
    fi
    if [ "$OS" = "windows" ]; then
        echo "A C compiler is required. Install Visual Studio Build Tools with the C++ workload." >&2
        return 1
    fi
    echo "C compiler not found; installing build tools..."
    if have apt-get; then
        run_privileged apt-get update
        run_privileged env DEBIAN_FRONTEND=noninteractive apt-get install -y build-essential
    elif have dnf; then
        run_privileged dnf groupinstall -y "Development Tools"
    elif have yum; then
        run_privileged yum groupinstall -y "Development Tools"
    elif have pacman; then
        run_privileged pacman -S --needed --noconfirm base-devel
    elif have zypper; then
        run_privileged zypper --non-interactive install gcc make
    elif have apk; then
        run_privileged apk add --no-cache build-base
    else
        echo "No supported package manager found. Install a C compiler and retry." >&2
        return 1
    fi
}

fetch_release() {
    case "$OS" in
        windows)
            if [ "$ARCH" = "x64" ]; then ASSET="db3-1-windows-x64.zip"; TARGET="db3-1.exe"
            else echo "No Windows $ARCH release asset is defined." >&2; return 1; fi ;;
        linux)
            if [ "$ARCH" = "x64" ]; then ASSET="db3-1-linux-x64.zip"
            else ASSET="db3-1-linux-arm64.zip"; fi
            TARGET="db3-1" ;;
        macos)
            ASSET="db3-1-macos-universal.zip"
            TARGET="db3-1" ;;
    esac

    if [ "$VERSION" = "latest" ]; then
        URL="https://github.com/$REPO/releases/latest/download/$ASSET"
    else
        URL="https://github.com/$REPO/releases/download/$VERSION/$ASSET"
    fi

    TMP_DIR=$(mktemp -d 2>/dev/null || mktemp -d -t db3-1)
    echo "Downloading $URL"
    if ! download "$URL" "$TMP_DIR/$ASSET"; then
        echo "Release download failed. Check --version/--repo or use --source." >&2
        return 1
    fi
    case "$ASSET" in
        *.zip)
            if have unzip; then
                unzip -oq "$TMP_DIR/$ASSET" -d "$TMP_DIR"
            elif have python3; then
                python3 -m zipfile -e "$TMP_DIR/$ASSET" "$TMP_DIR"
            else
                echo "unzip or python3 is required to extract $ASSET" >&2
                return 1
            fi ;;
        *.tar.gz)
            if ! have tar; then
                echo "tar is required to extract $ASSET" >&2
                return 1
            fi
            tar -xzf "$TMP_DIR/$ASSET" -C "$TMP_DIR" ;;
    esac
    BIN_PATH=$(find "$TMP_DIR" -type f -name "$TARGET" 2>/dev/null | head -n 1)
    if [ -z "$BIN_PATH" ]; then
        echo "Could not find $TARGET in the release archive." >&2
        return 1
    fi
    install_binary "$BIN_PATH" "$TARGET"
}

build_from_source() {
    ensure_cargo
    ensure_cc
    TMP_DIR=$(mktemp -d 2>/dev/null || mktemp -d -t db3-1)
    echo "Downloading source..."
    if [ "$VERSION" = "latest" ]; then
        SRC_URL="https://github.com/$REPO/archive/refs/heads/main.tar.gz"
        if ! download "$SRC_URL" "$TMP_DIR/src.tar.gz"; then
            SRC_URL="https://github.com/$REPO/archive/refs/heads/master.tar.gz"
            download "$SRC_URL" "$TMP_DIR/src.tar.gz"
        fi
    else
        SRC_URL="https://github.com/$REPO/archive/refs/tags/$VERSION.tar.gz"
        download "$SRC_URL" "$TMP_DIR/src.tar.gz"
    fi
    tar -xzf "$TMP_DIR/src.tar.gz" -C "$TMP_DIR"
    MANIFEST=$(find "$TMP_DIR" -type f -path '*/rust_tui/Cargo.toml' 2>/dev/null | head -n 1)
    if [ -z "$MANIFEST" ]; then
        echo "Downloaded source archive does not contain rust_tui/Cargo.toml." >&2
        return 1
    fi
    SRC_ROOT=$(dirname "$(dirname "$MANIFEST")")
    echo "Building db3-1 from source..."
    (cd "$SRC_ROOT/rust_tui" && cargo build --release)
    if [ "$OS" = "windows" ]; then
        BIN_PATH="$SRC_ROOT/rust_tui/target/release/db3-1.exe"
        TARGET="db3-1.exe"
    else
        BIN_PATH="$SRC_ROOT/rust_tui/target/release/db3-1"
        TARGET="db3-1"
    fi
    [ -f "$BIN_PATH" ] || { echo "Build failed: $BIN_PATH not found." >&2; return 1; }
    install_binary "$BIN_PATH" "$TARGET"
}

cleanup() {
    if [ -n "$TMP_DIR" ] && [ -d "$TMP_DIR" ]; then
        rm -rf "$TMP_DIR"
    fi
}
trap cleanup EXIT

if [ "$FROM_SOURCE" = "1" ]; then
    build_from_source
else
    fetch_release
fi
