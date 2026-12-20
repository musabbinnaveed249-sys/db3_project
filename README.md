# Employee Database (`db3`) — User Guide

`db3` is a console-based employee records database. Each database is stored in a single `.mbin3` file. The file is compressed (LZ77 + Huffman) and optionally encrypted with a password (AES-256). Records hold a name, phone number, date of birth, gender, qualification, and job role. Age is never stored — it is always calculated from the date of birth and today's local date.

---

## 1. Starting the Program

### Command line

```
db3 [<database-file>] [options]
```

On Windows the executable is `db3.exe`.

- **Database file**: the first argument, if it is not one of the options below. If omitted, the program prompts:
  `Open/Create .mbin3 file:`
- The `.mbin3` extension is added automatically if the name does not already end with `.mbin3`.
- A file that does not exist is created as a new, empty database.
- A file literally named `-lim`, `-pswrd`, or `-password` cannot be opened by name — those tokens are always parsed as options.

### Options (after the filename, in any order)

| Option | Description |
| --- | --- |
| `-lim <int>` | Number of records loaded/displayed initially. Default `100`. Allowed range: `0`–`1000`. |
| `-pswrd <password>` | Password for the database. Suppresses the protection question and password prompt. |
| `-password <password>` | Same as `-pswrd`. |

- Repeated options are accepted; the last value wins.
- The `-lim` value must be an integer in `0..1000`.
- The `-pswrd` / `-password` value must satisfy the password policy (see below).
- Any invalid/extra argument prints `Invalid command-line argument: "<whole command line>".` together with the usage hint, and the program exits.

Examples:

```
db3 employees.mbin3
db3 employees.mbin3 -lim 250
db3 employees.mbin3 -pswrd "MyStrongPass#01" -lim 50
db3 -lim 50
```

### Startup prompts (when the filename or password was not given on the command line)

1. If no filename was given: `Open/Create .mbin3 file:` — type a path/name (empty input re-prompts).
2. If no password option was given:
   - `Is the database password-protected? (default: "No") [Y/N]:`
     Accepted: empty (No), `Y`, `Yes`, `N`, `No` (case-insensitive).
   - If protected: `Enter password for "<filename>":` — input is masked with `*`; backspace and left/right arrows work.
3. If the file is new, the database is created empty and saved immediately (protected if a password was supplied).
4. If the password is wrong, the database is not password-protected while you supplied one, or the file/records are corrupted, the load fails with an error and the program exits.
5. Only one running instance may open a database at a time. A second instance prints:
   `File: '<file>' already open in separate instance.` and exits.

### Password policy

A password must contain:

- at least **13 characters**,
- at least **one letter** (`A-Z` / `a-z`),
- at least **one digit** (`0-9`),
- at least **one special character** (any printable non-alphanumeric ASCII character).

Invalid passwords are rejected with the reason(s) printed.

---

## 2. Main Screen

After loading, the screen shows:

- `filter tags: (name, phone, [DD/MM/YYYY], age, gender, qualification, job role)` — the currently active filters. Unset filters show `All`; unset date parts show `DD`, `MM`, `YYYY`.
- The record table with 8 columns:

  `#` | `NAME` | `PHONE NO.` | `DATE OF BIRTH` | `AGE` | `GENDER` | `QUALIFICATION` | `JOB TITLE`

  - `#` is the **0-based record index** in the database file.
  - `DATE OF BIRTH` is displayed as `Month D, YYYY` (for example `September 30, 2002`).
  - `AGE` is calculated from today's date.
- A status line:
  `[ Displaying N results | lower - upper | from M entries | file: "<file>" ]`
  or `[ No results found | lower - upper | from M entries | file: "<file>" ]`
- The available commands:
  `u / update, x / exit, f / filter, o / overwrite, a / append, del / delete, expt / export, s / save`

Records are loaded in a window of at most **1000 records** (the *loaded window*). Display and filters work on that window unless stated otherwise.

---

## 3. Input Rules

### Fields

- `NAME`, `PHONE NO.`, `QUALIFICATION`, `JOB TITLE` can each be up to **94 characters**.
- `GENDER` accepts (case-insensitive): `male`, `m`, `female`, `f`. It is displayed as `Male` / `Female`.
- `DATE OF BIRTH` must be a real calendar date and the resulting age must be between **16 and 150** inclusive for every stored record (append, overwrite, CSV import). Future dates are rejected.
- Filters are the exception: filters accept partial/wildcard dates (see Filtering).

### Accepted date formats

Dates can be entered using any of:

