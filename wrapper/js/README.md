# scripal

Scripal is a universal tool to find, match or manipulate text and numbers in strings and files. 
Find numbers and number ranges easily in strings or files. Validate and extract numbers. 

It's written in C++ for optimal performance and is available for many languages, including Node.js. 
Scripal also comes as a stand-alone tool to be used in a terminal or shell.
The tool is meant to be an alternative to regular expressions, but offers more functionality, like finding similar words based on edit distances and file operations. 
It's a multi-purpose text processor.

You can find numbers and number ranges easily, also embedded in IDs, dates etc.
No more hassle with non-intuitive RegEx phrases.
Find stand-alone numbers and numbers with units like 45kg; use the keyword "embedded" for numbers inside words, as in ID45ctx or A17.
Run **node testnum.js** for examples. 
'testnum.js' is in your **node_modules/scripal** folder.

For the full documentation, see <https://github.com/scripal-git/scripal> <br>
and <https://github.com/scripal-git/scripal/blob/main/docs/StartingInJavaScript.md> <br>

For comments and requests, please write to <scripal@ksum.de>

## Usage

### match hex numbers in the range 0001-ff00
```JS
let lpath = "";

global.scripal = require('scripal');

scripal.baseInit(lpath);

scripal.clearErr();
scripal.setEncoding(scripal.ENC_UTF8);

let obj = new scripal.TFScripal("source", "match find( embedded hex [1,ff00] )");

let result = obj.match("Look for number 0x01e6 but not 0x12ffe.");

console.log("source match result: ", result , " , no. of results: " , obj.getResultSize());
console.log(obj.results.text[0], obj.results.positions[0]);
```

## Tryout

Run **node test.js** and **node testnum.js** in the scripal folder.

## Examples:

match a hex number in the range 0001-ff00

match find( embedded hex [1,ff00] )

-----------------------------------------------------

match a binary number in the range 0001-1110

match find( embedded bin [1,1110] )

-----------------------------------------------------

find all numbers (float, int) between 1 and 200

matchEnd find ( [1,200] ); loop

-----------------------------------------------------

find all integer numbers between -200 and 200

matchEnd find( int[-200,200] ); loop

-----------------------------------------------------

find all IDs from ATX-4-103 to ATX-4-206

matchEnd find( 'ATX-4-' int[103,206] ); loop

-----------------------------------------------------

find specific number formats, here all IPv4 addresses

matchEnd find( embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] '.' embedded[0,255]); loop

-----------------------------------------------------

match the time range from 2020.07.14 8:10 to 8:14
(2020.7.14, 2020.07.14, 08:10, 8:11 etc.) 

match (embedded 2020 '.' embedded 7 '.'  embedded 14 blank embedded 8 ':' int [10,14]) 

-----------------------------------------------------

match all dates from the year 1900 on (year.month.day; days are not checked against the month)

matchEnd find( embedded [1900,@] '.' embedded [1,12] '.' embedded [1,31] ); loop

-----------------------------------------------------

find telephone numbers in NANP format

matchEnd find( '(' repeat[3]( digit ) ') ' repeat[3]( digit ) '-' repeat[4]( digit ));loop

-----------------------------------------------------

find all numbers between 100 and 200  

matchEnd find( int[100,200] ); loop

-----------------------------------------------------

JS example: search the file **testnum.js**; run it in the folder containing **testnum.js**:

```JS
global.scripal = require('scripal');
scripal.baseInit("");
scripal.setEncoding(scripal.ENC_UTF8);

let obj = new scripal.TFScripal("source", "matchEnd find( int[100,200] ); loop");
let result = obj.matchFile("testnum.js");

console.log("source match result: ", result , " , no. of results: " , obj.getResultSize());
for (let i = 0; i < obj.results.size(); i++) {
  console.log(obj.results.text[i], obj.results.positions[i]);
}
```


Get started right away, and don't lose your nerve over RegEx phrases. Have fun. 

## Installation

```bash
npm install scripal
```

During install, the postinstall script (`install.js`) automatically:

1. **Detects** the operating system (the FFI module `koffi` is a regular dependency and is installed by npm).
2. **Downloads** the matching pre-built native library from GitHub Releases:
   | Platform | Archive | Extracted as |
   |---|---|---|
   | Linux x64 | `scripal-so-linux-x64.tar.xz` | `libscripal.so` |
   | Windows x64 | `scripal-dll-win32-x64.tar.xz` | `scripal.dll` |
3. **Extracts** the library into the package directory (next to `scripal.js`).

## Running tests

The files **test.js** and **testnum.js** are in the scripal module folder.

```
node test.js
```
or
```
node testnum.js
```

## Supported platforms

- Linux x64
- Windows x64

## License

**BSL-1.0**
