# Scripal modules for various programming languages

## Java, C#, JavaScript, Python

**Notice:** All functions throw exceptions in case of fatal errors.<br>
You can read the last error with getErrMsg() at any time, an empty string means no error occurred.<br>
The constants used by the Scripal library are listed at the end of this document.<br> 
Remember to use proper escape sequences and nested strings, depending on the language.<br>
Example: **new TFScripal("source", "match 't' ")** 

## module management and global data

* get library version<br>
**string getVersion()**

* initialize the library base once and set the path to the Scripal shared library<br>
aLibPath is the full path to the Scripal shared library (**libscripal.so** under Linux, the folder with **scripal.dll** under Windows)  
**baseInit(aLibPath)**

* finalize the library base at the end of the process (no need to call it)<br>
**baseFinalize()**

* initialize the library, call it in every new process and in every thread<br>
aConfigPath is the path to the config file to use, an empty string for the default<br>
aEncoding is the character encoding to use, ENC_DEFAULT for the default of the language, example **scripal.ENC_DEFAULT**<br>
**libInit(string aConfigPath, int aEncoding)**

* end the library process<br>
**libFinalize()**

* initialize logging<br>
  aLogChannel is "default" (no logs in the library), "stdout", "buffer" or the path to a file<br>
**logInit(aLogChannel)**

* get the contents of the log buffer<br>
**string getLogBuf()**

* clear the log buffer<br>
**clearLogBuf()**

* get the last error message<br>
**string getErrMsg()**

* get the last error with more details<br>
**string getErrExp()**

* get the position of the last error in the source<br>
**int getErrPos()**

* clear the last error<br>
**clearErr()**

* set the encoding of the strings passed to and returned by the library<br>
**setEncoding(int aEncoding)**

* convert a file to another encoding (since version 1.0.12, C and JavaScript)<br>
  aEncodingIn ENC_DEFAULT reads the encoding from the BOM or takes the config's encoding; no BOM is written; aFileOut must differ from aFileIn<br>
**bool fileConvert(string aFileIn, string aFileOut, int aEncodingIn, int aEncodingOut)**

## Scripal object TFScripal

A Scripal object is based on the class TFScripal, the constructors are  

* create a new code object from the given source<br>
**obj TFScripal("source", string aSource)**

* create a new object for a nearest match with the given source and minimum similarity (0..1)<br>
**obj TFScripal("nearest", string aSource, float aMin)**

* create a new object for a block match with the given source and minimum similarity (0..1)<br>
**obj TFScripal("block", string aSource, float aMin)**

## TFScripal methods

* match the object against a text<br>
  returns true if at least one occurrence was found<br>
**bool obj.match(string aText)**

* match the object against a file<br>
  returns true if at least one occurrence was found<br>
  aFileEncoding is the character encoding of the file, set to ENC_DEFAULT (the default of the wrappers) to guess the encoding<br>
  ENC_DEFAULT detects a byte order mark (UTF-8, UTF-16 and UTF-32, little and big endian), files without one are read in the default encoding; if that is UTF-8 and the file is not valid UTF-8 (e.g. Latin-1), the file is read as Windows-1252<br>
  results.encoding holds the encoding used; the wrappers return the results in their own encoding<br>
**bool obj.matchFile(string aFile, int aFileEncoding)**

* replace all matched occurrences with the given string aReplace, the result text is results.text[0]<br>
  returns true if at least one occurrence was found<br>
**bool obj.replace(string aText, string aReplace)**

* replace all occurrences in aFileIn with the given string aReplace and write the result to a new file aFileOut (empty: aFileIn + '_')<br>
  aFileEncoding is the character encoding of the file, set to ENC_DEFAULT to guess the encoding<br>
  returns true if at least one occurrence was found<br>
  aFileOut must differ from aFileIn, the results hold the matches with byte offsets in the file (POS_OFFSET)<br>
**bool obj.replaceFile(string aFileIn, string aFileOut, string aReplace, int aFileEncoding)**

* match against a text and split the text at the occurrences, the parts are the results<br>
  if there is no occurrence, the whole text is one part<br>
  returns true if there is at least one part (false for an empty text or on an error)<br>
**bool obj.split(string aText)**