- `DD-MM-YYYY` or `DD/MM/YYYY`
- `MM-DD-YYYY` or `MM/DD/YYYY`
- `YYYY-DD-MM` or `YYYY/DD/MM`
- `YYYY-MM-DD` or `YYYY/MM/DD`
- Day-monthname-year with spaces: `25 Dec 2000`, `25 December 2000`, `25 Dec, 2000`
- Monthname-day-year with spaces: `Dec 25, 2000`, `December 25, 2000`

Month names are case-insensitive. Both abbreviated and full names are accepted (use `Feb` for February or the spelling `febuary`; the full word `february` is not recognised). Ambiguous numeric dates are interpreted by trying the listed orders in sequence — day-first first. Invalid dates (such as 31 February) are rejected.

### Date wildcards (filters only)

In filter date inputs, a zero component is a wildcard meaning "any":

- `0/11/2000` — any day in November 2000
- `25/12/0` — 25 December, any year
- `0/0/0` — same as no date filter

Full dates supplied to filters must still be real calendar dates no later than today. Append/overwrite/CSV import require a complete, real date (`day`, `month`, `year` all non-zero).

### Command syntax

- Commands and option names are case-sensitive and lowercase.
- Arguments are separated by spaces. Put double quotes around a value containing spaces, e.g. `f -dob "25 Dec 2000"` or `a -name "Ali Khan" ...`.
- Empty lines just re-prompt.
- Unrecognised commands are ignored and the prompt is shown again.
- Empty or `All` values clear/unset a field in filters and in overwrite/append option values (except where a field is mandatory for append).

---

## 4. Commands

Every command has a short and a long form:

`f`/`filter`, `u`/`update`, `o`/`overwrite`, `a`/`append`, `del`/`delete`, `expt`/`export`, `s`/`save`, `x`/`exit`.

### 4.1 Filter — `f` / `filter`

Filters narrow the displayed results. They do **not** delete or reorder records.

#### Interactive form: `filter`

Prompts one by one for:

1. `Filter by name:` — blank or `All` clears; otherwise a case-insensitive prefix.
2. `Filter by phone no:` — blank or `All` clears; case-insensitive prefix.
3. `Filter by age (use '0' in place of 'All'):` — `0`–`150`; `0` means All.
4. `Filter by date of birth:` — blank or `All` clears; accepts full or partial (wildcard zero) dates.
5. `Filter by gender (use 'male / m', 'female / f' or 'All'):` — blank or `All` clears.
6. `Filter by qualification:` — blank or `All` clears; case-insensitive prefix.
7. `Filter by job role:` — blank or `All` clears; case-insensitive prefix.

Every interactive filter session asks all seven fields; re-enter the value you want to keep (blank/`All`/age `0` clears it).

#### Option form: `filter -flag value ...`

Any combination of up to 7 pairs, in any order:

| Flag | Meaning |
| --- | --- |
| `-name <text>` | Name starts with text (case-insensitive) |
| `-phone <text>` | Phone starts with text (case-insensitive) |
| `-qual <text>` | Qualification starts with text (case-insensitive) |
| `-job <text>` | Job role starts with text (case-insensitive) |
| `-dob <date>` | Date of birth match; zero parts act as wildcards |
| `-gender <male\|female\|m\|f>` | Gender matches |
| `-age <0-150>` | Computed age matches; `0` clears the age filter |

- `All` (or an empty quoted value for text fields) clears that filter.
- The same flag cannot be repeated in one command.
- More than 7 argument pairs produces an error.
- If any argument/value is invalid, an error is printed and **all** existing filters are reset (with a warning message).

Matching rules:

- Text fields: case-insensitive **starts-with** match (prefix), not substring.
- `Agency`, `DOB`, `gender`: exact match; zero date components and age `0` match anything.

### 4.2 Update limits / loaded window — `u` / `update`

Controls which slice of records is loaded and displayed.

| Form | Effect |
| --- | --- |
| `u -l <n>` | Set lower limit to `<n>` (requires `n <= current upper` and window size `<= 1000`). |
| `u -u <n>` | Set upper limit to `<n>` (requires `n >= current lower`, `n <= record count`, window size `<= 1000`). |
| `u -l <n> -u <m>` or `u -u <m> -l <n>` | Set both limits. Requires `0 <= n <= m <= record count` and `m - n <= 1000`. |
| `u -l default` (or `dflt`) | Lower limit becomes `0`. |
| `u -u default` (or `dflt`) | Upper limit becomes `min(default limit, record count)`. |
| `u -l default -u <m>` | Lower = `0`, upper = `<m>` (must be `<= 1000` and `<= count`). |
| `u -u default -l <n>` | Lower = `<n>`, upper = `min(<n> + default limit, count)`. |
| `u -l default -u default` | Full default window from `0`. |
| `u` alone | Interactive: asks `Keep current limits (lower, upper)? [Y/N]` (Enter/Yes keeps them). On No, prompts for a new lower limit in range `(max(0, upper-1000), upper)` then a new upper limit in range `(lower, min(lower+1000, count))`. |

