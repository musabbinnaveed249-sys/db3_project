# db3-1 — Employee Database

`db3-1` is a terminal-based application for storing and managing employee records. It saves each database in a `.mbin3` file. You can add, edit, search, delete, import, and export employee records, and optionally protect a database with a password.

Each employee record contains a name, phone number, date of birth, gender, qualification, and job title. Age is calculated automatically from the date of birth and the current date.

`db3-1` runs the original C command-line interface as a backend inside a full-screen terminal interface:

- **Records** (top pane) displays the database table output.
- **Console** (bottom pane) is the live command-line interface. Type commands there, including password prompts, search filters, updates, and confirmations.

Both panes are part of one executable. The `--cli` option starts the original command-line interface directly without the full-screen terminal interface.

## Download

Download the prebuilt version for your operating system from the latest GitHub Release. You do not need to download the source code or compile the program.

| Operating system | Download | Package contents |
| --- | --- | --- |
| **Windows 64-bit** | [db3-1-windows-x64.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-windows-x64.zip) | `db3-1.exe` |
| **Linux x86-64** | [db3-1-linux-x64.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-linux-x64.zip) | `db3-1` |
| **Linux ARM64** | [db3-1-linux-arm64.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-linux-arm64.zip) | `db3-1` |
| **macOS (Universal)** | [db3-1-macos-universal.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-macos-universal.zip) | `db3-1` for Intel and Apple silicon Macs |