* match against a file, split the text at the occurrences and write the parts, one per line, to a new file aFileOut (empty: aFileIn + '_')<br> 
  if there is no occurrence, the whole file is one part<br>
  aFileEncoding is the character encoding of the file, set to ENC_DEFAULT to guess the encoding<br>
  returns true if at least one part was written (false for an empty file or on an error)<br>
  aFileOut must differ from aFileIn (else false and an error, the file is not changed), the results hold the matches with byte offsets in the file (POS_OFFSET)<br>
**bool obj.splitFile(string fileIn, string  aFileOut, int aFileEncoding)**

* search many files / directories and collect the results<br> 
  aPath is the directory to search in, aDirExtension the file extension (use "*" for all files)<br>
  set aRecursive to true to search all subdirectories as well<br>
**bool obj.searchFiles(string aPath, string aDirExtension, bool aRecursive)**

## results and class TFResults 

every **TFScripal** object has an object **TFResults**, all indexes start at 0

**TFResults** {<br>
&nbsp;&nbsp;  **fileNames[]**  -> file name of the result, when using the searchFiles() method of TFScripal<br>
&nbsp;&nbsp;  **text[]**       -> result strings<br>
&nbsp;&nbsp;  **positions[]**  -> positions depending on config.positionType<br>
&nbsp;&nbsp;  **ratings[]**    -> ratings of the nearest or block match, in the range 0 (no match)...1 (perfect match)<br>
&nbsp;&nbsp;  **tags[]**       -> tags set in the Scripal source<br> 
&nbsp;&nbsp;  **size()**       -> number of results<br>}

access with **obj.results.text[i]** etc.

results can be exported in the following formats 
* result in JSON format<br>
**string obj.getResultJSON()**

* result in human readable format<br>
**string obj.getResultHRF()**

* result in CSV format<br> 
**string obj.getResultCSV()**

## configuration 

The configuration object **config** is a singleton per thread.

