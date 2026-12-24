#Requires -Version 5.1
param(
    [string]$Repo,
    [string]$Version,
    [string]$InstallDir,
    [switch]$System,
    [switch]$Source,
    [switch]$Help
)

$ErrorActionPreference = 'Stop'
$BinName = 'db3-1'

if ($Help) {
    @'
Install db3-1 (DB3 TUI).

Usage: install.ps1 [options]

Options:
  -Version <tag>      Release tag to install (default: latest)
  -Repo <owner/repo>  GitHub repository (default: musabbinnaveed249-sys/db3_project)
  -InstallDir <path>  Installation directory
  -System             Install to /usr/local/bin on Unix (uses sudo when needed)
  -Source             Build from source (Windows; on Unix delegates to install.sh)
  -Help               Show this help

Environment:
  DB3_REPO, DB3_VERSION, DB3_INSTALL_DIR, DB3_FROM_SOURCE=1
'@
    exit 0
}

if (-not $Repo) {
    if ($env:DB3_REPO) { $Repo = $env:DB3_REPO } else { $Repo = 'musabbinnaveed249-sys/db3_project' }
}
if (-not $Version) {
    if ($env:DB3_VERSION) { $Version = $env:DB3_VERSION } else { $Version = 'latest' }
}
if (-not $InstallDir -and $env:DB3_INSTALL_DIR) {
    $InstallDir = $env:DB3_INSTALL_DIR
}
if ($env:DB3_FROM_SOURCE -eq '1') {
    $Source = $true
}

$isWindowsHost = $true
$isMacHost = $false
$isLinuxHost = $false
if ($PSVersionTable.PSVersion.Major -ge 6) {
    $isWindowsHost = $IsWindows
    $isMacHost = $IsMacOS
    $isLinuxHost = $IsLinux
}

if ($isWindowsHost) {
    $uname = 'windows'
} else {
    $uname = (& uname -s 2>$null)
    if ($uname -like 'Linux*') { $isLinuxHost = $true; $uname = 'linux' }
    elseif ($uname -like 'Darwin*') { $isMacHost = $true; $uname = 'macos' }
    else { throw "Unsupported operating system: $uname" }
}

if ($isWindowsHost) {
    $arch = if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') { 'arm64' } else { 'x64' }
} else {
    $machine = (& uname -m 2>$null)
    switch -Regex ($machine) {
        '^(x86_64|amd64|AMD64)$' { $arch = 'x64'; break }
        '^(aarch64|arm64|ARM64)$' { $arch = 'arm64'; break }
        default { throw "Unsupported architecture: $machine" }
    }
}

if ($Source -and -not $isWindowsHost) {
    $shScript = $null
    if ($PSScriptRoot) {
        $candidate = Join-Path $PSScriptRoot 'install.sh'
        if (Test-Path -LiteralPath $candidate) { $shScript = $candidate }
    }
    if (-not $shScript) {
        throw "Source builds on Unix: run install.sh --source (PowerShell can install the release binary directly)."
    }
    $bashArgs = @($shScript, '--source', '--repo', $Repo, '--version', $Version)
    if ($InstallDir) { $bashArgs += @('--dir', $InstallDir) }
    if ($System) { $bashArgs += '--system' }
    & bash @bashArgs
    exit $LASTEXITCODE
}

function Get-ReleaseUrl([string]$RepoName, [string]$Ver, [string]$Asset) {
    if ($Ver -eq 'latest') {
        return "https://github.com/$RepoName/releases/latest/download/$Asset"
    }
    return "https://github.com/$RepoName/releases/download/$Ver/$Asset"
}

function Save-File([string]$Url, [string]$OutFile) {
    $ProgressPreference = 'SilentlyContinue'
    try {
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
    } catch { }
    if ($PSVersionTable.PSVersion.Major -ge 6) {
        Invoke-WebRequest -Uri $Url -OutFile $OutFile
    } else {
        Invoke-WebRequest -Uri $Url -OutFile $OutFile -UseBasicParsing
    }
}

