# Scripal: C++ library

## using the library under Linux

Include **scripal/scripalLib.hpp** in your code and link against the Scripal library.

Compile with g++ or Microsoft MSVC (both tested).
The compiler must support at least C++17.

Example for g++ (the packages install the library in /usr/lib/scripal, /usr/lib64/scripal on Fedora/RedHat):<br> 
g++ ./main.cpp -o ./main -std=c++17 -L/usr/lib/scripal -Wl,-rpath,/usr/lib/scripal -lscripal 


## initialization and threads
Scripal is thread-safe. Every new process or thread that attaches or loads the library must call 
<pre>
bool initLibrary(const std::string aConfigPath, int aEncoding = ENC_DEFAULT);
</pre>

where aConfigPath is the path to the config file and aEncoding the character encoding of the environment.
If aConfigPath is "", the default file is used. \
If aEncoding is ENC_DEFAULT, the encoding of the config file (config value encoding) or, if that is "default" too, the encoding of the locale is used. An explicit aEncoding takes precedence over the config file.

At the end of a thread or entire process call 
<pre>
finalizeLibrary();
</pre>

If you use string containers other than std::string, you can convert your strings with these functions:
<pre>
std::string conv(const std::u16string &aText);
std::string conv(const std::u32string &aText);
std::string conv(const std::wstring &aText);
</pre>

Logging can be switched on by calling 
<pre>
bool initLog(const std::string aLogChannel);
</pre>
Use **"stdout"**, **"buffer"** or a file path (**"default"** switches logging off). \
If "buffer" is used, getLogBuffer() returns the log.

Every thread has its own config object; access it with:
<pre>
TFConfig* getConfig();
</pre>
Templates are held in one global object for all threads:
<pre>
TFTemplate* getTemplates();
</pre>
The log buffer, if logging is set to a string buffer instead of stdout: 
<pre>
std::string* getLogBuffer();
</pre>
The last error message, its explanation and the error position:
<pre>
std::string* getErrorMsg();
std::string* getErrorExp();
std::size_t  getErrorPos();
</pre>


## encodings used in Scripal library
Scripal uses UTF-8 internally, but can handle various encodings for input and output parameters.
If ENC_DEFAULT is specified, Scripal tries to detect the encoding (the default behavior).

<pre>
  identifier integer code
  "default", ENC_DEFAULT
  "utf8",    ENC_UTF8
  "utf16l",  ENC_UTF16L
  "utf16b",  ENC_UTF16B
  "utf32l",  ENC_UTF32L
  "utf32b",  ENC_UTF32B
  "ascii",   ENC_ASCII
  "cp932",   ENC_CP932
  "cp936",   ENC_CP936
  "cp949",   ENC_CP949
  "cp950",   ENC_CP950
  "latin1",  ENC_LATIN1
  "latin2",  ENC_LATIN2
  "latin9",  ENC_LATIN9
  "win874",  ENC_WIN874
  "win1250", ENC_WIN1250
  "win1251", ENC_WIN1251
  "win1252", ENC_WIN1252
  "win1253", ENC_WIN1253
  "win1254", ENC_WIN1254
  "win1255", ENC_WIN1255
  "win1256", ENC_WIN1256
  "win1257", ENC_WIN1257
  "win1258", ENC_WIN1258
</pre>

## class TFScripal

Using the library in C++: 

There are 3 types of matching:
 * using Scripal source (source match)
 * finding similar words or phrases in text using nearest algorithms (nearest match)
 * comparing text blocks and measuring how similar they are (block match)

The C++ namespace is Scripal::  

## examples 

### find string in string
<pre>
#include &lt;stdio.h&gt; 
#include "scripal/scripalLib.hpp"

int main(int argc, char **argv) {
  using namespace Scripal;
  initLibrary(""); // put path to your own config file here, "" = use default

  std::cout << "version: " << Scripal::VERSION << "\n\n";

  // set time measurement on
  getConfig()->set("measureTime", true);

  // scripal object
  auto obj = new TFScripal("match find('235')");
  if (obj->match("(234) 235-5678")) {
    std::cout << "results: " << obj->results.size() << " , '" << \
    obj->results.text[0] << "'" << "  position: " << obj->results.positions[0][0] << \
    ", " << obj->results.positions[0][1] << "\n\n";
  }
  delete obj;
  return 0;
}
</pre>