* set the number format (decimalPoint and thousandsSep) of a language<br> 
  aLocale is a language ('de'), a language and region ('de_CH' or 'de-CH'), also with an encoding ('de_DE.UTF-8'); 'C' and 'POSIX' are the default format ('.' and ','), '' is the locale of the environment (LANG, LC_ALL, Windows settings)<br>
  a built-in table of 30 languages and 6 regional variants gives the same result on every computer, other locales are taken from the system's locales: see [number formats of languages](/docs/Language.md#number-formats-of-languages-locale)<br>
  example: config.setLocale("de") reads '1.234,5' as 1234.5; in a pattern: % = { "locale": "de" }<br>
  returns false and sets an error if the locale is unknown (the wrappers for Python, Java, JavaScript and C# throw an exception), the format is then not changed; only the current thread's config is changed, not the locale of the program (since version 1.0.11, before it changed nothing)<br>
  the thousands separator is one character: if your texts use another one (a plain space, U+00A0 instead of U+202F), set thousandsSep after setLocale<br>
**bool config.setLocale(string aLocale)**

* get the config as a JSON string<br>
**string config.toJSON()**

* get the config or parts of it as a JSON string<br>
aKeys may be "all" for the entire config or a list like "debugRun, debugCompile"<br> 
**string config.toJSONVal(string aKeys)**

* set the config or selected parts of it from a JSON string<br>
 example: config.fromJSON('{"debugRun": true}')<br> 
**config.fromJSON(string aJSON)**

* store the config in the given file<br>
**config.store(string aFile)**

* restore the config from the given file<br>
**config.restore(string aFile)**

## templates

The templates object is a global singleton, which is thread safe and can be accessed
by all threads.  

* delete the template with the given name<br>
**templates.clear(string aName)**

* clear all templates (your own, the built-in templates stay)<br>
**templates.reset()**

* get the template with the given name, also the source of a [built-in template](/docs/Templates.md)<br>
**string templates.get(string aName)**

* create a template with the given name<br>
**templates.set(string aName, string aSource)**

* store all templates in the given file<br>
**templates.store(string aFile)**

* restore all templates from the given file<br>
**templates.restore(string aFile)**

* get all templates, or the given ones, as a JSON string<br>
**templates.toJSON()**, **templates.toJSONVal(string aNames)**

* set templates from a JSON string<br>
**templates.fromJSON(string aJSON)**

## constants

### encodings
**ENC_DEFAULT  = 1** &nbsp;&nbsp; use the encoding of the locale; for files, a byte order mark is detected first <br>
**ENC_UTF8     = 2** &nbsp;&nbsp; UTF-8<br>
**ENC_UTF16L   = 3** &nbsp;&nbsp; UTF-16 little-endian<br>
**ENC_UTF16B   = 4** &nbsp;&nbsp; UTF-16 big-endian<br>
**ENC_UTF32L   = 5** &nbsp;&nbsp; UTF-32 little-endian<br>
**ENC_UTF32B   = 6** &nbsp;&nbsp; UTF-32 big-endian<br>
**ENC_ASCII    = 10** &nbsp;&nbsp; ASCII , Extended ASCII (up to 255) <br>
**ENC_CP932    = 11** &nbsp;&nbsp; CP932 DBCS, Japanese characters <br>
**ENC_CP936    = 12** &nbsp;&nbsp; CP936 DBCS, simplified Chinese characters <br>
**ENC_CP949    = 13** &nbsp;&nbsp; CP949 DBCS, Korean characters <br>
**ENC_CP950    = 14** &nbsp;&nbsp; CP950 DBCS, traditional Chinese characters (Big5) <br>
**ENC_LATIN1   = 30** &nbsp;&nbsp; Western Europe Latin-1, ISO 8859-1 <br>
**ENC_LATIN2   = 31** &nbsp;&nbsp; Central Europe Latin-2, ISO 8859-2 <br>
**ENC_LATIN9   = 32** &nbsp;&nbsp; Western Europe Latin-9, ISO 8859-15 <br>
**ENC_WIN874   = 50** &nbsp;&nbsp; Windows Codepage 874, Thai characters <br>
**ENC_WIN1250  = 51** &nbsp;&nbsp; Windows Codepage 1250, Central Europe <br>
**ENC_WIN1251  = 52** &nbsp;&nbsp; Windows Codepage 1251, Cyrillic <br>
**ENC_WIN1252  = 53** &nbsp;&nbsp; Windows Codepage 1252, Western Europe <br>
**ENC_WIN1253  = 54** &nbsp;&nbsp; Windows Codepage 1253, Greek <br>
**ENC_WIN1254  = 55** &nbsp;&nbsp; Windows Codepage 1254, Turkish <br> 
**ENC_WIN1255  = 56** &nbsp;&nbsp; Windows Codepage 1255, Hebrew <br>
**ENC_WIN1256  = 57** &nbsp;&nbsp; Windows Codepage 1256, Arabic <br>
**ENC_WIN1257  = 58** &nbsp;&nbsp; Windows Codepage 1257, Baltic <br>
**ENC_WIN1258  = 59** &nbsp;&nbsp; Windows Codepage 1258, Vietnamese <br>

### matching algorithms (block and nearest)
**PATTERN_LEVEN_WORD = 1** &nbsp;&nbsp; Levenshtein distance match, use for matching words <br>
**PATTERN_LEVENPLUS_WORD = 2** &nbsp;&nbsp; optimized Levenshtein distance match, use for matching words <br>
**PATTERN_LEVEN = 3** &nbsp;&nbsp; Levenshtein distance match, use for matching phrases with any characters<br>
**PATTERN_JARO = 100** &nbsp;&nbsp; Jaro distance, use for matching phrases and text <br>
**PATTERN_JAROWINKLER = 101** &nbsp;&nbsp; Jaro-Winkler distance, use for matching phrases and text <br>
**PATTERN_JAROWINKLER_WORD = 102** &nbsp;&nbsp; Jaro-Winkler distance, use for matching words <br>

### result position types (set in config, element positionType)
**POS_UTF8 = 1** &nbsp;&nbsp; byte positions in the UTF-8 encoded text <br>
**POS_OFFSET = 2** &nbsp;&nbsp; byte offsets in the character encoding of the text <br>
**POS_COUNT = 3** &nbsp;&nbsp; character (Unicode code point) counts, also for UTF-8 text; a byte order mark is not counted <br>
