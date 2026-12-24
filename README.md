# db3-1 — Employee Database

`db3-1` is a terminal application for storing and managing employee records in `.mbin3` files. You can add, edit, search, delete, import, and export records, and optionally protect a database with a password. Each record contains a name, phone number, date of birth, gender, qualification, and job title; age is calculated from the date of birth.

`db3-1` opens a two-pane interface:

- **Records** (top) displays the table output.
- **Console** (bottom) runs the original C command-line interface. Type commands, password prompts, and confirmations here.

`--cli` starts the C command-line interface directly without the full-screen panes.

## Download

Download the prebuilt version for your operating system from the latest GitHub Release.

| Operating system | Download |
| --- | --- |
| **Windows 64-bit** | [db3-1-windows-x64.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-windows-x64.zip) |
| **Linux x86-64** | [db3-1-linux-x64.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-linux-x64.zip) |
| **Linux ARM64** | [db3-1-linux-arm64.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-linux-arm64.zip) |
| **macOS (Universal)** | [db3-1-macos-universal.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-macos-universal.zip) |

[View all releases and release notes](https://github.com/musabbinnaveed249-sys/db3_project/releases)

Requirements:

- **Windows:** Windows 10 or 11, 64-bit
- **Linux:** x86-64 or ARM64 with glibc 2.39 or newer
- **macOS:** 11.0 or newer (universal binary for Intel and Apple silicon)

## Install with a script

The scripts in `installer/` download the matching release asset and install `db3-1`. The examples below use the repository `musabbinnaveed249-sys/db3_project` on branch `main`.

### PowerShell (Windows, macOS, Linux)

```powershell
irm https://raw.githubusercontent.com/musabbinnaveed249-sys/db3_project/main/installer/install.ps1 | iex
```

### Bash / sh / zsh (macOS, Linux, Git Bash on Windows)

```sh
curl -fsSL https://raw.githubusercontent.com/musabbinnaveed249-sys/db3_project/main/installer/install.sh | sh
```

### Fish (macOS, Linux)

```fish
curl -fsSL https://raw.githubusercontent.com/musabbinnaveed249-sys/db3_project/main/installer/install.fish | fish
```

To inspect a script before running it, download it to a file first (`curl -fsSL <url> -o install.sh`, or `irm <url> -OutFile install.ps1`), review it, then execute it with the shell above. Local-clone use, source builds, and installer prerequisites are covered in [BUILDING.md](BUILDING.md).

Default install locations:

| Platform | Directory | PATH |
| --- | --- | --- |
| Windows (PowerShell, Git Bash) | `%LOCALAPPDATA%\Programs\db3-1` | `install.ps1` adds it to the user `PATH`; `install.sh`/`install.fish` print the line to add |
| macOS / Linux | `~/.local/bin` | Scripts print the line to add when needed |
| macOS / Linux with `--system` or root | `/usr/local/bin` | Uses `sudo` when needed |

`--version` selects a release tag, `--dir` selects an install directory, and `--help` lists options. PowerShell uses `-Version`, `-InstallDir`, `-System`, and `-Help`.

Release binaries are not code-signed; see [Platform security warnings](#platform-security-warnings) if Windows or macOS blocks the executable.

### Manual installation

#### Windows 64-bit

1. Download [db3-1-windows-x64.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-windows-x64.zip).
2. Before extracting, right-click the ZIP, open **Properties → General**, select **Unblock** if shown, then **Apply** and **OK**.
3. Right-click the ZIP and select **Extract All**. Do not run `db3-1.exe` from inside the ZIP.
4. Open the extracted folder and run `db3-1.exe`, or in PowerShell enter:

   ```powershell
   .\db3-1.exe employees
   ```

#### Linux x86-64 and ARM64

1. Download [db3-1-linux-x64.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-linux-x64.zip) or [db3-1-linux-arm64.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-linux-arm64.zip).
2. Extract the ZIP archive.
3. Open a terminal in the extracted folder and run:

   ```bash
   chmod +x db3-1
   ./db3-1 employees
   ```

#### macOS (Intel and Apple silicon)

The macOS download is an unsigned universal command-line executable for Intel and Apple silicon Macs.

1. Download [db3-1-macos-universal.zip](https://github.com/musabbinnaveed249-sys/db3_project/releases/latest/download/db3-1-macos-universal.zip).
2. Extract the ZIP archive.
3. Open Terminal in the extracted folder.
4. Remove the download quarantine attribute from this executable, make it executable, and launch it:

   ```bash
   xattr -d com.apple.quarantine ./db3-1
   chmod +x ./db3-1
   ./db3-1 employees
   ```

If `xattr` reports `No such xattr: com.apple.quarantine`, the attribute is already absent; continue with `chmod` and run `db3-1`.

## First launch and password protection

The database filename is optional. `db3-1 employees` opens `employees.mbin3`, creating it if it does not exist. If no filename is given, the Console asks which `.mbin3` file to open or create:

```text
Open/Create .mbin3 file:
```

If no password is supplied on the command line, the program asks whether the database is password-protected. Press Enter for **No**, or enter `Y` / `Yes` for **Yes**. If protected, enter the password when prompted.

A new password must contain at least 13 characters, including:

- One letter (`A–Z` or `a–z`).
- One digit (`0–9`).
- One printable special character (neither a letter nor a digit).

The interactive password prompt is safer. Passing `-pswrd` or `-password` on the command line can expose the password in shell history and process listings.

## Startup options

The database filename must come before the other options, which may be given in any order. The one exception is `--cli`, which must be the very first argument. If the filename is omitted, the `-lim` and `-pswrd` options can be supplied directly.

| Option | Purpose |
| --- | --- |
| `-lim <number>` | Number of records to load initially. Default `100`; accepted values `0`–`1000`. |
| `-pswrd <password>` | Supply the database password without the interactive password prompt. |
| `-password <password>` | Alias for `-pswrd`. |
| `--cli` | Run the command-line interface without the full-screen panes. Must be the first argument. |

Examples:

```text
db3-1 employees -lim 250
db3-1 -lim 50
db3-1 employees -pswrd "MyStrongPass#01" -lim 50
db3-1 --cli
db3-1 --cli employees -lim 50
```

## Using db3-1

Type commands in the Console pane; the Records pane displays the current table output and status line. When the console session ends, a dialog offers `O` to open another database or `Q`/`Esc` to exit; errors remain visible in the Console.

### Loaded record range

You can load and view up to **1,000 records at a time**. The initial range starts at record `0`; its size is controlled by `-lim` (default `100`). Filters search only the loaded range; use `update` to load another part of the database first. Ranges must fit the database record count.

```text
u -l 0 -u 100       # Load records 0 through 99
u -l 100 -u 200     # Load records 100 through 199
u -u default        # Set upper limit to default (100); lower limit unchanged
```

Upper limits are exclusive: `u -l 100 -u 200` loads records `100` through `199`. `u -u default` changes only the upper limit; `u -l default` resets only the lower limit to `0`; `u -l default -u default` resets both.

## TUI controls

Ordinary keys are sent to the Console pane, so the command-line interface works as in a terminal. The Records pane is active when `db3-1` starts; click a pane to make it active for keyboard scrolling.

| Input | Action |
| --- | --- |
| Ctrl+Up / Ctrl+Down / Ctrl+Left / Ctrl+Right | Scroll the active pane |
| Ctrl+PageUp / Ctrl+PageDown | Page-scroll the active pane |
| Ctrl+Q | Exit the full-screen interface immediately |
| Mouse | Click selects a pane; wheel scrolls; drag scrollbars to scroll; drag the divider to resize |

Save changes with `s` or `x` in the Console pane. `Ctrl+Q` closes the interface without asking the backend to save first.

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

The interactive form asks for name, phone number, age, date of birth, gender, qualification, and job title. Enter a blank value or `All` to clear a text, date, or gender filter. Enter `0` to clear the age filter.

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

An invalid value for a recognised option reports an error and resets the active filters. An unrecognised option is silently ignored if another option is valid.

### Change the loaded range — `u` / `update`

- `-l` sets the first record to load.
- `-u` sets the record immediately after the last one to load.
- The range can contain no more than 1,000 records.
- `default` (or `dflt`) restores the default value for that limit. The default range size is set by `-lim`, or `100` when `-lim` was not supplied.

Running `u` without options opens the interactive range prompts.

### Add records — `a` / `append`

Run `a` by itself to add records interactively. It first asks how many records to append (up to 10, or the remaining database capacity), then asks for each record's fields.

You can also add one record with a command:

```text
a -name "Sara Ahmed" -phone +923111234567 -qual Masters -job Engineer -dob "14 Mar 1998" -gender female
```

All six fields are required when using this form. The available options are `-name`, `-phone`, `-qual`, `-job`, `-dob`, and `-gender`.

A record is rejected if it duplicates an existing record. Duplicate detection compares all four text fields case-insensitively, along with date of birth and gender.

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
o 5 -phone +923001234567 -dob "12 May 1995"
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

This deletes records `10` through `19`.

Delete all records currently shown after filtering:

```text
del -displayed
```

The program asks you to confirm a deletion. The prompt accepts `Y` or `N`; pressing Enter also confirms the deletion. Deleting the displayed records also clears the active filters.

### Export records — `expt` / `export`

Export a range to CSV:

```text
export -csv employees.csv -l 0 -u 50
```

Export the records currently displayed after filtering:

```text
export -txt filtered-employees.txt -displayed
```

You can export one record with `-l <number>`, a range with `-l <start> -u <end>`, or the currently displayed results with `-displayed`.

Add `-max_width` to widen text-export columns and switch CSV exports to long headers (`PHONE NO.`, `DATE OF BIRTH`, `QUALIFICATION`, `JOB ROLE`), dates such as `"March 14, 1998"`, and gender values `Male`/`Female` instead of short headers, `14-03-1998`, and `f`/`m`:

```text
export -csv employees.csv -l 0 -u 50 -max_width
```

In the command form, the filename is used exactly as entered. Interactive `export` appends `.csv` or `.txt` automatically. The export is written to the current working directory; an existing file with the same name is overwritten.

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

`x` or `exit` saves the database and exits the console session. Closing the terminal, terminating the program, or interrupting it before saving can discard unsaved changes. Use `s` whenever you want to make sure your latest changes are written to the database file without exiting.

## Field rules and limits

| Field or limit | Rule |
| --- | --- |
| Name, phone number, qualification, job title | Each can contain up to 94 characters. |
| Gender | Enter `male`, `m`, `female`, or `f` (case-insensitive). |
| Date of birth | Must be a valid calendar date. Future dates are not accepted. |
| Age | Must be from 16 to 150, inclusive. |
| Maximum database size | 5,534,751 records. |
| Maximum loaded range | 1,000 records. |

Use a month name such as `25 Dec 2000`, or a day-first numeric date such as `25-12-2000`. Do not use `YYYY-MM-DD`: when the day is 12 or less, month and day are swapped, so `2001-02-03` is saved as 2 March. This applies to CSV imports too. If existing records or CSV files used `YYYY-MM-DD`, check any where the day is 12 or less.

When entering a command, separate arguments with spaces. Put double quotes around values containing spaces:

```text
f -name "Sara Ahmed"
a -name "Sara Ahmed" -phone 03001234567 -qual "Bachelor of Science" -job Engineer -dob "14 Mar 1998" -gender female
```

## Platform security warnings

Release executables are not code-signed.

### Windows

- **SmartScreen (“Windows protected your PC”):** Select **More info**, confirm the app is `db3-1.exe` from the official release, then choose **Run anyway** if offered and you trust the download. Some policies do not offer this option.
- **Downloaded-file warning:** Use the ZIP's **Properties → General → Unblock** before extracting.
- **Smart App Control:** Smart App Control blocks unsigned apps without a per-app exception. Do not disable it system-wide just to run this application; use an approved/signed build or contact your administrator.
- Do not disable Microsoft Defender Antivirus, create an antivirus exclusion, or restore a file that Defender identifies as malware. If Windows reports malware, an administrator restriction, or a message other than an unsigned-publisher warning, stop and check the exact detection or contact your administrator.

### macOS

The `xattr -d com.apple.quarantine ./db3-1` command removes the quarantine attribute from this executable only; it does not disable Gatekeeper for the Mac. A standalone terminal binary is not a `.app` bundle, so **System Settings → Privacy & Security → Open Anyway** may not list it. Only remove quarantine from a copy downloaded from the official release. If macOS reports malware, “will damage your computer,” or a damaged/corrupted file, do not bypass it; delete the file and download a fresh copy from the official release.

## Building from source

See [BUILDING.md](BUILDING.md) for the GitHub Actions workflow, how workflow artifacts become release assets, local builds, and the repository layout.