function Resolve-InstallDir {
    if ($script:InstallDir) { return $script:InstallDir }
    if ($isWindowsHost) {
        return (Join-Path $env:LOCALAPPDATA "Programs\$BinName")
    }
    $uid = (& id -u 2>$null)
    if ($System -or $uid -eq '0') { return '/usr/local/bin' }
    if ($env:XDG_BIN_HOME) { return $env:XDG_BIN_HOME }
    return (Join-Path $HOME '.local/bin')
}

function Install-Binary([string]$SourcePath, [string]$TargetName) {
    $destDir = Resolve-InstallDir
    $destPath = Join-Path $destDir $TargetName
    $useSudo = $false

    if (-not (Test-Path -LiteralPath $destDir)) {
        try {
            New-Item -ItemType Directory -Force -Path $destDir | Out-Null
        } catch {
            if (-not $isWindowsHost -and (Get-Command sudo -ErrorAction SilentlyContinue)) {
                & sudo mkdir -p $destDir
                if ($LASTEXITCODE -ne 0) { throw "Could not create $destDir" }
                $useSudo = $true
            } else { throw }
        }
    }

    try {
        if ($useSudo) { throw 'use sudo' }
        Copy-Item -LiteralPath $SourcePath -Destination $destPath -Force
    } catch {
        if (-not $isWindowsHost -and (Get-Command sudo -ErrorAction SilentlyContinue)) {
            & sudo cp $SourcePath $destPath
            if ($LASTEXITCODE -ne 0) { throw "Could not copy to $destPath" }
        } else { throw }
    }

    if (-not $isWindowsHost) {
        & chmod 755 $destPath 2>$null
        if ($LASTEXITCODE -ne 0 -and (Get-Command sudo -ErrorAction SilentlyContinue)) {
            & sudo chmod 755 $destPath
            if ($LASTEXITCODE -ne 0) { throw "Could not set permissions on $destPath" }
        }
    }

    Write-Host "Installed $destPath"

    if ($isWindowsHost) {
        $userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
        $entries = @()
        if ($userPath) { $entries = $userPath -split ';' }
        if ($entries -notcontains $destDir) {
            $newPath = if ($userPath) { "$userPath;$destDir" } else { $destDir }
            [Environment]::SetEnvironmentVariable('Path', $newPath, 'User')
        }
        $env:Path = "$destDir;$env:Path"
        Write-Host "Added $destDir to your user PATH. Open a new terminal before running '$BinName'."
    } else {
        $pathEntries = ($env:PATH -split ':')
        if ($pathEntries -notcontains $destDir) {
            Write-Host "Add $destDir to your PATH to run '$BinName':"
            Write-Host ('  export PATH="' + $destDir + ':$PATH"')
        }
    }
}

function Find-Binary([string]$Root, [string]$Name) {
    $found = Get-ChildItem -LiteralPath $Root -Recurse -File -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -eq $Name } |
        Select-Object -First 1
    if (-not $found) { throw "Could not find $Name in the downloaded archive." }
    return $found.FullName
}

