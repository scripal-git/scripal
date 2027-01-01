
<img align="right" width="150" src="./docs/internal/Logo.png">
<br><br>

# Scripal text processor

Scripal is a multipurpose tool for matching and manipulating text, testing for similarity and finding patterns in strings and files, as well as for finding, comparing and converting files.
It is written in **C++** for best performance and can be used as a console application or as a library. It is also available for **C**, **Python**, **C#**, **Java** and **Node.js**.<br> 

Scripal is meant as an alternative to regular expressions, but offers more functionality, like finding similar words based on edit distances, and file operations.<br> 
Its syntax is easy to read and closer to the notation known from programming languages, with constructs like if conditions, operator blocks and loops.<br>
With its built-in debugging functionality, the internals are easy to understand and flaws in your own patterns are found quickly.<br>
Scripal is for those who struggle with the compressed syntax of regular expressions and prefer readability and step-by-step control.<br>
It gives the user hands-on control over the execution, which runs in linear time ( O(n) ). Simple text searches are comparable to fast string searches in programming languages.  

### Use with AI agents (MCP)

Scripal is available as an [MCP server](wrapper/mcp/README.md), so AI tools can find numbers in ranges, match patterns and fuzzy-search text exactly, without guessing or writing regex.

It works with every AI client that runs local MCP servers: Claude Code, Claude Desktop, Cursor, VS Code (GitHub Copilot), Windsurf, Gemini CLI, OpenAI Codex CLI, Cline, Zed and others. For example in Claude Code:

```bash
claude mcp add scripal -- npx -y scripal-mcp@latest
```

Every other client starts the same command, `npx -y scripal-mcp@latest`. See [wrapper/mcp/README.md](wrapper/mcp/README.md) for the setup of each client. Runs on Linux x64 and Windows x64 with Node.js 18 or newer.

**use cases:**
 
match number ranges:<br>**match ([1,200])**  

match character classes:<br>**word, letter, blank, begin-of-sentence, begin-of-word etc.**

logical operands:<br>**any ('city' 'town')** or **every ('dog' 'cat')** 
<br>and combine logic:<br> **all ( any('street' 'avenue') any(' city' ' town') )** 

control the flow by:<br>**skipping text, repeating searches in loops, moving to a given position etc.**

use templates for repeating patterns:<br>
**< roadMarker = { any( ~'avenue' ~'ave.' ~'road' ~'street' ~'boulevard' ~'drive' ~'lane' ) } >**<br>
**match < roadMarker >**  

### Scripal's advantages are: 

* **readable:** The pattern (source code) is intuitive, more like a programming language (if conditions, loops), and allows comments.<br><br>
* **fast:** Scripal is very fast for simple searches, which may then be followed by more complex match operations. Linear time, no bad surprises with large texts.<br><br>
* **versatile:** Works on strings and files from many programming languages, and as a standalone tool.<br><br>
* **smart:** Scripal interprets numbers (hex, octal...), number ranges and other lexical elements, no hassle with single digits as in RegEx.<br><br>
* **functional:** Match results can be held in variables (called names) and used in further matches, and templates work like functions.<br><br> 
* **similarity:** Finds similar words and text (example: nearest distance comparison) and evaluates how different two text blocks are. Inside a pattern, fuzzy words combine with numbers: `matchEnd find( like 'Rechnung' blank 'Nr.' blank int[1000,99999] ); loop` also finds the OCR error 'Rechnunq Nr. 4711'.<br><br> 
* **comprehensible:** Produces debug information at compile time and run time.<br><br>
* **internationalization:** Scripal takes internationalization seriously and supports most natural languages, e.g. digits in other scripts, and the number formats of 30 languages (1,234.5, 1.234,5, 1 234,5, 1’234.5) with one setting: `% = { "locale": "de" }`.<br><br>
* **deterministic:** Produces the same result in any programming language on any OS, and supports UTF-8, UTF-16, UTF-32, Windows code pages and most other popular character encodings.<br><br>
* **more intuitive and precise than RegEx** e.g.: find all numbers in the range 380-1400<br>
 RegEx: &nbsp; **\b(3[8-9][0-9]|[4-9][0-9]{2}|1[0-3][0-9]{2}|1400)\b**<br>
 Scripal: &nbsp; **match find (int[380,1400]); ifMatch end; loop**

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

**match IPv4**
<pre>
match ( embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] )
</pre>

##  how matching works

[intro](/docs/IntroMatching.md)

##  further examples

[examples](/docs/Examples.md)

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
