# scripal-mcp

**Exact text and number matching for AI agents.** An [MCP](https://modelcontextprotocol.io) server that gives Claude, Cursor, VS Code Copilot and other AI tools the [Scripal](https://github.com/scripal-git/scripal) text processor.

Language models are bad at exact work on text: they miss numbers, guess at ranges, miscount, and write regular expressions that are nearly correct. Scripal does this work deterministically in C++ and understands numbers as numbers:

| Task | Regex | Scripal |
|---|---|---|
| integers 380–1400 | `\b(3[8-9][0-9]\|[4-9][0-9]{2}\|1[0-3][0-9]{2}\|1400)\b` | `int[380,1400]` |
| IDs ATX-103 … ATX-206 | *(left as an exercise)* | `'ATX-' int[103,206]` |
| IPv4 addresses | 80+ characters | `pure[0,255] '.' pure[0,255] '.' pure[0,255] '.' pure[0,255]` |

With this server, an agent can answer questions like these exactly, with line and column for every hit:

> *"List every amount between 1,000 and 5,000 in these invoices."*
> *"Which log lines have a response time over 800 ms?"*
> *"Find all misspellings of 'acknowledgement' in the docs folder."*
> *"How similar are these two contract versions?"*

## Install

You need Node.js 18 or newer on **Linux x64** or **Windows x64**. The native Scripal library downloads automatically on install.

### Claude Code

```bash
claude mcp add scripal -- npx -y scripal-mcp
```

### Claude Desktop

Add this to `claude_desktop_config.json` (*Settings → Developer → Edit Config*):

```json
{
  "mcpServers": {
    "scripal": {
      "command": "npx",
      "args": ["-y", "scripal-mcp"]
    }
  }
}
```

### Cursor

Add this to `.cursor/mcp.json` in your project or `~/.cursor/mcp.json`:

```json
{
  "mcpServers": {
    "scripal": { "command": "npx", "args": ["-y", "scripal-mcp"] }
  }
}
```

### VS Code (Copilot agent mode)

Add this to `.vscode/mcp.json`:

```json
{
  "servers": {
    "scripal": { "type": "stdio", "command": "npx", "args": ["-y", "scripal-mcp"] }
  }
}
```

Any other MCP client works the same way: run `npx -y scripal-mcp` over stdio.

## Tools

| Tool | What it does |
|---|---|
| `scripal_find_numbers` | Find numbers in a range in a text or file. No Scripal syntax needed. Handles ints, decimals, negatives, hex/oct/bin, and numbers after a prefix (`A17`, `#45`). Returns the pattern it used. |
| `scripal_match` | Run any Scripal pattern over a text or file. Returns each match with line, column, byte range and tag. Optional debug trace. |
| `scripal_find_similar` | Fuzzy search: words similar to a query (misspellings, variants, OCR errors), ranked by similarity from 0 to 1. |
| `scripal_compare` | Similarity of two texts or files, from 0 to 1. |
| `scripal_replace` | Replace every match in a text. Doesn't write files. |
| `scripal_split` | Split a text at every match. |
| `scripal_search_files` | Search a directory tree with a pattern or a fuzzy query. Skips binary files, `.git` and `node_modules`. |
| `scripal_check_pattern` | Validate a pattern (error and position if invalid) and optionally run it on a sample with a step-by-step trace. |
| `scripal_syntax_guide` | Syntax cheat sheet with verified examples (also available as resource `scripal://syntax`). |

All tools are read-only; none of them changes files.

### Example

`scripal_find_numbers` with `{ "file": "report.txt", "min": 380, "max": 1400, "kind": "int" }` returns:

```json
{
 "pattern": "matchEnd find( int[380,1400] ); loop",
 "total": 2,
 "results": [
  { "text": "380",  "line": 2, "column": 15, "line_text": "Invoice total 380 EUR", "bytes": [33, 35] },
  { "text": "1400", "line": 7, "column": 4,  "line_text": "by 1400 units", "bytes": [120, 123] }
 ]
}
```

`column` counts characters starting at 1. `bytes` is the inclusive UTF-8 byte range.

## Configuration

Environment variables, all optional:

| Variable | Purpose |
|---|---|
| `SCRIPAL_MCP_ROOTS` | Restrict file and directory access to these folders, separated by `:` (Linux) or `;` (Windows). Recommended when the server is used by untrusted prompts. |
| `SCRIPAL_LIB` | Path to `libscripal.so` (Linux) or to the folder containing `scripal.dll` (Windows), to use your own build. |
| `SCRIPAL_CONFIG` | Path to a Scripal config file, e.g. for locale-specific decimal points. By default the standard config location is used. |

Example with restricted access:

```bash
claude mcp add scripal -e SCRIPAL_MCP_ROOTS=$HOME/projects -- npx -y scripal-mcp
```

A pattern can also set number formats inline, for example for German numbers like `1.234,5`:

```
% = { "decimalPoint": ",", "thousandsSep": "." }
matchEnd find( [1000,5000] ); loop
```

## Known limitations (Scripal 1.0.5)

- `[min,@]` (open upper bound) ignores `min`. `scripal_find_numbers` works around this. In your own patterns, use a large number instead of `@`.
- `pure` finds numbers that come after letters or symbols (`A17`, `#45`), but not numbers followed by letters (`ID45ctx`).
- `tag 'x'` labels the results stored after it, so put it before `matchEnd`.
- The native library is available for Linux x64 and Windows x64 only.

## Development

```bash
cd wrapper/mcp
npm install
npm test                       # end-to-end test over stdio, including every syntax-guide example
SCRIPAL_LIB=../../cmake-build/libscripal.so npm test    # against a local build
npx @modelcontextprotocol/inspector node src/index.js   # interactive inspector
```

## License

BSL-1.0
