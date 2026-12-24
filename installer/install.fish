#!/usr/bin/env fish

set -g repo musabbinnaveed249-sys/db3_project
set -g version latest
set -g install_dir ""
set -g use_system 0
set -g from_source 0
set -g bin_name db3-1

if set -q DB3_REPO; and test -n "$DB3_REPO"
    set -g repo $DB3_REPO
end
if set -q DB3_VERSION; and test -n "$DB3_VERSION"
    set -g version $DB3_VERSION
end
if set -q DB3_INSTALL_DIR; and test -n "$DB3_INSTALL_DIR"
    set -g install_dir $DB3_INSTALL_DIR
end
if set -q DB3_FROM_SOURCE
    if test "$DB3_FROM_SOURCE" = 1
        set -g from_source 1
    end
end

function usage
    printf '%s\n' \
        'Install db3-1 (DB3 TUI).' \
        '' \
        'Usage: install.fish [options]' \
        '' \
        'Options:' \
        '  --version <tag>     Release tag to install (default: latest)' \
        '  --repo <owner/repo> GitHub repository (default: musabbinnaveed249-sys/db3_project)' \
        '  --dir <path>        Installation directory' \
        '  --system            Install to /usr/local/bin (uses sudo when needed)' \
        '  --source            Build from source instead of downloading a release' \
        '  -h, --help          Show this help' \
        '' \
        'Environment:' \
        '  DB3_REPO, DB3_VERSION, DB3_INSTALL_DIR, DB3_FROM_SOURCE=1'
end

while test (count $argv) -gt 0
    switch $argv[1]
        case --version
            if test (count $argv) -lt 2
                echo "Missing value for --version" >&2
                exit 1
            end
            set -g version $argv[2]
            set argv $argv[3..-1]
        case --repo
            if test (count $argv) -lt 2
                echo "Missing value for --repo" >&2
                exit 1
            end
            set -g repo $argv[2]
            set argv $argv[3..-1]
        case --dir
            if test (count $argv) -lt 2
                echo "Missing value for --dir" >&2
                exit 1
            end
            set -g install_dir $argv[2]
            set argv $argv[3..-1]
        case --system
            set -g use_system 1
            set argv $argv[2..-1]
        case --source
            set -g from_source 1
            set argv $argv[2..-1]
        case -h --help
            usage
            exit 0
        case '*'
            echo "Unknown option: $argv[1]" >&2
            usage >&2
            exit 1
    end
end

set -g os_name (uname -s 2>/dev/null)
switch $os_name
    case 'Linux*'
        set -g os linux
    case 'Darwin*'
        set -g os macos
    case 'MINGW*' 'MSYS*' 'CYGWIN*'
        set -g os windows
    case '*'
        echo "Unsupported operating system: $os_name" >&2
        exit 1
end

set -g arch_name (uname -m 2>/dev/null)
switch $arch_name
    case x86_64 amd64 AMD64
        set -g arch x64
    case aarch64 arm64 ARM64
        set -g arch arm64
    case '*'
        echo "Unsupported architecture: $arch_name" >&2
        exit 1
end

if test -z "$install_dir"
    if test "$os" = windows
        if set -q LOCALAPPDATA; and test -n "$LOCALAPPDATA"
            set -g install_dir "$LOCALAPPDATA/Programs/$bin_name"
        else
            set -g install_dir "$HOME/.local/bin"
        end
    else if test "$use_system" = 1; or test (id -u) -eq 0
        set -g install_dir /usr/local/bin
    else if set -q XDG_BIN_HOME; and test -n "$XDG_BIN_HOME"
        set -g install_dir $XDG_BIN_HOME
    else
        set -g install_dir "$HOME/.local/bin"
    end
end

function download
    set -l url $argv[1]
    set -l out $argv[2]
    if command -q curl
        curl -fL --retry 3 -o $out $url
        return $status
    else if command -q wget
        wget -O $out $url
        return $status
    else
        echo "curl or wget is required to download $url" >&2
        return 1
    end
end

function run_privileged
    if test (id -u) -eq 0
        $argv
    else if command -q sudo
        sudo $argv
    else
        echo "Administrator privileges are required for: $argv" >&2
        return 1
    end
end

function install_binary
    set -l src $argv[1]
    set -l target_name $argv[2]
    set -l dest "$install_dir/$target_name"
    if not mkdir -p "$install_dir" 2>/dev/null
        run_privileged mkdir -p "$install_dir"
        if test $status -ne 0
            return 1
        end
    end
    if test "$os" != windows
        chmod +x "$src" 2>/dev/null
    end
    if not cp "$src" "$dest" 2>/dev/null
        run_privileged cp "$src" "$dest"
        if test $status -ne 0
            return 1
        end
    end
    if test "$os" != windows
        chmod 755 "$dest" 2>/dev/null
        if test $status -ne 0
            run_privileged chmod 755 "$dest"
        end
    end
    echo "Installed $dest"
    if not contains -- "$install_dir" (string split ":" -- "$PATH")
        echo "Add $install_dir to your PATH to run '$bin_name':"
        printf '  export PATH="%s:$PATH"\n' "$install_dir"
    end
end

function ensure_cargo
    if command -q cargo
        return 0
    end
    echo "cargo not found; installing Rust toolchain..."
    if test "$os" = macos; and command -q brew
        brew install rust
        if test $status -ne 0
            echo "brew install rust failed." >&2
            return 1
        end
    else
        if not command -q curl
            echo "curl is required to install Rust. Install Rust from https://rustup.rs and retry." >&2
            return 1
        end
        curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y
        if test $status -ne 0
            return 1
        end
    end
    if test -x "$HOME/.cargo/bin/cargo"
        set -gx PATH "$HOME/.cargo/bin" $PATH
    end
    if not command -q cargo
        echo "Rust installation failed; install cargo and retry." >&2
        return 1
    end