- The default limit is the value from `-lim` (default `100`).
- A window larger than **1000** records is rejected: `Cannot load more than 1000 records at once.`
- Changing limits reloads the displayed records and redraws the screen. It does not change stored data.

### 4.3 Overwrite / edit a record — `o` / `overwrite`

| Form | Effect |
| --- | --- |
| `o <record #>` / `overwrite <record #>` | Interactive edit of that record (0-based index). |
| `o <record #> -flag value ...` | Non-interactive edit with any of `-name`, `-phone`, `-qual`, `-job`, `-dob`, `-gender`. |

Interactive mode prompts each field showing the current value:

```
Modify name [Record #N: current] (or Press Enter to skip):
Modify phone no. [Record #N: current] ...
Modify date of birth [Record #N: Month D, YYYY] ...
Modify gender [Record #N: Male/Female] ...
Modify qualification [Record #N: current] ...
Modify job role [Record #N: current] ...
```

- Pressing Enter skips a field (blank keeps the existing value).
- `All` also skips text fields; for gender `All` skips.
- Date of birth must be a complete real date giving age 16–150.
- Entering values that are identical to the current record is accepted as a no-op.

Option form rules:

- Up to 6 option pairs; `-age` is not accepted for overwrite.
- `-dob`/`-gender`/text value `All` or empty leaves that field unchanged.
- Max field length 94 characters.
- The resulting record must not become identical (case-insensitive fields, same DOB and gender) to a different existing record; if it would, the edit is rejected.
- Record index must be between `0` and record count − 1.

### 4.4 Append records — `a` / `append`

#### Interactive form: `a`

1. Asks `Enter the number of records you wish to append (limit: L, 0 to exit):` where `L = min(10, remaining capacity)`. `0` exits.
2. For each record prompts (in order): name, phone no., date of birth (real date, age 16–150), gender, qualification, job role.
   - Name, phone, qualification, job role must be non-empty, not `All`, and at most 94 characters.
   - Gender: `male`, `m`, `female`, `f` (case-insensitive).
   - Duplicate of an existing record is rejected (`Cannot append - request matches existing record`).
   - Failed appends are retried up to 3 attempts per record.

#### Option form: `a` / `append` with flags

```
append -name <v> -phone <v> -qual <v> -job <v> -dob <date> -gender <g>
```

- All six fields are required (`-age` is not accepted).
- Max 6 option pairs (13 tokens including the command).
- Values `All` count as missing.
- Field length limit 94 characters; DOB real date with age 16–150; gender `male`/`m`/`female`/`f`.
- Missing fields are listed in an error message.
- The resulting record must not duplicate an existing record (comparison ignores letter case, includes DOB and gender).

#### CSV import

```
a -csv <file.csv>
append -csv <file.csv>
append -csv <file.csv> -match_ignore
append -csv <file.csv> -silently_continue
append -csv <file.csv> -match_ignore -silently_continue
append -csv <file.csv> -silently_continue -match_ignore
```

CSV file rules:

- First row is a header. Recognised column names (case-insensitive, any order):

  | Field | Accepted header text |
  | --- | --- |
  | Name | `name` |
  | Phone | `phone` or `phone no.` |
  | Date of birth | `dob` or `date of birth` |
  | Gender | `gender` |
  | Qualification | `qual` or `qualification` |
  | Job role | `job` or `job role` |

- All six fields must have a header; missing headers are reported. A header appearing twice for the same field is an error.
- Other/extra columns (for example `#`, `age`) are ignored.
- Fields are comma-separated; values containing commas, quotes or newlines should be double-quoted, with embedded quotes doubled (`""`). Both LF and CRLF line endings are handled.
- Completely empty trailing rows (for example a footer line of commas) are ignored.
- Each data row is validated like an append: text fields ≤ 94 chars, DOB a complete real date with age 16–150, gender valid.
- Rows identical to another row in the same import are rejected.
- Rows identical to an existing database record are rejected, unless `-match_ignore` is given.
- Import is processed in batches (1024 rows). If a batch fails, batches appended earlier in the same import are rolled back (in the working copy).
- `-match_ignore`: rows matching an existing record are skipped instead of aborting; a warning `Warning! Match Ignored: CSV #n matches DB #m.` is printed for each skipped row.
- `-silently_continue`: suppresses the `Match Ignored` warnings when used with `-match_ignore`. Without `-match_ignore`, processing stops at the first matching row.
- Header-only/empty CSV files are rejected (`The CSV file is empty, data cannot be appended.`).
- Available capacity is checked: `CSV contains too many records. Available space: N.`