### split text separated by blanks
<pre>
#include &lt;stdio.h&gt; 
#include "scripal/scripalLib.hpp"
int main() {

std::string source = "match find( blank ); ifMatch end; loop;"; 
std::string text = "    test1 test2    test3   "; 

clearError();

TFScripal* obj = new TFScripal(source);
if (*getErrorMsg() != ERR_NONE)
  return 1;

obj->split(text);
for (auto value: obj->results.text) 
  output(value + "\n");

delete obj;
}
</pre>

### use nearest search for similar results
<pre>
#include  &lt;stdio.h&gt; 
#include "scripal/scripalLib.hpp"
int main() {
  std::string text = "find any tests where a test might be testing and tested stuff is the best of the rest";
  std::string source = "Test";
  TFScripal* obj;

  getConfig()->patternNearest = PATTERN_LEVENPLUS_WORD;
  obj = new TFScripal(source, 0.6, MATCH_NEAREST);
  obj->match(text);

  output("pattern Levenshtein plus word\n");
  output("source :'" + source + "'\n");
  output("text   :'" + text + "'\n\n");
  for (size_t i = 0; i < obj->results.positions.size(); ++i) {
    output("rating : " + std::to_string(obj->results.ratings[i]) + " , '" + \
    obj->results.text[i] + "' [" + std::to_string(obj->results.positions[i][0]) + \
    "," + std::to_string(obj->results.positions[i][1]) + "]\n");
  }
  delete obj;
}
</pre>

## class TFScripal methods

<pre>
// ****************************************************************************
// create object for source match
// aSource   - source string
// aEncoding - source encoding 
// ****************************************************************************
TFScripal::TFScripal(const std::string &aSource, int aEncoding = ENC_UTF8);

// ****************************************************************************
// create object for distance matching (nearest or block match)
// aSource    - compare string 
// aDist      - minimum similarity of a result [0..1]: 0 no similarity, 1 equal
// aMatchType - match algorithm (MATCH_NEAREST or MATCH_BLOCK)
// aEncoding  - source encoding
// ****************************************************************************
TFScripal::TFScripal(const std::string &aSource, double aDist, int aMatchType, int aEncoding = ENC_UTF8);
 
// ****************************************************************************
// match object against text
// aText     - string to parse 
// aEncoding - text encoding
// return - true if at least one result occurred
// ***************************************************************************
bool TFScripal::match(const std::string &aText, int aEncoding = ENC_UTF8);
 
// ****************************************************************************
// match object against file
// aFile         - path to file 
// aFileEncoding - encoding of file, ENC_DEFAULT if unknown (byte order mark, else the default
//                 encoding; a file that is not valid UTF-8 is read as Windows-1252)
//                 results.encoding holds the encoding used, results.text and results.tags are in it
// return - true if at least one result occurred
// ****************************************************************************  
bool TFScripal::matchFile(const std::string &aFile, int aFileEncoding = ENC_DEFAULT);

// ****************************************************************************
// match object against text and replace occurrences with given string
// the single result is the modified text 
// aText     - string 
// aReplace  - string to replace with
// aEncoding - text encoding
// return    - true if at least one result occurred
// ****************************************************************************
bool TFScripal::replace(const std::string &aText, const std::string &aReplace, int aEncoding = ENC_UTF8);

// ****************************************************************************
// match object against file and replace occurrences with given string 
// aFileIn       - input file 
// aFileOut      - output file (must be different from input file)
//                 if empty append "_" to aFileIn  (aFileIn_)
// aReplace      - string to replace with 
// aFileEncoding - encoding of file, ENC_DEFAULT if unknown
// return        - true if at least one result occurred
// ****************************************************************************
bool TFScripal::replaceFile(const std::string &aFileIn, const std::string &aFileOut, const std::string &aReplace, int aFileEncoding = ENC_DEFAULT); 

// ****************************************************************************
// match object against text and split text at given matches, results will hold parts
// aText  - string 
// aEncoding - text encoding
// return - true if at least one result occurred
// ****************************************************************************
bool TFScripal::split(const std::string &aText, int aEncoding = ENC_UTF8);   

// ****************************************************************************
// match object against file and split file, results will hold parts
// aFileIn       - input file 
// aFileOut      - output file (must be different from input file)
//                 if empty append "_" to aFileIn  (aFileIn_)
// aFileEncoding - encoding of file, ENC_DEFAULT if unknown
// return        - true if at least one result occurred
// ****************************************************************************
bool TFScripal::splitFile(const std::string &aFileIn, const std::string &aFileOut, int aFileEncoding = ENC_DEFAULT);

