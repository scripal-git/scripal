# Scripal: Starting in JavaScript (Node.js)

Scripal has only been tested with one JavaScript platform so far: Node.js. 
Scripal is most efficient with UTF-8 as the base encoding in JavaScript (the default in Node.js).
Other encodings cause some performance overhead.

## Installation

<pre>
npm install scripal
</pre>

Scripal calls the native library through **[koffi](https://koffi.dev)**, which npm installs automatically (prebuilt, no compiler needed). The install script downloads the Scripal library (libscripal.so or scripal.dll) into the package. <br>
Now you can write your first code.

## optional: install the full Scripal package with the command line tool 

[prerequisites](/docs/InstallPrerequisites.md) <br>

[install packages](/docs/InstallPackage.md) <br>

## getting started

The JavaScript module is [scripal.js](/wrapper/js/scripal.js). It consists of only one file. <br>
See how to use Scripal in JavaScript in [test.js](/wrapper/js/test.js) <br>

The function **scripal.baseInit(path)** must be called once to initialize the library; an empty path uses the library installed with the package. <br>
Every thread must call **scripal.libInit(config, encoding)** with the full path of the config file (empty for the default) and the encoding of the OS environment. **scripal.ENC_DEFAULT** selects the default.  

## run a Node.js test program 

<pre>
const scripal = require('scripal');

// set the path to the library or leave it as "" for the default 
scripal.baseInit("");
scripal.libInit("", scripal.ENC_UTF8);
scripal.logInit("buffer");

let obj = new scripal.TFScripal("source", "match find(bow 'a'); ifMatch matchEnd find(eow); loop;");

let result = obj.match("Find the words apple, ape and award.");
console.log("source match result: ", result , " , no. of results: " , obj.getResultSize());
for (let i = 0; i < obj.results.size(); i++) {
  console.log(obj.results.text[i], obj.results.positions[i]);
}
</pre>

## number formats of other languages
By default numbers are read in the English format (1,234.5). For texts in another format set the locale, for example German (1.234,5):
<pre>
scripal.config.setLocale("de");   // throws for an unknown locale
</pre>
or put it in the first line of the pattern: **% = { "locale": "de" }**. All languages: [number formats of languages](/docs/Language.md#number-formats-of-languages-locale) <br>

for more information see [matching with Scripal](/docs/IntroMatching.md) and [library](/docs/LibraryBase.md) 