After any successful append (single or CSV batch), the view moves to the end of the file, showing up to the default-limit window ending at the new last record.

### 4.5 Delete records — `del` / `delete`

| Form | Effect |
| --- | --- |
| `del -l <index>` | Delete one record (0-based index, `< record count`). |
| `del -l <lower> -u <upper>` | Delete the half-open range `[lower, upper)`. Requires `0 <= lower < upper <= count`. `upper == lower` prints a warning and does nothing. |
| `del -displayed` | Delete all currently displayed (filtered) records. Fails if nothing is displayed. |
| `del` (interactive) | Prompts number of records to delete, then each record index in ascending order, shows the list, and asks for confirmation. Limit per run: `min(10, count)`. |

Confirmations:

- Single/range/displayed delete ask `Are You Sure ...? [Y/N]` (accepts `y`/`yes`/`n`/`no`, case-insensitive, or Enter; **Enter/blank is treated as Yes**).
- Interactive delete asks for confirmation twice: once before listing indices, and again with `Do you wish to continue? [Y/N]` while showing the records to delete.
- On successful `del -displayed`, all filters are cleared.
- Deleting adjusts the current display window and reloads the table.
- Deletion is permanent in the working copy; saving (`s` or `x`) is still required to update the `.mbin3` file.

### 4.6 Export — `expt` / `export`

#### Command form

```
export (-csv | -txt) <filename> (-l <n> | -l <lower> -u <upper> | -displayed) [-max_width]
```

- Minimum 4 tokens; maximum 8.
- `-csv` or `-txt` selects the format.
- `<filename>` is used **exactly as given** (no extension is added automatically).
- Selection:
  - `-l <n>` — one record, index `n` (`0 <= n < count`).
  - `-l <lower> -u <upper>` — half-open range `[lower, upper)`, `0 <= lower < upper <= count`.
  - `-displayed` — the currently displayed (filtered) records; requires displayed results > 0.
- Optional trailing `-max_width` widens the text/CSV columns (text fields to the 94-character max, DOB to 18 characters) and switches CSV DOB/gender formatting to long form.
- Records are read from the displayed window when available, otherwise directly from the database.
- Export writes to `<filename>` relative to the current working directory. An existing file with that name is overwritten. If export fails the destination file is removed.
- Success message: `Exported records to '<filename>' in current working directory.`

#### Output formats

**TXT** — bordered 8-column table:

```
| # | NAME | PHONE NO. | DATE OF BIRTH | AGE | GENDER | QUALIFICATION | JOB TITLE |
```

with the same header/rows/separator layout as the console display, plus a final summary line:

```
[ Exported N results | <first index> - <last index + 1> | from <count> entries | from file: "<file>" ]
```

**CSV** — header:

- Normal: `#,NAME,PHONE,DOB,AGE,GENDER,QUAL,JOB`
- With `-max_width`: `#,NAME,PHONE NO.,DATE OF BIRTH,AGE,GENDER,QUALIFICATION,JOB ROLE`

Row values:

- DOB normal: `DD-MM-YYYY`; max-width: `"Month D, YYYY"` (quoted, capitalised month, e.g. `"September 30, 2002"`).
- Age: computed from today's date.
- Gender normal: `m` / `f`; max-width: `Male` / `Female`.
- Text fields are quoted when they contain a comma, quote, CR or LF, with `""` escaping.
- The file ends with a footer line `,,,,,,,`.
- Exported CSV files can be imported again with `append -csv` (the `#` and `AGE` columns are ignored).

#### Interactive form: `expt` / `export`

1. `Enter the number of records you wish to export (limit: min(10, count), 0 to exit):`
2. Prompts each record index in ascending order with range validation; prints the list of selected records.
3. `Export as plain text or CSV?` — accepted answers (case-insensitive):
   - `csv` or `comma seperated values`
   - `txt`, `text` or `plain text`
   - `csv | max_width`
   - `txt | max_width`
   - Blank/Enter cancels the export.
4. `Enter filename (.csv will be added automatically)` — enter the name **without extension**; `.csv` or `.txt` is appended automatically (typing an extension yourself produces a doubled extension such as `name.csv.csv`).

### 4.7 Save — `s` / `save`

Saving compresses the database into the `.mbin3` file, encrypting it when password protection is enabled. Saving does not exit the program.