// ****************************************************************************
// search for files where the object matches, the results are stored in the object
// aPath         - path to search in
// aDirExtension - file types to search for in directories (default: "*")
// aRecursive    - if true, search all subdirectories
// return        - success (at least one result)
// ****************************************************************************
bool TFScripal::fileSearch(const std::string &aPath, const std::string &aDirExtension, bool aRecursive);

// ****************************************************************************
// show object's result in human readable format, encode as desired 
// aEncoding - encoding of HRF format
// return    - result  
// **************************************************************************** 
std::string resultsToHRF(int aEncoding = ENC_UTF8); 

// ****************************************************************************
// show object's result in CSV format, encode as desired 
// aEncoding - encoding of result
// return    - result  
// **************************************************************************** 
std::string resultsToCSV(int aEncoding = ENC_UTF8);

// ****************************************************************************
// show object's result in JSON format, encode as desired 
// aEncoding - encoding of result
// return    - result  
// **************************************************************************** 
std::string resultsToJSON(int aEncoding = ENC_UTF8); 

// ****************************************************************************
// does the object have a result? 
// return - true in case of result
// ****************************************************************************
bool isResult();

// ****************************************************************************
// is the object a source match?
// ****************************************************************************
bool isSource();

// ****************************************************************************
// is the object a nearest match?
// ****************************************************************************
bool isNearest();

// ****************************************************************************
// is the object a block match?
// ****************************************************************************
bool isBlock();
</pre>

## general library functions

<pre>
// ****************************************************************************
// thread/instance initialization
// aConfigPath  - path to config file, if empty use default
// aEncoding    - encoding of the environment (ENC_DEFAULT: config or locale)
// return       - true on success
// ****************************************************************************
bool initLibrary(const std::string aConfigPath, int aEncoding = ENC_DEFAULT);

// ****************************************************************************
// finalize thread/instance 
// ****************************************************************************
void finalizeLibrary(); 

// ****************************************************************************
// init log system
// aLogChannel - log channel ("stdout", "buffer", "default" (off) or path to file)
// return      - true on success
// ****************************************************************************
bool initLog(const std::string aLogChannel);

// ****************************************************************************
// read main config from file given (declared in scripal/general.hpp)
// aPath - path to file, if empty use default file
// aEncoding  - file encoding 
// ****************************************************************************
void initConfig(const std::string aPath, int aEncoding = ENC_DEFAULT);

// ****************************************************************************
// convert UTF16x string to UTF8 std::string
// aText - UTF16 string in system endianness
// return - UTF8 string for TFScripal
// ****************************************************************************
std::string conv(const std::u16string &aText);

// ****************************************************************************
// convert UTF32x string to UTF8 std::string
// aText - UTF32 string in system endianness
// return - UTF8 string for TFScripal
// ****************************************************************************
std::string conv(const std::u32string &aText);

// ****************************************************************************
// convert wide string to UTF8 std::string
// aText - wide string in system endianness
// return - UTF8 string for TFScripal
// ****************************************************************************
std::string conv(const std::wstring &aText);

// ****************************************************************************
// convert string in given encoding to UTF8 std::string
// aText - string 
// aEncoding - encoding of string
// return - UTF8 string for TFScripal
// ****************************************************************************
std::string conv(const std::string &aText, int aEncoding);

// ****************************************************************************
// convert file encoding 
// aFileIn          - input file 
// aFileOut         - output file 
// aFileEncodingIn  - encoding of file, ENC_DEFAULT if unknown
// aFileEncodingOut - encoding of file, ENC_DEFAULT if unknown
// return - true if successful
// ****************************************************************************
bool fileConvert(const std::string &aFileIn, const std::string &aFileOut, int aFileEncodingIn, int aFileEncodingOut);
</pre>

