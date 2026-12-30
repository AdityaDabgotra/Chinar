# Chinar

Chinar is a small, statically typed programming language with Hinglish keywords.
Save programs with the `.chn` extension.

Build and test from the repository root with Node.js 20+ and GCC or Clang on PATH.
Set `CC=clang` to use Clang. The native executable has no Node.js dependency.

```sh
node build.mjs
./build/chinar examples/chai.chn
./build/chinar --stats examples/fibonacci.chn
```

On Windows use `.\build\chinar.exe examples\chai.chn`. See [examples](examples)
for recursion, loops and all four value types. Errors use file, line and byte column.

```text
jugaad ginti doubleChai(ginti n) {
    wapas n * 2
}

maan ginti chai = 2
agar (chai > 0) {
    bol("Chai tayyar!", doubleChai(chai))
} warna {
    bol("Doodh khatam.")
}
```

## Language design

- Use `maan` with an explicit type. The value types are `ginti` (signed 32-bit integer), `dashamlav` (64-bit floating point), `pakka` (`haan` or `na`), and `lafz` (immutable UTF-8 text).
- Define functions with `jugaad`. Use `wapas` to return a value and `khaali` for a function without a result.
- Use `agar` and `warna` for decisions, `jabtak` for loops, `bas` to leave a loop and `agla` to skip to its next iteration. Combine conditions with `aur`, `ya` and `nahi`.
- Braces enclose blocks. A newline, semicolon, closing brace or end of file can end a simple statement. Use `//` for comments.

## WebAssembly

Install the [WASI SDK 35](https://github.com/WebAssembly/wasi-sdk/releases/tag/wasi-sdk-35)
for your platform. Set `WASI_SDK_PATH` to its extracted directory, then run
`node wasm/build.mjs` to build and test `web/chinar.wasm`. The Windows default
is `.tools/wasi-sdk-35.0-x86_64-windows`. The generated module stays local.

### Run the playground

After the WebAssembly build, run `node serve.mjs` and open
[the local playground](http://127.0.0.1:8787/). Choose a sample or open a
`.chn` file, edit it and press **Ctrl+Enter**. Download your edits before you
reload the page. Drafts live only in the tab. Stop the server with Ctrl+C.

With the server running, `node test/playground.mjs` checks the served files,
response headers and browser engine.

## Implementation

The [lexer](src/lexer.c) keeps slices into the input. The [parser](src/parser.c)
builds a syntax tree in pages of 128 nodes. The [compiler](src/compiler.c)
checks types and emits stack bytecode, then frees the tree. The [VM](src/vm.c)
uses a fixed operand stack and a separate call stack. Immutable strings live
until the program is released. There is no per-iteration heap allocation for
numeric loops. Comparisons and counter updates between a local integer and
a literal can execute in one instruction each. The design draws on
[Crafting Interpreters](https://craftinginterpreters.com/).

### Semantics and limits

Identifiers use ASCII letters, digits and underscores and cannot start with a
digit. Strings use double quotes and support backslash, quote, newline, carriage
return and tab escapes. Functions may call themselves or later functions.
Their variables are local. Pass top-level data through parameters.

Arithmetic requires matching types. Integer division truncates toward zero.
`%` takes integers. Overflow, non-finite results and zero divisors halt execution.
`aur` and `ya` short-circuit. Only `pakka` values work as conditions.
The first version has scalar types only. It has no modules, external calls or file
operations in Chinar code.

Each run allows 64 KiB of source, 64 KiB of output, 10 million instructions,
256 active calls, 4,096 operand slots, 128 functions and 256 simultaneous
locals per frame. The browser additionally caps WebAssembly linear memory at
16 MiB and stops a worker after five seconds. These are resource limits.
Use process isolation if running untrusted programs with the native CLI.

### Verification and performance

`node build.mjs` runs unit, CLI, example and deterministic input mutation tests.
On Linux with Clang, use `CC=clang SANITIZE=1 node build.mjs` to enable
AddressSanitizer and UndefinedBehaviorSanitizer. Browser tests are described above.

Run `node build.mjs --bench` for the [integer loop benchmark](bench/loop.c).
It checks the checksum, then times 500,000 iterations of the same recurrence
in Chinar and optimized C. The VM timing excludes compilation and includes
formatting one result. The C reference writes to a volatile sink. The reported
peak counts live operand slots only, excluding reserved stack space, compiler
allocations and buffers. Timings vary with the machine and workload.
