
<img align="right" width="150" src="./docs/internal/Logo.png">
<br><br>

# Scripal text processor

Scripal is a text matcher, an alternative to regular expressions with patterns you can read.
It understands what regex only sees as characters: **numbers and number ranges**, **similar words** and **common values like IP addresses, e-mails and dates**, ready to use as templates.<br>
Scripal is written in **C++** and runs as a console application or as a library for **C++**, **C**, **Python**, **C#**, **Java** and **Node.js**, and as an **MCP server** for AI agents.
Matching runs in linear time ( O(n) ) and gives the same results on every OS and in every language.

## What Scripal does better than regex

### Numbers, not digits

Scripal reads numbers as values. A range is written as a range, and a number is always found as a whole.

find the integers from 380 to 1400:

| | pattern | on *379 380 1400 1401 A999 250.5 999 3.999* |
|---|---|---|
| Regex | `\b(3[8-9][0-9]\|[4-9][0-9]{2}\|1[0-3][0-9]{2}\|1400)\b` | 380, 1400, 999, 999 (the second one from the decimal 3.999) |
| Scripal | `matchEnd find( int[380,1400] ); loop` | 380, 1400, 999 |

- decimals and negative numbers: `[10,99.99]` finds 12.50 and 99.99 in *Price 9.99, 12.50 and 99.99, 100*, `int[-100,-10]` finds -10 and -99 in *-5 -10 -99 -101*
- number formats of 30 languages with one setting: with `% = { "locale": "de" }`, `[1000,5000]` finds 1.234,50
- hex, octal, binary, digits of other scripts, and numbers inside words (`embedded` finds 17 in 'A17')

