# scripal-mcp

**Exact text and number matching for AI agents.** An [MCP](https://modelcontextprotocol.io) server that gives Claude, Cursor, VS Code Copilot and other AI tools the [Scripal](https://github.com/scripal-git/scripal) text processor.

Language models are bad at exact work on text: they miss numbers, guess at ranges, miscount, and write regular expressions that are nearly correct. Scripal does this work deterministically in C++ and understands numbers as numbers:

| Task | Regex | Scripal |
|---|---|---|
| integers 380–1400 | `\b(3[8-9][0-9]\|[4-9][0-9]{2}\|1[0-3][0-9]{2}\|1400)\b` | `int[380,1400]` |
| IDs ATX-103 … ATX-206 | *(left as an exercise)* | `'ATX-' int[103,206]` |
| IPv4 addresses | 80+ characters | `embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] '.' embedded[0,255]` |

With this server, an agent can answer questions like these exactly, with line and column for every hit:

> *"List every amount between 1,000 and 5,000 in these invoices."*
> *"Which log lines have a response time over 800 ms?"*
> *"Find all misspellings of 'acknowledgement' in the docs folder."*
> *"How similar are these two contract versions?"*
> *"Renumber the IDs ATX-100 … ATX-199 to ATX-OLD in all .csv files, keep backups."*

## Install

You need Node.js 18 or newer on **Linux x64** or **Windows x64**. The native Scripal library downloads automatically on install.

### Claude Code

```bash
claude mcp add scripal -- npx -y scripal-mcp@latest
```

### Claude Desktop

Add this to `claude_desktop_config.json` (*Settings → Developer → Edit Config*):

```json
{
  "mcpServers": {
    "scripal": {
      "command": "npx",
      "args": ["-y", "scripal-mcp@latest"]
    }
  }
}
```

### Cursor

Add this to `.cursor/mcp.json` in your project or `~/.cursor/mcp.json`:

```json
{
  "mcpServers": {
    "scripal": { "command": "npx", "args": ["-y", "scripal-mcp@latest"] }
  }
}
```

### VS Code (Copilot agent mode)

Add this to `.vscode/mcp.json`:

```json
{
  "servers": {
    "scripal": { "type": "stdio", "command": "npx", "args": ["-y", "scripal-mcp@latest"] }
  }
}
```

### Windsurf

Add this to `~/.codeium/windsurf/mcp_config.json` (*Windsurf Settings → Cascade → MCP Servers*):

```json
{
  "mcpServers": {
    "scripal": { "command": "npx", "args": ["-y", "scripal-mcp@latest"] }
  }
}
```

### Gemini CLI

Add this to `~/.gemini/settings.json` (or `.gemini/settings.json` in your project):

```json
{
  "mcpServers": {
    "scripal": { "command": "npx", "args": ["-y", "scripal-mcp@latest"] }
  }
}
```

### OpenAI Codex CLI

Add this to `~/.codex/config.toml`:

```toml
[mcp_servers.scripal]
command = "npx"
args = ["-y", "scripal-mcp@latest"]
```

### Other clients

Cline, Continue, Zed, JetBrains AI Assistant and every other client that runs local MCP servers work the same way: configure a stdio server with the command `npx` and the arguments `-y scripal-mcp@latest`. Most of them use the same `mcpServers` JSON as above.

Web-based assistants like ChatGPT only connect to remote MCP servers over HTTP. They cannot start a local server, so scripal-mcp does not work there.

## Using it

1. **Check that it's connected.** In Claude Code, run `claude mcp list` (or type `/mcp` in a session); `scripal` should show as connected. In Claude Desktop, restart the app and look for `scripal` in the tools/connectors menu of the chat input. The first start takes a few seconds longer, because `npx` downloads the package and the native library.

2. **Just ask in plain language.** You don't need to know Scripal syntax. The AI picks the right tool and writes the pattern itself:

   | You ask | The AI uses |
   |---|---|
   | "Which numbers in `report.txt` are between 380 and 1400?" | `scripal_find_numbers` |
   | "Find all IDs from ATX-103 to ATX-206 in this text: …" | `scripal_match` |
   | "Which log lines in `logs/` show a response time over 800 ms?" | `scripal_search_files` |
   | "Find misspellings of 'acknowledgement' in the docs folder." | `scripal_search_files` (fuzzy) |
   | "How similar are `contract_v1.txt` and `contract_v2.txt`?" | `scripal_compare` |
   | "Mask every 4-digit number in this text." | `scripal_replace` |
   | "Replace the IDs ATX-100 … ATX-199 in `data/` by ATX-OLD, show me a dry run first." | `scripal_replace_files` |
   | "Convert `legacy.txt` from Windows-1252 to UTF-8." | `scripal_convert_file` |

   If the AI answers from its own reading instead of using the tools, add **"use scripal"** to your request.

3. **Check the result.** Every hit comes with its line and column, so you can verify it in the file.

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

These tools change files:

| Tool | What it does |
|---|---|
| `scripal_replace_file` | Replace every match in a file and write it. |
| `scripal_replace_files` | Replace every match in all text files of a directory tree. Skips binary files, `.git`, `node_modules` and backups. |
| `scripal_split_file` | Split a file at every match and write the parts one per line. |
| `scripal_convert_file` | Convert a file to another encoding (UTF-8, UTF-16/32, Windows-1250 … 1258, ISO-8859-1/2/15, Shift_JIS, GBK, EUC-KR, Big5, ASCII). |

### Changing files

The four tools above are marked as changing files (`readOnlyHint: false`, `destructiveHint: true`), so your AI client asks you before each call, unless you have allowed the tool permanently. Read the call before you approve it: it names the file or directory and the pattern.

- **Backups:** a file is changed in place, and the original is kept as `file.bak` (`file.bak1`, `file.bak2` … if that exists). Set `backup: false` to skip it, or `out` to write the result to a new file instead (an existing `out` is only replaced with `overwrite: true`).
- **Preview:** `dry_run: true` shows what would change (replacements with line and column, the parts of a split, whether a conversion loses characters) and writes nothing. Ask the AI for a dry run first on important files.
- **Encodings:** a file keeps its encoding (UTF-8, UTF-16/32 with BOM, Windows-1252) and every byte outside the matches. A replacement that the file's encoding can't hold is refused. `scripal_convert_file` refuses a conversion that would lose characters unless `allow_loss: true` is set, and writes a BOM for UTF-16/32 unless `bom: false`.
- **Safe writing:** the result is written to a temporary file next to the target and then renamed over it, so an error never leaves a half-written file.
- **Where:** with `SCRIPAL_MCP_ROOTS` set, files can only be read and written inside those folders. Without it, the server can change any file your user account can.
- `scripal_convert_file` needs a Scripal library with `fileConvert` (1.0.12 or newer); with an older library it reports that and changes nothing.

### Example

`report.txt`:

```
Order 4711 shipped
Invoice total 380 EUR
Discount 12.5 %
Delivered 1400 units
```

`scripal_find_numbers` with `{ "file": "report.txt", "min": 380, "max": 1400, "kind": "int" }` returns:

```json
{
 "pattern": "matchEnd find( int[380,1400] ); loop",
 "total": 2,
 "results": [
  { "text": "380",  "line": 2, "column": 15, "line_text": "Invoice total 380 EUR", "bytes": [33, 35] },
  { "text": "1400", "line": 4, "column": 11, "line_text": "Delivered 1400 units",  "bytes": [67, 70] }
 ]
}
```

4711 is outside the range and 12.5 isn't an integer, so neither is returned.

`column` counts characters starting at 1. `bytes` is the inclusive UTF-8 byte range.

For texts in another number format, pass `locale`: `{ "text": "Summe 1.234,5 EUR", "min": 1000, "locale": "de" }` finds `1.234,5`. Known languages include `de`, `es`, `it`, `nl`, `pt` (1.234,5), `fr`, `ru`, `pl`, `sv` (1 234,5) and `de-CH` (1’234.5); without `locale` the English format (1,234.5) is used. `min` and `max` always use `.` as the decimal point. The locale needs Scripal library 1.0.11 or newer.

## Configuration

Environment variables, all optional:

| Variable | Purpose |
|---|---|
| `SCRIPAL_MCP_ROOTS` | Restrict file and directory access, reading and writing, to these folders, separated by `:` (Linux) or `;` (Windows). Recommended when the server is used by untrusted prompts. |
| `SCRIPAL_LIB` | Path to `libscripal.so` (Linux) or to the folder containing `scripal.dll` (Windows), to use your own build. |
| `SCRIPAL_CONFIG` | Path to a Scripal config file, e.g. for locale-specific decimal points. By default the standard config location is used. |

Example with restricted access:

```bash
claude mcp add scripal -e SCRIPAL_MCP_ROOTS=$HOME/projects -- npx -y scripal-mcp@latest
```

A pattern can also set the number format inline, for example for German numbers like `1.234,5` (library 1.0.11 or newer):

```
% = { "locale": "de" }
matchEnd find( [1000,5000] ); loop
```

or with the characters themselves: `% = { "decimalPoint": ",", "thousandsSep": "." }`.

## Troubleshooting

- **`scripal` doesn't connect on Windows (Claude Code):** add it with `cmd /c`:
  `claude mcp add scripal -- cmd /c npx -y scripal-mcp@latest`
- **macOS:** not supported yet, since no native Scripal library is available for macOS.
- **"could not load the Scripal native library":** the download during install failed (no internet, proxy). Run `npm install -g scripal-mcp` and look for errors, or build Scripal yourself and set `SCRIPAL_LIB`.
- **Still on an old version** (for example, `pure` instead of `embedded` in the tool descriptions): without `@latest`, `npx -y scripal-mcp` keeps using the copy in its cache. Change the config to `scripal-mcp@latest` as shown above, then restart your AI client; a running server is never updated. In Claude Code: `claude mcp remove scripal`, then add it again with the command from *Install*.
- **Node.js too old:** run `node --version`; you need 18 or newer.
- **Test it without an AI:** `npx @modelcontextprotocol/inspector npx -y scripal-mcp@latest` opens a web page where you can call each tool by hand.

## Requirements and limitations

- Tested with Claude Code and the official MCP SDK client; the other clients use the same standard stdio protocol.
- Needs the Scripal library 1.0.6 or newer (the `embedded` keyword, fixed open ranges `[min,@]` and `tag` after `matchEnd`). A number right after a matched prefix, as in `'ATX-' int[103,206]`, needs 1.0.7.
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
