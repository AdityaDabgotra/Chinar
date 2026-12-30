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

Each stage lands through a separate tested pull request. The scanner and parser feed a type-checking bytecode compiler, followed by a stack VM, a native command line and a WebAssembly playground. The design draws on [Crafting Interpreters](https://craftinginterpreters.com/).