function Install-Release {
    if ($isWindowsHost) {
        if ($arch -ne 'x64') { throw "No Windows $arch release asset is defined." }
        $asset = 'db3-1-windows-x64.zip'
        $target = 'db3-1.exe'
    } elseif ($isMacHost) {
        $asset = 'db3-1-macos-universal.zip'
        $target = 'db3-1'
    } else {
        if ($arch -eq 'x64') { $asset = 'db3-1-linux-x64.zip' }
        else { $asset = 'db3-1-linux-arm64.zip' }
        $target = 'db3-1'
    }

    $tmp = Join-Path ([IO.Path]::GetTempPath()) ("db3-install-" + [Guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Force -Path $tmp | Out-Null
    try {
        $url = Get-ReleaseUrl $Repo $Version $asset
        $archive = Join-Path $tmp $asset
        Write-Host "Downloading $url"
        try {
            Save-File $url $archive
        } catch {
            throw "Release download failed. Check -Version/-Repo or use -Source. ($($_.Exception.Message))"
        }

        if ($asset.EndsWith('.zip')) {
            Expand-Archive -LiteralPath $archive -DestinationPath $tmp -Force
        } else {
            & tar -xzf $archive -C $tmp
            if ($LASTEXITCODE -ne 0) { throw "Failed to extract $asset" }
        }

        $binary = Find-Binary $tmp $target
        Install-Binary $binary $target
    } finally {
        Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue
    }
}

function Ensure-Cargo {
    if (Get-Command cargo -ErrorAction SilentlyContinue) { return }
    Write-Host 'cargo not found; installing Rust toolchain with winget...'
    if (-not (Get-Command winget -ErrorAction SilentlyContinue)) {
        throw 'winget is required to install Rust automatically. Install Rust from https://rustup.rs and retry.'
    }
    & winget install --id Rustlang.Rustup -e --accept-package-agreements --accept-source-agreements
    $machinePath = [Environment]::GetEnvironmentVariable('Path', 'Machine')
    $userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
    $env:Path = "$machinePath;$userPath"
    $cargoBin = Join-Path $env:USERPROFILE '.cargo\bin'
    if (Test-Path -LiteralPath $cargoBin) { $env:Path = "$cargoBin;$env:Path" }
    if (-not (Get-Command cargo -ErrorAction SilentlyContinue) -and (Get-Command rustup -ErrorAction SilentlyContinue)) {
        & rustup default stable
    }
    if (-not (Get-Command cargo -ErrorAction SilentlyContinue)) {
        throw 'Rust installation failed. Install cargo and retry.'
    }
}

function Ensure-Msvc {
    $vswhere = $null
    if (${env:ProgramFiles(x86)}) {
        $candidate = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
        if (Test-Path -LiteralPath $candidate) { $vswhere = $candidate }
    }
    $hasMsvc = $false
    if ($vswhere) {
        $install = & $vswhere -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null
        if ($LASTEXITCODE -eq 0 -and $install) { $hasMsvc = $true }
    }
    if ($hasMsvc) { return }
    if (-not (Get-Command winget -ErrorAction SilentlyContinue)) {
        throw 'Visual Studio Build Tools with the C++ workload are required. Install them and retry.'
    }
    Write-Host 'Visual Studio C++ Build Tools not found; installing with winget...'
    & winget install --id Microsoft.VisualStudio.2022.BuildTools -e `
        --accept-package-agreements --accept-source-agreements `
        --override '--wait --quiet --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended'
}

function Build-FromSource {
    if (-not $isWindowsHost) {
        throw 'Source builds on Unix: run install.sh --source.'
    }
    Ensure-Cargo
    Ensure-Msvc

    $tmp = Join-Path ([IO.Path]::GetTempPath()) ("db3-src-" + [Guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Force -Path $tmp | Out-Null
    try {
        if ($Version -eq 'latest') {
            $srcUrl = "https://github.com/$Repo/archive/refs/heads/main.zip"
        } else {
            $srcUrl = "https://github.com/$Repo/archive/refs/tags/$Version.zip"
        }
        $archive = Join-Path $tmp 'source.zip'
        Write-Host "Downloading $srcUrl"
        try {
            Save-File $srcUrl $archive
        } catch {
            if ($Version -eq 'latest') {
                $srcUrl = "https://github.com/$Repo/archive/refs/heads/master.zip"
                Write-Host "Downloading $srcUrl"
                Save-File $srcUrl $archive
            } else { throw }
        }
        Expand-Archive -LiteralPath $archive -DestinationPath $tmp -Force
        $manifest = Get-ChildItem -LiteralPath $tmp -Recurse -File |
            Where-Object { $_.FullName -like '*\rust_tui\Cargo.toml' } |
            Select-Object -First 1
        if (-not $manifest) { throw 'Source archive does not contain rust_tui/Cargo.toml.' }
        $crateDir = $manifest.Directory.FullName
        Write-Host 'Building db3-1 from source...'
        Push-Location $crateDir
        try {
            & cargo build --release
            if ($LASTEXITCODE -ne 0) { throw 'cargo build --release failed.' }
        } finally {
            Pop-Location
        }
        $binary = Join-Path $crateDir 'target\release\db3-1.exe'
        if (-not (Test-Path -LiteralPath $binary)) { throw "Build failed: $binary not found." }
        Install-Binary $binary 'db3-1.exe'
    } finally {
        Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue
    }
}

if ($Source) {
    Build-FromSource
} else {
    Install-Release
}