| Form | Effect |
| --- | --- |
| `s` / `save` | Prompts `Save with existing password? [Y/N]` (if unprotected: `Save without password-protection? [Y/N]`). Enter/Yes keeps the current password state. No (`N`/`no`) prompts `Enter password for "<file>":` for a **new password** (must pass password policy). Then saves. |
| `s -pswrd <new-password>` / `save -password <new-password>` | Changes the password to the given one (must pass the password policy), then saves. |
| `s -decrypted` / `s -decrypt` / `s -dcrpt` (also with `save`) | Removes password protection and saves the database unencrypted. |

- Upper/lower limit and other commands are unaffected.
- If saving fails, an error is printed; the session stays open and you can try again.
- Any other arguments produce: `Invalid Arguments. Try using: { "save -pswrd [password]" or "save -decrypted" }`.
- The `.mbin3` replacement is done through temporary files; if replacement fails, an error message reports whether a backup copy was kept and where.

### 4.8 Exit — `x` / `exit`

- `x` or `exit` saves the database (using the current password state) and then exits.
- If the save fails, an error is printed and the program exits with a failure status.
- `x` / `exit` with extra arguments is not executed; the prompt is shown again.

---

## 5. Saving, Unsaved Changes, and Exiting Safely

- All edits (append, overwrite, delete, CSV import, password changes) are made to a **working copy** held by the running program.
- The `.mbin3` file on disk is only updated by:
  - `s` / `save` (saves and stays in the program), or
  - `x` / `exit` (saves and exits).
- **Exiting without saving loses unsaved changes:**
  - `Ctrl+C` at any prompt/input,
  - `Ctrl+Z` (Windows, followed by Enter) / end-of-input (EOF),
  - `Ctrl+D` (POSIX/Linux/macOS),
  - closing the terminal window or terminating the process.
  These print `Program Exited.` (or simply terminate) and **do not save** the database. Only the last explicitly saved state of the `.mbin3` file remains.
- A temporary hidden lock file exists while the database is open and is removed on exit; a database can be opened by only one instance at a time.

---

## 6. Limits and Constraints

| Limit | Value / behaviour |
| --- | --- |
| Maximum records per database | 5,534,751 |
| Maximum loaded/displayed window | 1,000 records (`-lim` range `0`–`1000`; window size `upper - lower <= 1000`) |
| Default initial display limit | 100 records |
| Maximum length of name, phone, qualification, job role | 94 characters each |
| Valid age range for stored records | 16–150 inclusive (computed from DOB and today's local date) |
| Existing record uniqueness | A record is a duplicate of another when all four text fields match case-insensitively and DOB and gender are equal |
| File lock | Exclusive; second instance on the same database is rejected |
| Empty file | An empty database can still be opened; delete/export/overwrite refuse with a "File has no records" message |

Notes:

- Column widths in the displayed table are calculated from all records in the currently loaded window, not from the filtered results; applying a filter only hides non-matching rows and does not shrink the columns or renumber records.
- Filtered results are computed only over the currently loaded window. Move the window with `update` to search other parts of the database.
- Records with invalid stored dates of birth (including databases created by older program versions that stored an integer age instead of a date of birth) fail validation on load (`record N is corrupted`). Such databases must be regenerated by importing a CSV that contains a `dob` / `date of birth` column.

---

## 7. Quick Command Reference

| Command | Short | Purpose |
| --- | --- | --- |
| `filter [flags]` | `f` | Set filters (or interactive prompts) |
| `update [limits]` | `u` | Change loaded window / navigate records |
| `overwrite <#>` | `o` | Edit a record interactively or by flags |
| `append ...` | `a` | Add a record interactively, by flags, or import CSV |
| `delete ...` | `del` | Delete one, a range, or all displayed records |
| `export ...` | `expt` | Export CSV/TXT, optionally max-width |
| `save ...` | `s` | Save; change/remove password |
| `exit` | `x` | Save and exit |

### Command examples

```
f -name "Ali" -gender male
f -dob 25/12/0
f -dob "0/11/2000" -age 24
u -l 0 -u 250
u -u default
o 5 -phone +923001234567 -dob 12/05/1995
o 5
a -name "Sara Ahmed" -phone +923111234567 -qual Masters -job Engineer -dob 14-03-1998 -gender female
a
a -csv employees_new.csv
append -csv employees_new.csv -match_ignore
del -l 12
del -l 10 -u 20
del -displayed
expt -csv out.csv -l 0 -u 50
expt -txt report.txt -displayed -max_width
expt
s -pswrd "AnotherStrong#99"
s -decrypted
x
```
