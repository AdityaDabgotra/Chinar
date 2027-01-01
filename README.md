<div align="center">

<img src="web/leaf.svg" width="140" height="140" alt="Chinar leaf with code brackets">

# Chinar

**A statically typed programming language with Hinglish keywords.**

[![Native checks](https://github.com/AdityaDabgotra/Chinar/actions/workflows/check.yml/badge.svg?branch=main)](https://github.com/AdityaDabgotra/Chinar/actions/workflows/check.yml)

[**Download Chinar**](https://github.com/AdityaDabgotra/Chinar/releases/latest) · [VS Code](#vs-code) · [Install](#installation) · [First program](#your-first-program) · [Syntax guide](#syntax-guide) · [Playground](#browser-playground) · [Troubleshooting](#troubleshooting)

</div>

**New in 0.2.0** · [Typed arrays](#arrays) · [String functions](#working-with-text) · [For loops](#loops) · [Interactive input](#user-input)

Save your code in a **`.chn`** file. Chinar checks the types, compiles the program to bytecode and runs it on a virtual machine written in C. The browser playground and VS Code extension run the same engine through WebAssembly.

```text
maan lafz naam = "Chinar"
bol("Namaste,", naam)
// Namaste, Chinar
```

| I want to… | Start here | What I need |
| --- | --- | --- |
| Write and run `.chn` files in VS Code | [VS Code extension](#vs-code) | Desktop VS Code 1.96 or newer |
| Run `.chn` files in a terminal | [Windows](#windows) · [macOS](#macos) · [Linux](#linux) | A [prebuilt package](#installation) |
| Edit and run code in my browser | [Local playground](#browser-playground) | Node.js and WASI SDK 35 |
| Learn the language | [Syntax guide](#syntax-guide) · [Example programs](#example-programs) | A text editor or the playground |
| Work on the compiler | [Build and test](#build-and-test) | Node.js and GCC or Clang |

## VS Code

[**Download Chinar for VS Code · 0.2.0 (.vsix)**](https://github.com/AdityaDabgotra/Chinar/releases/download/v0.2.0/chinar-0.2.0.vsix) · [Release notes and checksum](https://github.com/AdityaDabgotra/Chinar/releases/tag/v0.2.0)

The extension includes the Chinar compiler and bytecode VM. You can run programs offline inside desktop VS Code on Windows, macOS or Linux. The [CLI installer](#installation) is optional if you also want the `chinar` terminal command.

1. Download the **VSIX** above. Open VS Code and select the **Extensions** view.
2. Open the **…** menu, choose **Install from VSIX…**, and select `chinar-0.2.0.vsix`. Reload if prompted.
3. Create `hello.chn`. Type `chai` and choose **First Chinar program** from suggestions. Use **Tab** to move between fields.
4. Click **▶ Run Chinar File** in the editor title bar. Open **View → Output** and choose **Chinar** to see `Chai tayyar! 3 cups`.

You can also run **Chinar: Run Chinar File** from the Command Palette or press **Ctrl+Alt+R** on Windows and Linux, **Cmd+Option+R** on macOS. Run uses the current editor text, including unsaved changes.

| Feature | Try it |
| --- | --- |
| Syntax highlighting | Open any `.chn` file. If it shows **Plain Text**, choose **Chinar** in the language picker. |
| Autocomplete and hover | Type part of a keyword, local variable, parameter or function name. Trigger suggestions with **Ctrl+Space**. Hover for a type or definition. |
| Live diagnostics | Try `maan ginti cups = na`. The first compiler error appears in **Problems**. Change `na` to `3` to clear it. Runtime errors appear when you click Run. |
| Snippets | Try `chai`, `pucho`, `jodo`, `dabba`, `bol`, `maan`, `agar`, `agarwarna`, `jabtak`, `chakkar`, `ghoomo`, `gin`, `jugaad`, `khaali` or `wapas`. Use **Snippets: Insert Snippet** for the full list. |

<details>
<summary><strong>Install from a terminal, update or remove</strong></summary>

With the VS Code command on your PATH, run this from the download folder.

```sh
code --install-extension ./chinar-0.2.0.vsix
```

For updates, install a newer VSIX from [GitHub Releases](https://github.com/AdityaDabgotra/Chinar/releases). To remove the extension, find **Chinar** in Extensions and select **Uninstall**. Your programs and native CLI installation stay in place.

</details>

## Installation

[**Download Chinar v0.2.0 from GitHub Releases**](https://github.com/AdityaDabgotra/Chinar/releases/tag/v0.2.0)

The downloads below contain the ready-to-run Chinar command and example programs. You don't need GCC, Git, Node.js or a source checkout to run `.chn` files. If you're browsing the release page, choose a package under **Assets**. The two **Source code** archives are for developers.

| Platform | Installer | Portable download |
| --- | --- | --- |
| Windows x64 | [Windows Installer · MSI](https://github.com/AdityaDabgotra/Chinar/releases/download/v0.2.0/chinar-0.2.0-windows-x64.msi) | [ZIP](https://github.com/AdityaDabgotra/Chinar/releases/download/v0.2.0/chinar-0.2.0-windows-x64.zip) |
| macOS 12+ · Apple silicon and Intel | [Universal · PKG](https://github.com/AdityaDabgotra/Chinar/releases/download/v0.2.0/chinar-0.2.0-macos-universal.pkg) | [TAR.GZ](https://github.com/AdityaDabgotra/Chinar/releases/download/v0.2.0/chinar-0.2.0-macos-universal.tar.gz) |
| Linux x64 · `x86_64` | [Debian / Ubuntu · DEB](https://github.com/AdityaDabgotra/Chinar/releases/download/v0.2.0/chinar-0.2.0-linux-x64.deb) | [TAR.GZ](https://github.com/AdityaDabgotra/Chinar/releases/download/v0.2.0/chinar-0.2.0-linux-x64.tar.gz) |
| Linux ARM64 · `aarch64` | [Debian / Ubuntu · DEB](https://github.com/AdityaDabgotra/Chinar/releases/download/v0.2.0/chinar-0.2.0-linux-arm64.deb) | [TAR.GZ](https://github.com/AdityaDabgotra/Chinar/releases/download/v0.2.0/chinar-0.2.0-linux-arm64.tar.gz) |

> [!NOTE]
> The Windows and macOS installers have no publisher signature. The macOS package is also unnotarized. Your operating system may warn or block installation. Check the download against [SHA256SUMS](https://github.com/AdityaDabgotra/Chinar/releases/download/v0.2.0/SHA256SUMS) and follow your device's software policies.

### Windows

1. Download the **MSI** and double-click it. Follow the wizard to install Chinar for your account.
2. Open a **new PowerShell** window. The installer adds `%LOCALAPPDATA%\Chinar` to your user `PATH`.
3. Check the version and run the included chai example.

```powershell
chinar --version
chinar "$env:LOCALAPPDATA\Chinar\examples\chai.chn"
```

**Portable option** — Extract the ZIP first. Open PowerShell in the extracted folder and run `.\chinar.exe examples\chai.chn`. The ZIP leaves your `PATH` unchanged.

### macOS

Download the **universal PKG**. Open it and follow Installer's prompts. The package places the command in `/usr/local/bin`. Open a new Terminal window and run the following.

```sh
chinar --version
chinar /usr/local/share/chinar/examples/chai.chn
```

If your shell cannot find Chinar, try `/usr/local/bin/chinar --version`. For a copy in your own directory, choose the universal TAR.GZ and follow the [portable instructions](#portable-archives).

### Linux

Run `uname -m` to identify your CPU. Choose **x64** for `x86_64` or **ARM64** for `aarch64`. On Debian or Ubuntu, download the matching **DEB** and open a terminal in the download folder.

| Your system | Command |
| --- | --- |
| x64 | `sudo apt install ./chinar-0.2.0-linux-x64.deb` |
| ARM64 | `sudo apt install ./chinar-0.2.0-linux-arm64.deb` |

Then try the installed command.

```bash
chinar --version
chinar /usr/share/chinar/examples/chai.chn
```

For other Linux distributions, use the matching portable TAR.GZ. The Linux executable is statically linked.

### Portable archives

On Linux or macOS, download the matching **TAR.GZ**. Open a terminal in the download folder. Replace the example filename with the file you downloaded.

```sh
mkdir -p chinar-portable
tar -xzf chinar-0.2.0-linux-x64.tar.gz -C chinar-portable
cd chinar-portable
./chinar --version
./chinar examples/chai.chn
```

To make the command available outside this directory, copy it to your personal binary folder.

```sh
mkdir -p "$HOME/.local/bin"
install -m 755 chinar "$HOME/.local/bin/chinar"
export PATH="$HOME/.local/bin:$PATH"
```

Add the `export PATH` line to `~/.zshrc` for Zsh or `~/.bashrc` for Bash to keep it in future terminals.

### Check your installation

`chinar --version` should print **`Chinar 0.2.0`**. The included [chai example](examples/chai.chn) should print the following bill.

```text
Chai tayyar!
Cups: 3
Total: 45 rupees
```

Try `chinar --help` for command options. Use `chinar --stats hello.chn` to see bytecode size, steps and peak stack usage after a successful run.

<details>
<summary><strong>Check the SHA-256 of a download</strong></summary>

Open [SHA256SUMS](https://github.com/AdityaDabgotra/Chinar/releases/download/v0.2.0/SHA256SUMS). Run the command for your system in the download folder, substituting the exact filename. Compare the full hash with the entry for that file. If it differs, discard the download.

| System | Command |
| --- | --- |
| Windows PowerShell | `Get-FileHash .\chinar-0.2.0-windows-x64.msi -Algorithm SHA256` |
| macOS | `shasum -a 256 chinar-0.2.0-macos-universal.pkg` |
| Linux | `sha256sum chinar-0.2.0-linux-x64.deb` |

</details>

<details>
<summary><strong>Update or uninstall Chinar</strong></summary>

Keep your own `.chn` files outside the installation folder. To update, install the matching package from the [latest release](https://github.com/AdityaDabgotra/Chinar/releases/latest) or replace your portable copy. Reopen your terminal and check `chinar --version`.

| Installation | Removal |
| --- | --- |
| Windows MSI | Open **Settings → Apps → Installed apps → Chinar → Uninstall**. |
| Debian / Ubuntu | Run `sudo apt remove chinar`. |
| macOS PKG | Review `pkgutil --files io.github.adityadabgotra.chinar`. Remove the installed `/usr/local/bin/chinar` and the bundled examples in `/usr/local/share/chinar/examples`. Run `sudo pkgutil --forget io.github.adityadabgotra.chinar` to remove the receipt. |
| Portable | Remove the extracted copy and any `~/.local/bin/chinar` copy you installed. |

</details>

## Your first program

Create a plain text file named **`hello.chn`** in any folder where you keep your programs. Save it as UTF-8 without a byte order mark. On Windows, check that the filename does not end in `.chn.txt`.

```text
jugaad ginti bill(ginti cups, ginti price) {
    wapas cups * price
}

maan lafz naam = "Aditya"
maan ginti total = bill(3, 15)

bol("Namaste,", naam)
bol("Chai ka bill:", total, "rupees")
```

In [VS Code](#vs-code), click **▶ Run Chinar File**. For the CLI, open a terminal in the folder containing your file and run the installed command.

```sh
chinar hello.chn
```

If you chose a portable archive, use the path to the executable instead of the bare command. For example, run `.\chinar.exe hello.chn` in the extracted Windows folder.

```text
Namaste, Aditya
Chai ka bill: 45 rupees
```

Change `bill(3, 15)` to `bill(4, 15)`, save and run again. The bill should be **60 rupees**.

## Syntax guide

[Types](#types-and-variables) · [Arrays](#arrays) · [Strings](#strings-and-output) · [Input](#user-input) · [Operators](#operators) · [Decisions](#decisions) · [Loops](#loops) · [Functions](#functions) · [Scope](#scope) · [Keywords](#keyword-cheat-sheet)

Each code block in this guide can run on its own. Comments beginning with `//` show the expected results.

### Files and statements

- Execution starts with the first top-level statement. There is no required `main` function.
- Names are case-sensitive. Use ASCII letters, digits and underscores. The first character must be a letter or underscore. `chai_2` is valid. `2chai` is invalid.
- Use `//` for a comment through the end of a line.
- A newline normally ends a complete statement. A closing `}` or the end of the file also works. To put two simple statements on one line, separate them with `;`.
- Use braces for function bodies, conditions and loops. Indentation is for the reader.

### Types and variables

Declare a variable with `maan`, its type, a name, `=` and an initial value. Reassign it by name. The type stays fixed.

| Type | Meaning | Example value |
| --- | --- | --- |
| `ginti` | Signed 32-bit integer, −2,147,483,648 to 2,147,483,647 | `42` |
| `dashamlav` | 64-bit floating-point number | `12.5` |
| `pakka` | Boolean | `haan` or `na` |
| `lafz` | Immutable text in double quotes | `"Masala chai"` |
| `khaali` | Function return type for no value | `jugaad khaali greet()` |

```text
maan ginti cups = 2
maan dashamlav price = 12.5
maan pakka ready = haan
maan lafz drink = "Chai"

cups = cups + 1
bol(drink, cups, price, ready)  // Chai 3 12.5 haan
```

Write decimal literals with digits on both sides of the point, such as `0.5` and `2.0`. Numeric literals use base 10. Chinar has no implicit numeric conversions. For example, use `2.0 * 12.5` when both operands should be `dashamlav`.

### Arrays

A `dabba` is a growable, one-dimensional array. Choose one element type from `ginti`, `dashamlav`, `pakka` and `lafz`. Indexes start at zero.

```text
maan dabba ginti marks = [90, 80]
marks[1] = 95
daalo(marks, 100)
bol(marks, lambai(marks))  // [90, 95, 100] 3
bol(nikaalo(marks))         // 100
bol(marks[0])               // 90
```

`daalo` appends one value. `nikaalo` removes and returns the last value. Removing from an empty array or indexing outside `0` through `lambai(marks) - 1` stops with a line and column. An empty literal needs a target type, as in `maan dabba lafz names = []`.

Assignment and function calls share the same array. Changes to elements are visible through every reference. Use `dabba ginti` in parameter and return types too. Compare individual elements instead of whole arrays.

### Strings and output

`bol(...)` prints its arguments with one space between them, then adds a newline. `bol()` prints a blank line. You can print several types together. Use commas to combine text and numbers in output.

```text
maan lafz order = "Adrak wali chai"
bol("Order:", order)       // Order: Adrak wali chai
bol("He said \"haan\"")    // He said "haan"
bol("Chai\nBiscuit")       // Two lines
```

| Escape | Meaning | Escape | Meaning |
| --- | --- | --- | --- |
| `\n` | Newline | `\t` | Tab |
| `\"` | Double quote | `\\` | Backslash |
| `\r` | Carriage return | | |

A string literal must stay on one source line. Use `\n` for a line break inside the value. You can assign a different string to a `lafz` variable. String indexing, interpolation and `+` concatenation are unavailable.

#### Working with text

String functions return a new value and leave the original text unchanged. Positions count Unicode code points from zero. Combining marks count separately. Each string can hold up to 64 KiB of UTF-8 text.

| Call | Result | Rule |
| --- | --- | --- |
| `jodo("Chi", "nar")` | `"Chinar"` | Join two strings without a separator |
| `lambai("A🌿")` | `2` | Count code points |
| `kaato("Chinar", 0, 3)` | `"Chi"` | Include the start, exclude the end |
| `dhundo("Chinar", "nar")` | `3` | First match, or `-1` if absent |
| `badlo("ha ha", "ha", "he")` | `"he he"` | Replace every non-overlapping match |
| `chillao("Chai!")` | `"CHAI!"` | Uppercase ASCII letters |
| `fusfusao("CHAI!")` | `"chai!"` | Lowercase ASCII letters |
| `saaf("  hi  ")` | `"hi"` | Trim ASCII whitespace at both ends |

`kaato` requires `0 <= start <= end <= lambai(s)`. Searches are case-sensitive. An empty search matches at position zero for `dhundo`. For `badlo`, supply a nonempty search string.

```text
maan lafz naam = saaf("  Chinar  ")
bol(chillao(jodo("Namaste, ", naam)))  // NAMASTE, CHINAR
bol(naam)                             // Chinar
```

### User input

`pucho` displays a question and waits for one line. The declared type tells Chinar how to read the answer.

```text
maan lafz naam = pucho("Naam?")
maan ginti umar = pucho("Umar?")
maan dashamlav price = pucho("Kitne rupees?")
maan pakka ready = pucho("Tayyar? haan ya na")
agar (ready) { bol(chillao(saaf(naam)), umar, price) }
```

| Type | Accepted input |
| --- | --- |
| `lafz` | One UTF-8 line, including spaces or an empty answer |
| `ginti` | A signed 32-bit integer such as `-5` |
| `dashamlav` | A decimal such as `12.5` or `12`. Exponents are unsupported. |
| `pakka` | Exactly `haan` or `na` after trimming spaces |

The CLI reads standard input, including piped lines. In the playground, answer under **Output** and press **Enter** or **Send**. In VS Code, run the file and answer in the **Chinar · Program input** box. Use **Stop** in the playground or **Esc** in VS Code to cancel. Prompts come from the running program. Avoid entering secrets.

Each prompt and answer has a 4,096-byte limit. Numeric text is limited to 127 characters after trimming. Invalid answers and end of input stop the program at the `pucho` call. A direct assignment, function argument or return also supplies a target type. Without one, `pucho` returns text. To do arithmetic, first read into a typed variable.

Try [pucho.chn](examples/pucho.chn) for a two-player scoreboard that combines arrays, string functions, both for loops and input.

### Operators

The table runs from highest precedence to lowest. Use parentheses to group expressions. Binary operators on the same row evaluate left to right.

| Operators | Meaning | Operand types |
| --- | --- | --- |
| `-x`, `nahi x` | Negate a number, invert a boolean | Numeric for `-`, `pakka` for `nahi` |
| `*`, `/`, `%` | Multiply, divide, remainder | Matching numbers, `%` requires `ginti` |
| `+`, `-` | Add, subtract | Matching numbers |
| `<`, `<=`, `>`, `>=` | Compare order | Matching numbers |
| `==`, `!=` | Equal, unequal | Two scalar values of the same type |
| `aur` | Logical AND | `pakka` |
| `ya` | Logical OR | `pakka` |

```text
bol(2 + 3 * 4)               // 14
bol((2 + 3) * 4)             // 20
bol(-7 / 2, -7 % 2)          // -3 -1
bol(7.0 / 2.0)               // 3.5
bol("chai" == "Chai")        // na
bol(nahi na aur haan ya na)  // haan
```

Integer division truncates toward zero. A nonzero remainder has the dividend's sign. Division or remainder by zero, integer overflow and non-finite floating-point results stop execution.

`aur` and `ya` short-circuit. In `na aur ...` and `haan ya ...` the VM skips the right side. The compiler still checks its type.

### Decisions

`agar` runs a block when its condition is `haan`. An optional `warna` block handles `na`. Conditions must be `pakka` values enclosed in parentheses. Use `==` to compare and `=` to assign.

```text
maan ginti friends = 0
maan ginti cookies = 6

agar (friends > 0 aur cookies / friends >= 1) {
    bol("Party!")
} warna {
    bol("Saare biscuit mere.")
}
// Saare biscuit mere.
```

With zero friends, `aur` skips the division. For more branches, put another `agar` inside `warna { ... }`.

### Loops

`jabtak` tests its condition before every iteration. `agla` skips the rest of the current iteration. `bas` exits the nearest loop.

```text
maan ginti cup = 0
jabtak (cup < 5) {
    cup = cup + 1
    agar (cup == 2) { agla }  // Someone took this one
    agar (cup == 4) { bas }   // Out of milk
    bol("Cup", cup)
}
// Cup 1
// Cup 3
```

Update the counter before `agla` so the loop keeps making progress. Write `cup = cup + 1` to increment it.

#### C-style for loop

`chakkar` runs the initializer once, checks a `pakka` condition before each iteration, and runs the update after the body or after `agla`. The two semicolons in its header are required. Omit any part to skip it. An omitted condition means `haan`.

```text
maan dabba ginti marks = [81, 92, 73]
chakkar (maan ginti i = 0; i < lambai(marks); i = i + 1) {
    agar (marks[i] < 80) { agla }
    bol(marks[i])
}
// 81
// 92
```

#### Range loop

`ghoomo` evaluates the start and end once. It counts up by one and excludes the end, so equal or reversed bounds give zero iterations. Use `chakkar` for a countdown or a custom step.

```text
ghoomo (ginti i = 0 se 3 tak) {
    bol(i)  // 0, then 1, then 2
}
```

Counters declared in either loop are local to that loop. `bas` exits without running the update. Both `bas` and `agla` affect only the innermost loop.

### Functions

Define a top-level function with `jugaad`, a return type, a name, typed parameters and a braced body. The number, order and types of arguments must match the parameters.

```text
jugaad ginti factorial(ginti n) {
    agar (n <= 1) { wapas 1 }
    wapas n * factorial(n - 1)
}

jugaad khaali announce(ginti answer) {
    bol("Jawab:", answer)
}

announce(factorial(5))  // Jawab: 120
```

- A function that produces a value needs a matching `wapas` on every path. Start the return expression on the same line as `wapas`.
- A `khaali` function can finish at `}` or exit early with a bare `wapas`. Call it as a statement.
- Functions can call themselves or functions defined later in the file. Keep a base case for recursion.
- Define functions outside other functions and blocks. Pass top-level variables as arguments when a function needs them.

### Scope

A name lives from its declaration to the end of the surrounding block. An inner declaration can temporarily hide an outer variable. Assigning without `maan` updates the nearest existing binding.

```text
maan ginti cups = 2
agar (haan) {
    maan ginti cups = 5
    bol(cups)  // 5
}
bol(cups)      // 2
```

Declaring the same name twice in one scope is an error. Function parameters share a scope with the function body's outermost variables.

### Keyword cheat sheet

Use lowercase for these names. The keywords are reserved, including `dabba`, `chakkar`, `ghoomo`, `se` and `tak`. The input, array and string helper functions are built-ins. A user-defined function with the same name takes precedence.

| Purpose | Chinar | Meaning, in order |
| --- | --- | --- |
| Data | `maan` · `ginti` · `dashamlav` · `pakka` · `lafz` | Declare · integer · float · boolean · string |
| Truth | `haan` · `na` · `aur` · `ya` · `nahi` | True · false · and · or · not |
| Decisions | `agar` · `warna` | If · else |
| Strings | `jodo` · `kaato` · `dhundo` · `badlo` · `chillao` · `fusfusao` · `saaf` | [String functions](#working-with-text) |
| Input | `pucho` | Read one line using the target type |
| Arrays | `dabba` · `lambai` · `daalo` · `nikaalo` | Array · length · append · pop |
| For loops | `chakkar` · `ghoomo` · `se` · `tak` | C-style loop · range · from · until |
| Loops | `jabtak` · `bas` · `agla` | While · break · continue |
| Functions | `jugaad` · `wapas` · `khaali` | Function · return · void |
| Output | `bol` | Print a line |

## Example programs

| Open the file | What to try |
| --- | --- |
| [chai.chn](examples/chai.chn) | Change the cup count to zero to see the `warna` branch. |
| [biscuit.chn](examples/biscuit.chn) | Follow the counter through `agla` and `bas`. |
| [fibonacci.chn](examples/fibonacci.chn) | Trace how two recursive calls produce the next number. |
| [dabba.chn](examples/dabba.chn) | Update marks, append a bonus and pop it off again. |
| [lafz.chn](examples/lafz.chn) | Trim, join, change case, slice, search and replace text. |
| [loops.chn](examples/loops.chn) | Try both for loops and skip a score with `agla`. |
| [pucho.chn](examples/pucho.chn) | Enter two names and scores to try all four features together. |
| [types.chn](examples/types.chn) | Flip `ready` to `na` and predict the output. |

## Browser playground

You can build the playground independently of the native CLI. Its editor, example files and WebAssembly engine run locally. The CLI installers above are separate from this playground. The repository contains the source for `web/chinar.wasm`. The steps below generate that file.

1. Install a current [Node.js LTS](https://nodejs.org/en/download) release, version 20 or newer. Check it with `node --version`. No `npm install` is required.
2. [Clone Chinar](https://github.com/AdityaDabgotra/Chinar) with `git clone https://github.com/AdityaDabgotra/Chinar.git` or [extract the ZIP](https://github.com/AdityaDabgotra/Chinar/archive/refs/heads/main.zip). Open a terminal in the folder containing `serve.mjs`.
3. Download the full [WASI SDK 35](https://github.com/WebAssembly/wasi-sdk/releases/tag/wasi-sdk-35) archive for your operating system and CPU. Extract it. Find the folder containing `bin/clang` or `bin\clang.exe`.
4. Set `WASI_SDK_PATH` to that folder in the current terminal. Replace the example path with your actual path.

**Windows PowerShell**

```powershell
$env:WASI_SDK_PATH = "C:\Tools\wasi-sdk-35.0-x86_64-windows"
```

**macOS or Linux** — This example assumes you named the extracted folder `wasi-sdk`.

```bash
export WASI_SDK_PATH="$HOME/Tools/wasi-sdk"
```

5. Build the module and wait for `WebAssembly passed`. Then start the server in the same terminal.

```sh
node wasm/build.mjs
node serve.mjs
```

6. Open **[http://127.0.0.1:8787/](http://127.0.0.1:8787/)**. Keep the terminal open. Select an example or open a local `.chn` file, then click **Run** or press **Ctrl+Enter** / **⌘+Enter**.

> [!IMPORTANT]
> Download your edits before reloading or closing the tab. Drafts live in memory. Opening a local file leaves the original file unchanged.

Press **Ctrl+C** in the terminal to stop the server. Next time, run `node serve.mjs` from the repository root. Rebuild the module after changing the engine.

## Troubleshooting

### Read a Chinar error

Try saving `bol(5 / 0)` as `oops.chn` and running it. The CLI reports the filename, line and byte column, counting from 1.

```text
oops.chn:1:7: Zero se divide? Doosra divisor lagao.
```

The `/` is at column 7. Replace the zero with `2` for integer division, or use `bol(5.0 / 2.0)` for a decimal result. The playground shows the same location without the filename.

| Symptom | Fix |
| --- | --- |
| `gcc`, `clang` or `git` is missing | Use a [prebuilt package](#installation) or follow the [source build guide](#build-from-source). |
| `chinar` is not recognized | Close and reopen your terminal after installation. Check `Get-Command chinar` in PowerShell or `command -v chinar` in Bash. For portable builds, run the executable by its path. |
| `File ka extension .chn rakho.` | Check the lowercase extension and look for a hidden `.txt` suffix. Quote paths that contain spaces. |
| `Type bhool gaye?` | Add a type after `maan`. Write `maan ginti cups = 2`. |
| `Types ki ladai!` | Match operand types. Change `1 + 2.5` to `1.0 + 2.5`. |
| `Kaun hai yeh?` | Check spelling, case and scope. Declare the variable first or pass it to the function. |
| `Jugaad adhura hai!` | Make sure every path returns a value of the declared type. |
| `Instruction limit` or `Recursion` | Check the loop update or the recursive base case. |
| `ENOENT` when building WebAssembly | Check that `WASI_SDK_PATH` points to the extracted SDK folder containing `bin`. |
| Missing `chinar.wasm` or a blank playground | Run `node wasm/build.mjs`, start `node serve.mjs` and use the exact loopback address above. Opening `index.html` directly skips the server. |
| `EADDRINUSE` | Port 8787 is busy. Reuse your running Chinar server or stop the other process you started before retrying. |

For scripts, the CLI returns **0** for success, **1** for a language or runtime error and **2** for usage or file errors. Normal output goes to stdout. Errors and `--stats` go to stderr.

## Build from source

For contributors and anyone who wants to change the compiler. For everyday use, choose a [prebuilt download](#installation).

<details>
<summary><strong>Compiler setup and source builds for Windows, macOS and Linux</strong></summary>

### Windows source build

These instructions use **64-bit Windows**, **MSYS2 UCRT64** for GCC and **PowerShell** for the rest.

1. Install [Git for Windows](https://git-scm.com/install/windows) and [MSYS2](https://www.msys2.org/). The commands assume the default MSYS2 folder, `C:\msys64`.
2. Open **MSYS2 UCRT64** from the Start menu. [Update MSYS2](https://www.msys2.org/docs/updating/) with `pacman -Suy`. If the terminal closes during the update, reopen **MSYS2 UCRT64** and repeat the update.
3. In that same MSYS2 terminal, install the GCC package.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc
```

4. Open a **new PowerShell** window in the folder where you want to keep Chinar. Add GCC to this session and check both tools.

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
git --version
gcc --version
```

5. Download Chinar, build it and run the sample.

```powershell
git clone https://github.com/AdityaDabgotra/Chinar.git
Set-Location Chinar
New-Item -ItemType Directory -Force build | Out-Null
windres packaging/chinar.rc -O coff -o build/chinar-icon.o
gcc -std=c11 -O2 -Isrc src/lexer.c src/parser.c src/compiler.c src/vm.c cli/main.c build/chinar-icon.o -o build/chinar.exe -lm
.\build\chinar.exe examples\chai.chn
```

Your executable is **`build\chinar.exe`**. [Check the output](#check-the-source-build).

### macOS source build

Open **Terminal**. Install [Apple's Command Line Tools](https://developer.apple.com/documentation/xcode/installing-the-command-line-tools) with `xcode-select --install` and finish the installer. If the tools are already installed, continue below.

```bash
git --version
clang --version
git clone https://github.com/AdityaDabgotra/Chinar.git
cd Chinar
mkdir -p build
clang -std=c11 -O2 -Isrc src/lexer.c src/parser.c src/compiler.c src/vm.c cli/main.c -o build/chinar -lm
./build/chinar examples/chai.chn
```

Your executable is **`build/chinar`**. [Check the output](#check-the-source-build).

### Linux source build

Install Git, GCC and the C development headers with your distribution's package manager. Choose **one** of the following.

| Distribution | Install command |
| --- | --- |
| Ubuntu or Debian | `sudo apt update && sudo apt install git build-essential` |
| Fedora | `sudo dnf install git gcc glibc-devel` |
| Arch Linux | `sudo pacman -Syu --needed git base-devel` |

Then build and run Chinar as your regular user.

```bash
git clone https://github.com/AdityaDabgotra/Chinar.git
cd Chinar
mkdir -p build
gcc -std=c11 -O2 -Isrc src/lexer.c src/parser.c src/compiler.c src/vm.c cli/main.c -o build/chinar -lm
./build/chinar examples/chai.chn
```

### Check the source build

All three routes should print the same bill from [`examples/chai.chn`](examples/chai.chn).

```text
Chai tayyar!
Cups: 3
Total: 45 rupees
```

> [!TIP]
> Already have the source? Skip `git clone` and open a terminal in the folder containing `build.mjs`. You can also [download the ZIP](https://github.com/AdityaDabgotra/Chinar/archive/refs/heads/main.zip) and extract it. The ZIP folder is usually named `Chinar-main`.

### Run Chinar from anywhere

This step is optional. Adding the executable's folder to your `PATH` lets you type `chinar` from any project. Start in the Chinar repository.

**Windows** — Run this in PowerShell to try it in the current window.

```powershell
$env:Path = "$(Resolve-Path .\build);$env:Path"
chinar examples\chai.chn
```

To keep it, run `Resolve-Path .\build`, copy the full path, then open **Edit environment variables for your account → Path → Edit → New**. Paste the folder path, save and open a new PowerShell window. Keep the repository in that location.

**macOS and Linux** — Copy the program to your own binary directory.

```bash
mkdir -p "$HOME/.local/bin"
install -m 755 build/chinar "$HOME/.local/bin/chinar"
export PATH="$HOME/.local/bin:$PATH"
chinar examples/chai.chn
```

For future terminals, put the `export PATH` line in `~/.zshrc` for Zsh or `~/.bashrc` for Bash if that directory is missing from `PATH`.

### Update or remove a source build

For a Git checkout, run `git pull --ff-only` in the repository and repeat the build command for your platform. For a ZIP installation, extract the new version and rebuild. If you copied `chinar` to `~/.local/bin`, repeat the `install` command. Rebuild the WebAssembly module separately if you use the playground.

To uninstall, remove the Chinar executable you built or copied and any Chinar-specific `PATH` entry you added. Keep your own `.chn` files. Other projects may still need Git, GCC, Node.js or the SDK.

</details>

### Build the VS Code extension

For extension developers, use Node.js 24, npm and the [WASI SDK setup](#browser-playground). From the repository root, generate the shared engine and package the extension.

```sh
node wasm/build.mjs
cd vscode
npm ci --ignore-scripts
npm run prepareRuntime
npm test
npm run package
```

The VSIX appears in `vscode/`. The [extension tests](vscode/test) check TextMate tokenization, completions, snippet defaults and the bundled runtime. The runtime only compiles while editing. It executes code in a separate worker when you request a run.

## Under the hood

```text
.chn source → lexer → parser → type checker → bytecode → stack VM → output
```

| Stage | What happens |
| --- | --- |
| [Lexer](src/lexer.c) | Scans keywords, names, literals and punctuation using slices of the original input. |
| [Parser](src/parser.c) | Builds a syntax tree in pages of 128 nodes and resolves operator precedence. |
| [Compiler](src/compiler.c) | Checks types and scopes, emits bytecode, then releases the tree. Some integer comparisons and counter updates use one instruction each. |
| [Virtual machine](src/vm.c) | Executes bytecode with separate operand and call stacks. Numeric loops need no per-iteration heap allocation. |
| [CLI](cli/main.c) · [WebAssembly](wasm/bridge.c) | Provide terminal and browser interfaces to the same C engine. |

### Current limits

| Resource | Limit |
| --- | --- |
| Source and output | 64 KiB each |
| Compiled program | 65,535 bytecode instructions |
| Execution | 10 million VM steps per run |
| Functions and calls | 128 function definitions and 256 active calls |
| Variables and stack | 256 simultaneous locals per frame, including parameters, and 4,096 operand slots |
| Managed heap | 4 MiB per run, with automatic collection of unused objects |
| Browser | 16 MiB WebAssembly linear memory and a 5-second worker timeout per execution segment, paused while waiting for input |

User-defined types, modules, file I/O and external calls are outside this version. The native CLI has resource limits but provides no system sandbox. Isolate untrusted programs.

### Build and test

From the repository root, with Node.js 20+ and GCC on `PATH`, run the following. These commands rebuild the executable. Set `CC` to `clang` to select Clang, for example `CC=clang node build.mjs` in Bash or Zsh.

```sh
node build.mjs
node build.mjs --bench
```

The first command runs the language, CLI and example tests, including 10,000 deterministic input mutations. The second also runs a [checksum-verified benchmark](bench/loop.c) comparing 500,000 loop iterations in the VM and compiled C. VM timing excludes compilation and includes formatting the result. The C version writes to a volatile sink.

| To inspect… | Run |
| --- | --- |
| Bytecode size, executed steps and peak live operand slots | `chinar --stats examples/fibonacci.chn` with Chinar on `PATH` |
| Native memory and undefined behavior checks on Linux | `CC=clang SANITIZE=1 node build.mjs` |
| WebAssembly parity and limits | `node wasm/build.mjs` with the SDK configured |
| Served assets, response headers and example output | `node test/playground.mjs` from a second terminal while the server runs |

Peak slots measure live operands only. They exclude reserved stack space, compiler allocations and buffers.

---

Chinar draws inspiration from [Crafting Interpreters](https://craftinginterpreters.com/). If something breaks, [open an issue](https://github.com/AdityaDabgotra/Chinar/issues) with a small `.chn` example, the command you ran and the output you expected.

[Back to the top ↑](#chinar)