[View all releases and release notes](https://github.com/musabbinnaveed249-sys/db3_project/releases)

The download links above always point to the assets with these filenames in the latest published release. To download an older version, open **View all releases**, select the required version, and download the matching archive from its **Assets** section.

## Install with a script

The repository includes installers in `installer/`. They download the matching release asset and install `db3-1` automatically. The commands below use the repository `musabbinnaveed249-sys/db3_project` on branch `main`; replace the URL if the repository is hosted elsewhere.

### PowerShell (Windows, macOS, Linux)

```powershell
irm https://raw.githubusercontent.com/musabbinnaveed249-sys/db3_project/main/installer/install.ps1 | iex
```

From a local clone:

```powershell
powershell -ExecutionPolicy Bypass -File .\installer\install.ps1
```

### Bash / sh / zsh (macOS, Linux, Git Bash on Windows)

```sh
curl -fsSL https://raw.githubusercontent.com/musabbinnaveed249-sys/db3_project/main/installer/install.sh | sh
```

From a local clone:

```sh
chmod +x installer/install.sh
./installer/install.sh
```

### Fish (macOS, Linux)

```fish
curl -fsSL https://raw.githubusercontent.com/musabbinnaveed249-sys/db3_project/main/installer/install.fish | fish
```

From a local clone:

```fish
chmod +x installer/install.fish
./installer/install.fish
```

The scripts install to:

| Platform | Default directory |
| --- | --- |
| Windows | `%LOCALAPPDATA%\Programs\db3-1` (added to the user `PATH`) |
| macOS / Linux / Git Bash | `~/.local/bin` |
| macOS / Linux with `--system` or root | `/usr/local/bin` (uses `sudo` when needed) |

Useful options:

```sh
./installer/install.sh --version v0.1.0
./installer/install.sh --dir "$HOME/bin"
./installer/install.sh --system
./installer/install.sh --source
./installer/install.sh --help
```

`install.fish` accepts the same options. `install.ps1` accepts `-Version`, `-InstallDir`, `-System`, `-Source`, and `-Help`. With `--source` (`-Source` in PowerShell), the script builds from source instead of downloading a release. Windows uses `winget` for Rustup and Visual Studio Build Tools; macOS uses Homebrew when available, otherwise rustup; Linux uses rustup and `sudo` with the available package manager.

Release binaries are not code-signed. See the platform notes below if Windows or macOS shows a security warning.

### Manual installation

#### Windows 64-bit

1. Download [db3-1-windows-x64.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-windows-x64.zip).
2. Before extracting it, right-click the downloaded ZIP file in File Explorer and select **Properties**. On the **General** tab, look near the bottom for a **Security** notice saying that the file came from another computer. If an **Unblock** checkbox is available, select it, click **Apply**, and then **OK**. If there is no Unblock checkbox, continue.
3. Right-click the ZIP file and select **Extract All**. Do not run `db3-1.exe` from inside the ZIP archive.
4. Open the extracted folder. Run `db3-1.exe`, or open PowerShell in that folder and enter:

   ```powershell
   .\db3-1.exe employees
   ```

This opens `employees.mbin3`, or creates it if it does not exist. Replace `employees` with a different database name when needed.

##### Windows 11 security warnings

The Windows executable is not code-signed. Windows 11 can therefore show different warnings depending on which security feature blocks it. These warnings are not interchangeable:

- **“Windows protected your PC” (Microsoft Defender SmartScreen):** Select **More info**. Check that the app is `db3-1.exe` and that you downloaded it from the official release page. If **Run anyway** is offered and you trust the download, select it. Some Windows policies do not offer this option.
- **A downloaded-file warning or blocked-file message:** Use the ZIP file's **Properties → General → Unblock** procedure above, then extract the ZIP again. This removes the download-origin mark from that file; it does not turn off SmartScreen or Smart App Control.
- **“Smart App Control blocked an app” (Smart App Control):** Windows 11 does not provide an exception for one specific executable. If you choose to run this unsigned build, the only user-facing option is to turn Smart App Control off system-wide: open **Windows Security → App & browser control → Smart App Control settings**, then select **Off**. This reduces protection for other applications too; it is not a db3-1-only exception. On recent Windows updates, Microsoft supports turning Smart App Control back on from the same settings page. Keep Windows updated and consult [Microsoft's Smart App Control FAQ](https://support.microsoft.com/en-us/windows/security/threat-malware-protection/smart-app-control-frequently-asked-questions) for the current availability on your Windows version.

Do not disable Microsoft Defender Antivirus, create an antivirus exclusion, or restore a file that Defender identifies as malware. If Windows reports a malware detection, an administrator restriction, or a message other than an unsigned/unknown-publisher warning, stop and check the exact detection or contact your administrator. See Microsoft's guidance on [downloaded-file blocking](https://support.microsoft.com/en-us/windows/security/information-about-the-attachment-manager-in-microsoft-windows), [Smart App Control](https://support.microsoft.com/en-us/windows/security/threat-malware-protection/smart-app-control-frequently-asked-questions), and [Windows Security app and browser control](https://support.microsoft.com/en-us/windows/security/windows-security/app-browser-control-in-the-windows-security-app).

#### Linux x86-64 and ARM64

1. Download [db3-1-linux-x64.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-linux-x64.zip) or [db3-1-linux-arm64.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-linux-arm64.zip) for your architecture.
2. Extract the ZIP archive.
3. Open a terminal in the extracted folder and run:

   ```bash
   chmod +x db3-1
   ./db3-1 employees
   ```

This opens `employees.mbin3`, or creates it if it does not exist.

#### macOS (Intel and Apple silicon)

The macOS download is a universal command-line executable for both Intel-based Macs and Apple silicon Macs. It is not signed or notarized by Apple. Recent macOS versions may therefore prevent it from running because it was downloaded from the internet.

1. Download [db3-1-macos-universal.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-macos-universal.zip).
2. Extract the ZIP archive.
3. Open Terminal and change to the folder containing the extracted `db3-1` file. For example, type `cd ` (including the trailing space), drag the extracted folder from Finder into the Terminal window, and press Enter.
4. Remove the quarantine attribute from this executable, make it executable, and launch it:

   ```bash
   xattr -d com.apple.quarantine ./db3-1
   chmod +x ./db3-1
   ./db3-1 employees
   ```

The `xattr` command removes the internet-download quarantine attribute from **this `db3-1` executable only**. It does not disable Gatekeeper for the Mac. If `xattr` reports `No such xattr: com.apple.quarantine`, the attribute is already absent; continue with `chmod` and run `db3-1`.

This opens `employees.mbin3`, or creates it if it does not exist. Replace `employees` with a different database name when needed.

Because `db3-1` is a standalone terminal executable rather than a macOS `.app` bundle, Apple's **System Settings → Privacy & Security → Open Anyway** instructions for apps may not show an entry for it. The Terminal procedure above is the relevant way to remove the quarantine attribute from this downloaded command-line file.

Only do this for a copy downloaded from the official GitHub Release linked above. If macOS reports that the file contains malware, **“will damage your computer,”** or is damaged/corrupted, do not remove security attributes to force it to run. Delete the file and download a fresh copy from the official release. Apple's guidance explains the difference between an unidentified developer warning and malware or tampering alerts: [Safely open apps on your Mac](https://support.apple.com/en-us/102445).

## First launch and password protection

You can start `db3-1` with or without a database filename. Without one, the Console pane asks which `.mbin3` file to open or create:

```text
Open/Create .mbin3 file:
```

If you have not supplied a password on the command line, the program asks whether the database is password-protected. Press Enter for **No**, or enter `Y` / `Yes` for **Yes**. If the database is protected, enter its password when prompted.

A new password must contain at least 13 characters, including:

- One letter (`A–Z` or `a–z`).
- One digit (`0–9`).
- One printable special character (a character that is neither a letter nor a digit).

You can supply the password when starting the program with `-pswrd` or `-password`:

```text
db3-1 employees -pswrd "MyStrongPass#01"
```

## Startup options

Options go after the database filename and can be supplied in either order. They are forwarded to the backend console when the full-screen interface starts.

| Option | Purpose |
| --- | --- |
| `-lim <number>` | Number of records to load initially. The default is `100`; accepted values are `0`–`1000`. |
| `-pswrd <password>` | Supply the database password without an interactive password prompt. |
| `-password <password>` | Alias for `-pswrd`. |

Examples:

```text
db3-1 employees -lim 250
db3-1 employees -pswrd "MyStrongPass#01" -lim 50
db3-1 -lim 50
```

To run only the original command-line interface without the full-screen Records and Console panes:

```text
db3-1 --cli
```

## Using db3-1

The main screen is divided into two panes:

- **Database Records** (top) shows the table output for the current view. Its title includes the open database filename once a database is loaded. Before a database is opened, it shows `DB not yet accessed`.
- **Console** (bottom) runs the original command-line interface. Prompts, errors, colored output, and the cursor appear here. Type commands in this pane; the table output updates in the Records pane.

The table displays the records in the current view. Each row has these columns:

| Column | Meaning |
| --- | --- |
| `#` | Record number, starting at `0`. |
| `NAME` | Employee name. |
| `PHONE NO.` | Phone number. |
| `DATE OF BIRTH` | Date of birth. |
| `AGE` | Age calculated from the date of birth. |
| `GENDER` | `Male` or `Female`. |
| `QUALIFICATION` | Qualification. |
| `JOB TITLE` | Job title. |

The status line shows how many records match the current filters, the record range being viewed, and the total number of records in the database.

### Loaded record range

You can load and view up to **1,000 records at a time**. The initial range starts at record `0`; its size is controlled by `-lim` (default `100`). Filters only search records in the loaded range. Use `update` to move to another part of the database before filtering it.

```text
u -l 0 -u 100       # Load records 0 through 99
u -l 100 -u 200     # Load records 100 through 199
u -u default        # Set the upper limit to the default (100)
```

The upper limit is exclusive: `u -l 100 -u 200` loads records `100` through `199`.

## TUI controls

All ordinary keys are sent to the Console pane, so the command-line interface works the same way it does in a terminal. The Records pane is active when `db3-1` starts; click a pane to make it active before using the scrolling shortcuts.

| Input | Action |
| --- | --- |
| Typing, Enter, Backspace, arrows, Tab, Esc, Home, End, Delete, Page Up, Page Down | Sent to the Console pane |
| Ctrl+C / Ctrl+D / Ctrl+Z / Ctrl+\ | Sent to the Console pane |
| Mouse click | Select the Records or Console pane |
| Mouse wheel | Scroll the pane under the pointer |
| Drag a scrollbar | Scroll the Records or Console pane |
| Scroll over a scrollbar | Scroll that pane |
| Drag the border between Records and Console | Resize the two panes |
| Ctrl+Up / Ctrl+Down | Scroll the active pane vertically |
| Ctrl+Left / Ctrl+Right | Scroll the active pane horizontally |
| Ctrl+PageUp / Ctrl+PageDown | Page-scroll the active pane |
| Ctrl+Q | Exit the full-screen interface immediately |

Save changes with `s` or `x` in the Console pane. `Ctrl+Q` closes the interface without asking the backend to save first.

When the console session ends — for example, after typing `x` or `exit` — a **Session ended** dialog appears over the Records pane:

- If the session closed normally, it reports `The database session was closed.`
- If the session ended with an error, it reports `The console session ended. Check the Console pane for errors.` The Console pane remains visible with the error output.

The dialog offers:

- `O` — open another database (starts a fresh Console with no startup arguments).
- `Q` or `Esc` — exit `db3-1`.

## Commands

Commands are typed in the Console pane. They are lowercase and case-sensitive. Each command has a short form and a full form. Run a command by itself to use its interactive prompts where available, or supply options directly.

| Short form | Full form | Purpose |
| --- | --- | --- |
| `f` | `filter` | Find records by one or more fields. |
| `u` | `update` | Change the loaded record range. |
| `o` | `overwrite` | Edit an existing record. |
| `a` | `append` | Add records or import a CSV file. |
| `del` | `delete` | Delete records. |
| `expt` | `export` | Export records to CSV or text. |
| `s` | `save` | Save changes or change password protection. |
| `x` | `exit` | Save changes and close the console session. |

### Find records — `f` / `filter`

The interactive form asks for each of the seven filters: name, phone number, age, date of birth, gender, qualification, and job title. Enter a blank value or `All` to clear a text, date, or gender filter. Enter `0` to clear the age filter.

You can also set several filters in one command:

```text
f -name "Ali" -gender male
f -dob 25/12/0
f -dob "0/11/2000" -age 24
f -phone "+92300"
```

| Option | Matching behaviour |
| --- | --- |
| `-name <text>` | Name starts with the supplied text. |
| `-phone <text>` | Phone number starts with the supplied text. |
| `-qual <text>` | Qualification starts with the supplied text. |
| `-job <text>` | Job title starts with the supplied text. |
| `-age <number>` | Exact age match; `0` clears this filter. |
| `-dob <date>` | Date-of-birth match. Use `0` for any day, month, or year. |
| `-gender <value>` | `male`, `m`, `female`, or `f`. |

Text filters are case-insensitive prefix searches, not substring searches. Age and gender must match exactly. Date components match exactly unless a component is `0`, which acts as a wildcard. For example, `25/12/0` matches 25 December in any year.

If a filter command contains an invalid option or value, `db3-1` reports the error and resets the active filters.

### Change the loaded range — `u` / `update`

Use `update` to load a different range of records:

```text
u -l 100 -u 200
u -l 500 -u 600
u -l default -u default
```

- `-l` sets the first record to load.
- `-u` sets the record immediately after the last one to load.
- The range can contain no more than 1,000 records.
- `default` (or `dflt`) restores the default range. The default size is set by `-lim`, or `100` when `-lim` was not supplied.

Running `u` without options opens the interactive range prompts.

### Add records — `a` / `append`

Run `a` by itself to add records interactively. For each record, enter the name, phone number, date of birth, gender, qualification, and job title.

You can also add one record with a command:

```text
a -name "Sara Ahmed" -phone +923111234567 -qual Masters -job Engineer -dob 1998-03-14 -gender female
```

All six fields are required when using this form. The available options are `-name`, `-phone`, `-qual`, `-job`, `-dob`, and `-gender`.

A record is rejected if it duplicates an existing record. A duplicate is determined by comparing all four text fields without regard to letter case, along with the date of birth and gender.

### Import records from CSV

Use `append -csv` to import records from a CSV file:

```text
a -csv employees.csv
```

The first row must contain a header for each required field. Header names are case-insensitive and may appear in any order.

| Field | Accepted header names |
| --- | --- |
| Name | `name` |
| Phone number | `phone`, `phone no.` |
| Date of birth | `dob`, `date of birth` |
| Gender | `gender` |
| Qualification | `qual`, `qualification` |
| Job title | `job`, `job role` |

Additional columns, such as `#` or `age`, are ignored. A CSV row must contain valid values for all six fields. Rows that duplicate another row in the same import are rejected.

If a row matches an existing database record, the import stops unless you use `-match_ignore`. With that option, matching rows are skipped:

```text
append -csv employees.csv -match_ignore
```

Add `-silently_continue` to suppress the warnings for skipped matches:

```text
append -csv employees.csv -match_ignore -silently_continue
```

### Edit a record — `o` / `overwrite`

Use the record number shown in the `#` column. For an interactive edit:

```text
o 5
```

For a direct edit, specify only the fields you want to change:

```text
o 5 -phone +923001234567 -dob 1995-05-12
```

The available options are `-name`, `-phone`, `-qual`, `-job`, `-dob`, and `-gender`. Press Enter during an interactive edit to keep the current value. In the option form, an empty value or `All` also leaves that field unchanged. The `-age` option is not available; age is calculated from the date of birth.

An edit is rejected if it would make the record a duplicate of another record.

### Delete records — `del` / `delete`

Delete one record by its number:

```text
del -l 12
```

Delete a range of records:

```text
del -l 10 -u 20
```

This deletes records `10` through `19`; the upper limit is exclusive.

Delete all records currently shown after filtering:

```text
del -displayed
```

The program asks you to confirm a deletion. Deleting the displayed records also clears the active filters.

### Export records — `expt` / `export`

Export a range to CSV:

```text
export -csv employees.csv -l 0 -u 50
```

Export the records currently displayed after filtering:

```text
export -txt filtered-employees.txt -displayed
```

You can export one record with `-l <number>`, a range with `-l <start> -u <end>`, or the currently displayed results with `-displayed`. The upper limit of a range is exclusive.

Add `-max_width` to use wider columns in text exports and the long date and gender formats in CSV exports:

```text
export -csv employees.csv -l 0 -u 50 -max_width
```

The filename is used exactly as entered. The export is written to the current working directory; an existing file with the same name is overwritten.

### Save changes — `s` / `save`

Changes are not written to the database file until you save or exit. Run:

```text
save
```

The program asks whether to keep the current password-protection setting. Press Enter or answer `Yes` to keep it. Answer `No` to set a new password.

To change the password directly:

```text
save -pswrd "AnotherStrong#99"
```

To remove password protection:

```text
save -decrypted
```

Saving keeps the program open. If the save fails, the program reports the error and remains open so you can try again.

### Exit — `x` / `exit`

```text
x
```

or

```text
exit
```

`x` or `exit` saves the database and exits the console session, which opens the **Session ended** dialog. Closing the terminal, terminating the program, or interrupting it before saving can discard unsaved changes. Use `s` whenever you want to make sure your latest changes are written to the database file without exiting.

## Field rules and limits

| Field or limit | Rule |
| --- | --- |
| Name, phone number, qualification, job title | Each can contain up to 94 characters. |
| Gender | Enter `male`, `m`, `female`, or `f` (case-insensitive). |
| Date of birth | Must be a valid calendar date. Future dates are not accepted. |
| Age | The date of birth must produce an age from 16 to 150, inclusive. Age is calculated automatically. |
| Maximum database size | 5,534,751 records. |
| Maximum loaded range | 1,000 records. |

Several numeric date layouts are accepted, using `/` or `-` as separators. Use `YYYY-MM-DD` to avoid ambiguity. Month-name forms such as `25 Dec 2000` and `Dec 25, 2000` are also accepted. For filters only, a date component of `0` means “any value” for that component.

When entering a command, separate arguments with spaces. Put double quotes around values containing spaces:

```text
f -name "Sara Ahmed"
a -name "Sara Ahmed" -phone 03001234567 -qual "Bachelor of Science" -job Engineer -dob 1998-03-14 -gender female
```

## Quick command reference

| Task | Example |
| --- | --- |
| Find names beginning with “Ali” | `f -name Ali` |
| Find employees born in any year on 25 December | `f -dob 25/12/0` |
| Load records 100–199 | `u -l 100 -u 200` |
| Edit record 5 | `o 5` |
| Add a record | `a` |
| Import a CSV file | `a -csv employees.csv` |
| Delete record 12 | `del -l 12` |
| Export the displayed results | `expt -csv filtered.csv -displayed` |
| Save without leaving | `s` |
| Save and exit | `x` |

## Building from source

Release binaries are built directly from the source in this repository by the GitHub Actions workflow in `.github/workflows/build.yml`. Run it manually from the repository's **Actions** tab: select **Build db3-1**, then **Run workflow**. The workflow builds the Rust frontend and the C backend together for each platform and uploads these artifacts:

| Platform | Artifact | Binary inside |
| --- | --- | --- |
| Windows x64 | `db3-1-windows-x64.zip` | `db3-1.exe` |
| Linux x86-64 | `db3-1-linux-x64.zip` | `db3-1` |
| Linux ARM64 | `db3-1-linux-arm64.zip` | `db3-1` |
| macOS Universal | `db3-1-macos-universal.zip` | `db3-1` |

The installers can also build from source and install missing prerequisites:

```sh
./installer/install.sh --source
./installer/install.fish --source
powershell -ExecutionPolicy Bypass -File .\installer\install.ps1 -Source
```

For a manual local build, run `cargo build --release --manifest-path rust_tui/Cargo.toml`. The executable is written to `rust_tui/target/release/db3-1.exe` on Windows and `rust_tui/target/release/db3-1` on macOS and Linux. `build.rs` compiles `../c_cli/dataframetable3.c` with `c_cli` as the include path into the `db3backend` static library and links it into the Rust executable.

## Repository layout

```text
.github/
  workflows/build.yml    Builds release executables from source
c_cli/
  dataframetable3.c      C backend / original CLI entry point
  gdt/                   Header-only C support library
rust_tui/
  Cargo.toml
  Cargo.lock
  build.rs               Compiles and links the C static library
  src/main.rs            Ratatui TUI, input, layout, panes, scrolling
  src/pty.rs             PTY-backed backend process and table stream path
  src/backend.rs         FFI entry point calling db3_c_main
installer/
  install.sh             POSIX shell installer
  install.fish           Fish installer
  install.ps1            PowerShell installer
```