## Scripal configuration
[see explanation of configuration](/docs/Language.md#configuration) <br>

<pre>

class TFConfig {

bool debugCompile = false;      // compile source with debug option
bool debugRun = false;          // run code with debug option
bool showCode = false;          // show compiled code 
bool measureTime = false;       // if true measure time in milliseconds
bool useEmpty = false;          // use empty results in replace/split operations, true/false
bool translateDigits = false;   // if true translate digits in foreign languages to '0','1'... 
bool verboseResult = false;     // if true, make result verbose
  
char32_t decimalPoint = '.';    // decimal point
char32_t thousandsSep = ',';    // thousands separator
char32_t posSign = '+';         // mathematical plus sign
char32_t negSign = '-';         // mathematical minus sign

int encoding = ENC_DEFAULT;     // encoding of environment, ENC_DEFAULT: detect 
int logEncoding = ENC_DEFAULT;  // encoding used in logs, ENC_DEFAULT: detect  
int maxFileSize = 1000;         // max. size of a file (file search) to load in MB 
                                // unless the file is UTF-8 encoded 
int patternNearest = PATTERN_LEVENPLUS_WORD;   // default pattern for nearest search
int patternBlock = PATTERN_JARO;               // default pattern for block match
int positionType = POS_UTF8;                   // result position type

double likeMin = 0.8;           // minimum similarity of the attribute like without brackets (0..1)
                                // set with getConfig()->set("likeMin", 0.7) or likeMin in JSON

std::string logChannel = "default";     // log channel to use: default (off), stdout, buffer or a file
std::string pdfReader = "pdftotext";    // full path to the PDF parser, default: pdftotext
std::string frmReader = "pandoc";       // full path to the multi-format parser, default: pandoc
std::string appPath = system dependent; // full path to the application data

std::vector<std::string> sentenceEnd =  {".", "!", "?"};    // sentence end 
std::vector<std::string> separators  =  {" ", ".", "!", "?", ",", ";", ":", "/", "(", ")", "[", "]", "{", "}"};                      // word separators to identify words
std::vector<std::string> abbreviations; // abbreviations to distinguish word and end of sentence


// ****************************************************************************
// convert config to JSON format
// aVec - specify names to store or {"all"} for entire config
// return - config as JSON
// ****************************************************************************
std::string TFConfig::toJSON(std::vector<std::string> aVec);

// ****************************************************************************
// read config from JSON format (also only parts)
// aJSON - config as JSON
// return - true if valid JSON 
// ****************************************************************************
bool TFConfig::fromJSON(const std::string &aJSON);

// ****************************************************************************
// set the number format (decimalPoint, thousandsSep) of a language
// aLocale - 'de', 'de-CH', 'de_DE.UTF-8', 'C'; "" = locale of the environment
//           (languages: /docs/Language.md#number-formats-of-languages-locale)
// return  - true if the locale is known, else false and an error (format not changed)
// example - getConfig()->setLocale("de"): '1.234,5' is read as 1234.5
// ****************************************************************************
bool TFConfig::setLocale(const std::string &aLocale);

// ****************************************************************************
// store config in given file 
// aFile   - file name
// return  - true on success
// ****************************************************************************
bool TFConfig::store(const std::string &aFile);

// ****************************************************************************
// restore config from given file
// aFile   - file name
// return  - true on success
// ****************************************************************************
bool TFConfig::restore(const std::string &aFile);

};
</pre>

## Scripal templates
[see explanation of templates](/docs/Language.md#templates) <br>

<pre>
class TFTemplate {

// ****************************************************************************
// get a template by name
// aName - template name
// return source (empty if not found)
// ****************************************************************************
std::string get(const std::string &aName);
 
// ****************************************************************************
// add or replace a template 
// aName   - template name
// aSource - template source
// return  - true on success
// ****************************************************************************
bool set(const std::string &aName, const std::string &aSource);  

// ****************************************************************************
// delete a template 
// aName - template name
// return - true on success
// ****************************************************************************
bool clear(const std::string &aName);                             

// ****************************************************************************
// erase all templates 
// ****************************************************************************
void reset();      

// ****************************************************************************
// store templates in given file
// aFile   - file name
// return  - true on success
// ****************************************************************************
bool store(const std::string &aFile); 

// ****************************************************************************
// restore templates from given file
// aFile   - file name
// return  - true on success
// ****************************************************************************
bool restore(const std::string &aFile);

// ****************************************************************************
// convert templates to JSON format
// aVec - specify names to store or {"all"} for all templates
// return - templates as JSON
// ****************************************************************************
std::string toJSON(std::vector<std::string> aVec);

// ****************************************************************************
// read templates from JSON format (also only parts)
// aJSON - templates as JSON
// return - true if valid JSON
// ****************************************************************************
bool fromJSON(const std::string &aJSON);

}
</pre>