end

function ensure_cc
    if command -q cc; or command -q gcc; or command -q clang
        return 0
    end
    if test "$os" = macos
        echo "A C compiler is required. Run 'xcode-select --install' or 'brew install llvm', then retry." >&2
        return 1
    end
    if test "$os" = windows
        echo "A C compiler is required. Install Visual Studio Build Tools with the C++ workload." >&2
        return 1
    end
    echo "C compiler not found; installing build tools..."
    set -l sudo_cmd
    if test (id -u) -ne 0
        if command -q sudo
            set sudo_cmd sudo
        else
            echo "Administrator privileges (sudo) are required to install a C compiler." >&2
            return 1
        end
    end
    if command -q apt-get
        $sudo_cmd apt-get update
        if test $status -ne 0
            return 1
        end
        $sudo_cmd env DEBIAN_FRONTEND=noninteractive apt-get install -y build-essential
    else if command -q dnf
        $sudo_cmd dnf groupinstall -y "Development Tools"
    else if command -q yum
        $sudo_cmd yum groupinstall -y "Development Tools"
    else if command -q pacman
        $sudo_cmd pacman -S --needed --noconfirm base-devel
    else if command -q zypper
        $sudo_cmd zypper --non-interactive install gcc make
    else if command -q apk
        $sudo_cmd apk add --no-cache build-base
    else
        echo "No supported package manager found. Install a C compiler and retry." >&2
        return 1
    end
    if test $status -ne 0
        return 1
    end
    if not command -q cc; and not command -q gcc; and not command -q clang
        echo "C compiler installation failed." >&2
        return 1
    end
end

function fetch_release
    set -l asset
    set -l target
    switch $os
        case windows
            if test "$arch" = x64
                set asset db3-1-windows-x64.zip
                set target db3-1.exe
            else
                echo "No Windows $arch release asset is defined." >&2
                return 1
            end
        case linux
            if test "$arch" = x64
                set asset db3-1-linux-x64.zip
            else
                set asset db3-1-linux-arm64.zip
            end
            set target db3-1
        case macos
            set asset db3-1-macos-universal.zip
            set target db3-1
    end

    set -l url
    if test "$version" = latest
        set url "https://github.com/$repo/releases/latest/download/$asset"
    else
        set url "https://github.com/$repo/releases/download/$version/$asset"
    end

    set -l tmp (mktemp -d)
    echo "Downloading $url"
    if not download $url "$tmp/$asset"
        echo "Release download failed. Check --version/--repo or use --source." >&2
        rm -rf $tmp
        return 1
    end

    if string match -q '*.zip' -- $asset
        if command -q unzip
            unzip -oq "$tmp/$asset" -d $tmp
        else if command -q python3
            python3 -m zipfile -e "$tmp/$asset" $tmp
        else
            echo "unzip or python3 is required to extract $asset" >&2
            rm -rf $tmp
            return 1
        end
    else
        if not command -q tar
            echo "tar is required to extract $asset" >&2
            rm -rf $tmp
            return 1
        end
        tar -xzf "$tmp/$asset" -C $tmp
    end
    if test $status -ne 0
        echo "Failed to extract $asset" >&2
        rm -rf $tmp
        return 1
    end

    set -l bin (find $tmp -type f -name $target 2>/dev/null | head -n 1)
    if test -z "$bin"
        echo "Could not find $target in the release archive." >&2
        rm -rf $tmp
        return 1
    end
    install_binary $bin $target
    set -l rc $status
    rm -rf $tmp
    return $rc
end

function build_from_source
    ensure_cargo
    if test $status -ne 0
        return 1
    end
    ensure_cc
    if test $status -ne 0
        return 1
    end

    set -l tmp (mktemp -d)
    echo "Downloading source..."
    if test "$version" = latest
        if not download "https://github.com/$repo/archive/refs/heads/main.tar.gz" "$tmp/src.tar.gz"
            if not download "https://github.com/$repo/archive/refs/heads/master.tar.gz" "$tmp/src.tar.gz"
                rm -rf $tmp
                return 1
            end
        end
    else
        if not download "https://github.com/$repo/archive/refs/tags/$version.tar.gz" "$tmp/src.tar.gz"
            rm -rf $tmp
            return 1
        end
    end
    tar -xzf "$tmp/src.tar.gz" -C $tmp
    if test $status -ne 0
        rm -rf $tmp
        return 1
    end

    set -l manifest (find $tmp -type f -path '*/rust_tui/Cargo.toml' 2>/dev/null | head -n 1)
    if test -z "$manifest"
        echo "Downloaded source archive does not contain rust_tui/Cargo.toml." >&2
        rm -rf $tmp
        return 1
    end
    set -l src_root (dirname (dirname $manifest))
    echo "Building db3-1 from source..."
    pushd "$src_root/rust_tui" >/dev/null
    cargo build --release
    set -l build_status $status
    popd >/dev/null
    if test $build_status -ne 0
        rm -rf $tmp
        return 1
    end

    set -l target db3-1
    if test "$os" = windows
        set target db3-1.exe
    end
    set -l bin "$src_root/rust_tui/target/release/$target"
    if not test -f "$bin"
        echo "Build failed: $bin not found." >&2
        rm -rf $tmp
        return 1
    end
    install_binary $bin $target
    set -l rc $status
    rm -rf $tmp
    return $rc
end

set -g rc 0
if test "$from_source" = 1
    build_from_source
    set -g rc $status
else
    fetch_release
    set -g rc $status
end
exit $rc
