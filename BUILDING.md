# Building db3-1

## GitHub Actions workflow

`.github/workflows/build.yml` builds the Rust frontend and C backend from the checked-out source for each platform. Start it manually from the repository's **Actions** tab: select **Build db3-1**, then **Run workflow**.

The workflow uploads workflow artifacts only; it does not create a GitHub Release or attach assets to one. Download the four artifacts from the completed run and attach them unchanged to the intended GitHub Release:

| Platform | Artifact | Binary inside |
| --- | --- | --- |
| Windows x64 | `db3-1-windows-x64.zip` | `db3-1.exe` |
| Linux x86-64 | `db3-1-linux-x64.zip` | `db3-1` |
| Linux ARM64 | `db3-1-linux-arm64.zip` | `db3-1` |
| macOS Universal | `db3-1-macos-universal.zip` | `db3-1` |

The installers expect these fixed filenames under `releases/latest/download/`. Run the workflow from the commit the release tag points to; the workflow does not create or move tags.

## Local builds and source installers

Build requirements:

- Rust stable toolchain (`cargo`, `rustc`)
- C compiler and platform build tools:
  - Windows: MSVC Build Tools with the Windows SDK
  - macOS: Xcode Command Line Tools or Clang
  - Linux: GCC and libc development headers

```sh
cargo build --release --manifest-path rust_tui/Cargo.toml
```

The executable is written to `rust_tui/target/release/db3-1.exe` on Windows and `rust_tui/target/release/db3-1` on macOS and Linux.

The installers can build and install from source:

```sh
sh installer/install.sh --source
fish installer/install.fish --source
powershell -ExecutionPolicy Bypass -File .\installer\install.ps1 -Source
pwsh -File ./installer/install.ps1 -Source
```

`--source` downloads the source archive from GitHub for the selected branch/tag; it ignores the local checkout and any local changes. It installs missing Rust through Homebrew/rustup on Unix and `winget` on Windows (PowerShell), and installs Linux build tools through the platform package manager with `sudo`. A missing C compiler on macOS, or on Windows when using `install.sh`/`install.fish`, stops with an error. `install.ps1` can install Visual Studio Build Tools with `winget`.

## Repository layout

The C backend is in `c_cli/` (`dataframetable3.c` and `gdt/`); the Rust TUI is in `rust_tui/` (`build.rs` compiles and links the C static library; `src/` contains the TUI and PTY/FFI code). Installers are in `installer/`, and the build workflow is in `.github/workflows/build.yml`.
