<p align="center">
  <img src="https://raw.githubusercontent.com/AdityaDabgotra/Chinar/main/vscode/icon.png" width="112" height="112" alt="Chinar leaf with code brackets">
</p>

# Chinar for VS Code

Write and run **.chn** programs in desktop Visual Studio Code. The Chinar compiler and bytecode VM ship with the extension. No separate CLI, Node.js installation, or network connection is needed to use it.

## Try it

1. Open a file named `hello.chn`.
2. Type `chai`, select **First Chinar program** from suggestions, and press Tab to move through the fields.
3. Click **▶ Run Chinar File** in the editor title bar. Read the result in **Output → Chinar**.

```text
maan ginti cups = 3
bol("Chai tayyar!", cups, "cups")
```

Use **Ctrl+Alt+R** on Windows and Linux or **Cmd+Option+R** on macOS. You can also run **Chinar: Run Chinar File** from the Command Palette.

## Interactive programs

The 0.2.0 runtime supports typed arrays, text tools, both for loops and interactive input. Run the example below and enter a number in the **Chinar · Program input** box. Press **Esc** to cancel. Prompts are written by the program, so avoid entering secrets. Editing alone never prompts.

```text
maan ginti count = pucho("Kitni baar?")
maan dabba lafz names = ["Chinar", "Kashmir"]
ghoomo (ginti i = 0 se count tak) {
    bol(chillao(names[i % lambai(names)]))
}
```

## Editor features

- Syntax colors, paired brackets, indentation and line comments.
- IntelliSense for keywords, in-scope variables, parameters and named functions. Hover for descriptions and types.
- Live checks with the actual compiler. The first syntax or type error appears in **Problems**. Editing alone never runs your program.
- **Run** executes the current editor text, including unsaved changes. Runtime errors appear in Output and Problems. The worker runs locally with a 64 KiB source limit, 64 KiB output limit and a 10 million step budget.

| Snippet | Inserts |
| --- | --- |
| `chai`, `bol` | First program or print statement |
| `maan`, `dabba` | Typed variable or array |
| `chakkar`, `ghoomo` | C-style for loop or exclusive range |
| `jodo`, `pucho` | Join strings or ask a question |
| `agar`, `agarwarna` | Conditional or conditional with an alternative |
| `jabtak`, `gin` | While loop or counting loop |
| `jugaad`, `khaali`, `wapas` | Typed function, void function or return |

If the file opens as plain text, select **Chinar** in the status bar language picker. Run **Snippets: Insert Snippet** to browse templates.

[Chinar syntax guide](https://github.com/AdityaDabgotra/Chinar#syntax-guide) · [Examples](https://github.com/AdityaDabgotra/Chinar/tree/main/examples) · [Report an issue](https://github.com/AdityaDabgotra/Chinar/issues)