see [numbers](/docs/Language.md#number-or-number-range)

### Fuzzy search

Regex finds exactly what you write. Scripal also finds words that are similar, for typos, OCR errors and word forms, and combines them with the rest of the pattern:

```
matchEnd find( like 'invoice' blank 'no.' blank int[1000,99999] ); loop
```
finds `Invoive no. 4711` (similarity 0.86) and `INVOICES no. 12345` (0.88) in *Invoive no. 4711, reminder no. 5, INVOICES no. 12345, invoice no. 7*.
The result tag holds the similarity; `like[0.7]` sets the minimum, and phrases like `like 'New York'` compare several words.

Beyond patterns, Scripal finds the nearest matches of a text in a file and measures how different two texts or files are (Levenshtein, Jaro-Winkler and others).

see [like](/docs/Language.md#operand-attributes)

### Templates

A template is a named piece of a pattern, used by its name like a function. Scripal comes with [built-in templates](/docs/Templates.md) for the values programmers search for most:
`<email>`, `<url>`, `<ipv4>`, `<ipv6>`, `<ip>`, `<mac>`, `<uuid>`, `<isodate>`, `<time>`, `<isodatetime>`, `<hexcolor>`, `<semver>`.

find an IPv4 address with a port:

| | pattern | on *10.0.0.1:8080 10.0.0.2:99999 1.2.3.4.5:80 192.168.0.1:443* |
|---|---|---|
| Regex | `\b(?:(?:25[0-5]\|2[0-4]\d\|1\d\d\|[1-9]?\d)\.){3}(?:25[0-5]\|2[0-4]\d\|1\d\d\|[1-9]?\d):(?:6553[0-5]\|655[0-2]\d\|65[0-4]\d{2}\|6[0-4]\d{3}\|[1-5]\d{4}\|[1-9]\d{0,3})\b` | 10.0.0.1:8080, 2.3.4.5:80 (from 1.2.3.4.5), 192.168.0.1:443 |
| Scripal | `matchEnd find( <ipv4> ':' int[1,65535] ); loop` | 10.0.0.1:8080, 192.168.0.1:443 |

Write your own templates, with arguments:
```
< road = { any( ~'street' ~'avenue' ~'road' ~'drive' ) } >
matchEnd find( int[1,99999] blank word blank <road> ); loop
```
finds `12 Baker Street` and `1007 Mountain Drive`.

see [templates](/docs/Templates.md)

### And more

* **readable:** patterns look like a small program, with if conditions, blocks, loops and comments.<br><br>
* **predictable:** linear time, no catastrophic backtracking, no bad surprises with large texts.<br><br>
* **names:** match results can be held in variables (called names) and used in further matches.<br><br>
* **comprehensible:** debug information at compile time and run time shows every step.<br><br>
* **internationalization:** digits in other scripts, number formats of 30 languages (1,234.5, 1.234,5, 1 234,5, 1’234.5), UTF-8, UTF-16, UTF-32, Windows code pages and most other popular character encodings.<br><br>
* **files:** find, compare and convert files, and search through them with patterns.<br><br>

### Use with AI agents (MCP)

Scripal is available as an [MCP server](wrapper/mcp/README.md), so AI tools can find numbers in ranges, match patterns and fuzzy-search text exactly, without guessing or writing regex. With your approval for each call, they can also replace in files, split files and convert file encodings, with a backup of every changed file.

It works with every AI client that runs local MCP servers: Claude Code, Claude Desktop, Cursor, VS Code (GitHub Copilot), Windsurf, Gemini CLI, OpenAI Codex CLI, Cline, Zed and others. For example in Claude Code:

```bash
claude mcp add scripal -- npx -y scripal-mcp@latest
```

Every other client starts the same command, `npx -y scripal-mcp@latest`. See [wrapper/mcp/README.md](wrapper/mcp/README.md) for the setup of each client. Runs on Linux x64 and Windows x64 with Node.js 18 or newer.

###  how it works  

Scripal is a library with objects that compile Scripal source instructions to byte code. 
As a standalone program it takes various parameters, and its output is human readable, CSV or JSON.<br> 
The pattern, here called source code, is compiled, and if the syntax is invalid, the compilation stops with an error.<br> 
For nearest (distance) matches, the source is plain text to be matched. 
A text or file can be compared with texts or files, and files can be found by patterns.

###  mechanism

source match
<pre>
Scripal source (pattern) -> compile -> code -> match text -> result strings, positions and tags  
</pre>

nearest and block match
<pre>
source and method -> match text -> result strings and positions  
</pre>


**example:**

**find 'pass' followed by any two characters and a letter, example: 'pass12x'**
<pre>
match find( 'pass' move[2] letter )
</pre>

**match combinations of 'apple' and words**
<pre>
match ( 'apple ' any ('pie' 'tree' 'cake') )
</pre>

**match an IPv4 address with the built-in template, or spelled out**
<pre>
match ( &lt;ipv4&gt; )
match ( embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] )
</pre>

##  how matching works

[intro](/docs/IntroMatching.md)

##  further examples

[examples](/docs/Examples.md)

##  templates

[built-in templates](/docs/Templates.md)

##  getting started with the tool

[get started on the command line](/docs/CommandLine.md) <br>
ready-to-use packages: Ubuntu, Debian and Fedora packages, and a [Windows installer](/docs/InstallPackage.md#ms-windows-10--11-64-bit-installer) <br>

##  getting started with C++

[get started in C++](/docs/StartingInCPP.md) <br>

##  getting started with C

[get started in C](/docs/StartingInC.md) <br>

##  getting started with Python3

[get started in Python3](/docs/StartingInPython.md) <br>

##  getting started with Java

[get started in Java](/docs/StartingInJava.md) <br>

##  getting started with JavaScript

[get started in JavaScript](/docs/StartingInJavaScript.md) <br>

##  getting started with C#

[get started in C#](/docs/StartingInC-Sharp.md) <br>

## License

### The Boost Software License 1.0

Permission is hereby granted, free of charge, to any person or organization obtaining a copy of the software and accompanying documentation covered by this license (the "Software") to use, reproduce, display, distribute, execute, and transmit the Software, and to prepare derivative works of the Software, and to permit third-parties to whom the Software is furnished to do so, all subject to the following:

The copyright notices in the Software and this entire statement, including the above license grant, this restriction and the following disclaimer, must be included in all copies of the Software, in whole or in part, and all derivative works of the Software, unless such copies or derivative works are solely in the form of machine-executable object code generated by a source language processor.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, TITLE AND NON-INFRINGEMENT. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR ANYONE DISTRIBUTING THE SOFTWARE BE LIABLE FOR ANY DAMAGES OR OTHER LIABILITY, WHETHER IN CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE. 

## Notices

Scripal uses Poco C++ libraries, special thanks to a great team!
see: [https://pocoproject.org/](https://pocoproject.org/) or [https://github.com/pocoproject/poco](https://github.com/pocoproject/poco)

## Contact

For error reports or feature requests, please use [GitHub issues](https://github.com/scripal-git/scripal/issues).
Only messages written in English will be considered.  
