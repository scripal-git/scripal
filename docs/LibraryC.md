# Scripal: C library, low-level interface

## using the library under Linux

Include **scripal/interface.hpp** in your code and link against the Scripal library. The header declares the functions with extern "C", so compile your program as C++.

## initialization and threads
Scripal is thread-safe. Every new process or thread that attaches or loads the library must call 
libInitC() (C programs) or libInit(). <br>
All functions that return buffers allocate the necessary memory and return the length.<br> 
Example:<br>
**void getVersion(const char\*\* aVersion, int\* aVersionLen)**<br>
Let the pointer point to NULL on the first call; you can then reuse it for many calls.

The memory returned in **\*aVersion** is handled by an internal buffer and must be freed with **deletePtr(\*aVersion)**!  

Example for g++ (the packages install the library in /usr/lib/scripal, /usr/lib64/scripal on Fedora/RedHat): <br>
g++ ./main.cpp -o ./main -L/usr/lib/scripal -Wl,-rpath,/usr/lib/scripal -lscripal

<pre>
// ****************************************************************************
// main initialization, call once for the library
// ****************************************************************************
void baseInit();

// ****************************************************************************
// main finalization
// ****************************************************************************
void baseFinalize();

// ****************************************************************************
// initialize library in thread
// aConfigPath, aConfigPathLen - path to config file, if empty use default
// aEncoding                   - encoding used
// ****************************************************************************
void libInit(const char* aConfigPath, int aConfigPathLen, int aEncoding);

// ****************************************************************************
// initialize library in thread/process (C programs)
// aConfigPath, aConfigPathLen - path to config file, if empty use default
// aEncoding                   - encoding used
// ****************************************************************************
void libInitC(const char* aConfigPath, int aConfigPathLen, int aEncoding);

// ****************************************************************************
// finalize library in thread
// ****************************************************************************
void libFinalize();

// ****************************************************************************
// initialize log system
// aLogChannel, aLogChannelLen  - log channel ("stdout", "buffer" or path to file)
// ****************************************************************************
void logInit(const char*  aLogChannel, int  aLogChannelLen);

// ****************************************************************************
// get log buffer
// aLogBuf, aLogBufLen  - contents of log buffer
// ****************************************************************************
void getLogBuf(const char** aLogBuf, int* aLogBufLen);

// ****************************************************************************
// clear log buffer
// ****************************************************************************
void clearLogBuf();

// ****************************************************************************
// print text on stdout
// aText, aTextLen - text in foreign encoding
// aEncoding - aText's encoding
// ****************************************************************************
void printText(const char* aText, int aTextLen, int aEncoding);

// ****************************************************************************
// delete char buffer owned by Scripal
// aPtr - buffer to free
// ****************************************************************************
void deletePtr(const char* aPtr);

// ****************************************************************************
// get last error message
// aError, aErrorLen - error (empty if none)
// ****************************************************************************
void getErrMsg(const char** aError, int* aErrorLen);

// ****************************************************************************
// get last explicit error
// aError, aErrorLen - error (empty if none)
// ****************************************************************************
void getErrExp(const char** aError, int* aErrorLen);

// ****************************************************************************
// get last error byte position in the original encoded text
// return - byte position
// ****************************************************************************
int getErrPos();

// ****************************************************************************
// clear last error 
// ****************************************************************************
void clearErr();

// ****************************************************************************
// get library version
// aVersion, aVersionLen - version
// ****************************************************************************
void getVersion(const char** aVersion, int* aVersionLen);

// ****************************************************************************
// set encoding of interface for current thread
// aEncoding - encoding ENC_xxx, set ENC_DEFAULT to use locale's encoding
// ****************************************************************************
void setEncoding(int aEncoding);

// ****************************************************************************
// create new Scripal object from code, if an error occurs no object is created
//   and the object ID is -1
// aSource, aSourceLen - source
// return object ID or -1, may set error
// ****************************************************************************
int newCodeObj(const char* aSource, int aSourceLen);

// ****************************************************************************
// create new Scripal object for nearest string match
// aSource, aSourceLen - source to look for
// aMax    - minimum similarity of a result (0..1, 1.0 = perfect match)
// return object ID or -1, may set error
// ****************************************************************************
int newNearestObj(const char* aSource, int aSourceLen, double aMax);

// ****************************************************************************
// create new Scripal object for block string match
// aSource, aSourceLen - source to look for
// aMax    - minimum similarity of a result (0..1, 1.0 = perfect match)
// return object ID or -1, may set error
// ****************************************************************************
int newBlockObj(const char* aSource, int aSourceLen, double aMax);

// ****************************************************************************
// delete Scripal object
// aObjID - object ID
// ****************************************************************************
void deleteObj(int aObjID);

// ****************************************************************************
// match object against text
// aObjID          - Scripal object ID
// aText,aTextLen  - text 
// return - true if at least one result occurred
// ****************************************************************************
bool match(int aObjID, const char* aText, int aTextLen);

// ****************************************************************************
// match object against file
// aObjID          - Scripal object ID
// aFile,aFileLen  - name of file
// aFileEncoding   - encoding of file, ENC_DEFAULT if unknown
// return - true if at least one result occurred
// ****************************************************************************
bool matchFile(int aObjID, const char* aFile, int aFileLen, int aFileEncoding);

// ****************************************************************************
// match object against text and replace occurrences
// aObjID                   - Scripal object ID
// aText,aTextLen           - text 
// aReplace,aReplaceLen     - replacement 
// return - true if at least one result occurred, result[0] is the replaced text
// ****************************************************************************
bool replace(int aObjID, const char* aText, int aTextLen, const char* aReplace, int aReplaceLen);

// ****************************************************************************
// match object against file and replace occurrences
// aObjID                    - Scripal object ID
// aFileIn, aFileInLen       - source file 
// aFileOut,aFileOutLen      - output file (empty: aFileIn + '_')
// aReplace, aReplaceLen     - replacement 
// aFileEncoding - encoding of file, ENC_DEFAULT if unknown
// return - true if at least one result occurred
// ****************************************************************************
bool replaceFile(int aObjID, const char* aFileIn, int aFileInLen, const char* aFileOut, int aFileOutLen, const char* aReplace, int aReplaceLen, int aFileEncoding); 

// ****************************************************************************
// split text
// aObjID                 - Scripal object ID
// aText,aTextLen         - text 
// return - true if at least one result, result[x] are the parts of the text
// ***************************************************************************
bool split(int aObjID, const char* aText, int aTextLen);

// ****************************************************************************
// split file
// aObjID                - Scripal object ID
// aFileIn,aFileInLen    - source file 
// aFileOut,aFileOutLen  - output file (empty: aFileIn + '_', must differ from aFileIn)
// aFileEncoding - encoding of file, ENC_DEFAULT if unknown
// return - true if at least one result occurred
// ****************************************************************************
bool splitFile(int aObjID, const char* aFileIn, int aFileInLen, const char* aFileOut, int aFileOutLen, int aFileEncoding);

// ****************************************************************************
// search in files, the results are stored in the object
// aObjID                          - Scripal object ID
// aPath, aPathLen                 - path to search    
// aDirExtension,aDirExtensionLen  - file types to search for in directories (default: "*")
// aRecursive                      - if true, recurse through directories
// return - true if at least one result occurred
// ****************************************************************************
bool searchFiles(int aObjID, const char* aPath, int aPathLen, const char* aDirExtension, int aDirExtensionLen , bool aRecursive);

// ****************************************************************************
// convert a file to another encoding (since version 1.0.12)
// aFileIn,aFileInLen    - source file 
// aFileOut,aFileOutLen  - output file (must differ from aFileIn)
// aFileEncodingIn       - encoding of the source file, ENC_DEFAULT: from its BOM or the config's encoding
// aFileEncodingOut      - encoding of the output file, no BOM is written
// return - true on success
// ****************************************************************************
bool fileConvert(const char* aFileIn, int aFileInLen, const char* aFileOut, int aFileOutLen, int aFileEncodingIn, int aFileEncodingOut);

// ****************************************************************************
// get object result size
// aObjID     - Scripal object ID 
// return     - number of results
// ****************************************************************************
int getResultSize(int aObjID);

// ****************************************************************************
// get object result specs
// aObjID        - Scripal object ID 
// aIndex        - result index  
// aEncoding     - encoding
// aMatchType    - match type
// aPositionType - position type
// return        - true if result exists
// ****************************************************************************
bool getResultSpecs(int aObjID, int aIndex, int* aEncoding, int* aMatchType, int* aPositionType);

// ****************************************************************************
// get object result string
// aObjID               - Scripal object ID
// aIndex               - result index  
// aResult, aResultLen  - result in the interface encoding (also for files in other encodings)
// return     - true if result exists
// ****************************************************************************
bool getResultStr(int aObjID, int aIndex, const char** aResult, int* aResultLen);

// ****************************************************************************
// get object result filename
// aObjID               - Scripal object ID
// aIndex               - result index  
// aResult, aResultLen  - result
// return     - true if result exists
// ****************************************************************************
bool getResultFileName(int aObjID, int aIndex, const char** aResult, int* aResultLen);

// ****************************************************************************
// get object result tag
// aObjID               - Scripal object ID
// aIndex               - result index  
// aResult, aResultLen  - tag in the interface encoding
// return     - true if result exists
// ****************************************************************************
bool getResultTag(int aObjID, int aIndex, const char** aResult, int* aResultLen);

// ****************************************************************************
// get object result position (type set by config value positionType)
// aObjID     - Scripal object ID
// aIndex     - result index  
// aPosStart  - position start
// aPosEnd    - position end
// return     - true if result exists 
// ****************************************************************************
bool getResultPos(int aObjID, int aIndex, int* aPosStart, int* aPosEnd);

// ****************************************************************************
// get object result rating (block and nearest)
// aObjID     - Scripal object ID
// aIndex     - result index  
// aRating    - rating 0..1 
// return     - true if result exists 
// ****************************************************************************
bool getResultRating(int aObjID, int aIndex, double* aRating);

// ****************************************************************************
// get result as JSON string
// aObjID                 - Scripal object ID
// aResult, aResultLen    - result  
// return                 - true if result exists
// ***************************************************************************
bool getResultJSON(int aObjID, const char** aResult, int* aResultLen);

// ****************************************************************************
// get result as CSV string
// aObjID                 - Scripal object ID
// aResult, aResultLen    - result 
// return                 - true if result exists
// ***************************************************************************
bool getResultCSV(int aObjID, const char** aResult, int* aResultLen);

// ****************************************************************************
// get result as string in human readable format
// aObjID                 - Scripal object ID
// aResult, aResultLen    - result 
// return                 - true if result exists
// ***************************************************************************
bool getResultHRF(int aObjID, const char** aResult, int* aResultLen);

// ****************************************************************************  
// set the number format (decimalPoint, thousandsSep) of a language in the config of the thread
// aLoc, aLocLen - locale: 'de', 'de-CH', 'de_DE.UTF-8', 'C'; "" = locale of the environment
//                 (languages: /docs/Language.md#number-formats-of-languages-locale)
// return        - true if the locale is known, else false and an error (format not changed)
// example       - configSetLocale("de", 2): '1.234,5' is read as 1234.5
// ****************************************************************************
bool configSetLocale(const char* aLoc, int aLocLen);

// ****************************************************************************  
// get/set boolean key in config, aKey, aKeyLen: key aValue: value to set
// ****************************************************************************  
bool configGetBool(const char* aKey, int aKeyLen, bool* aValue);

bool configSetBool(const char* aKey, int aKeyLen, bool aValue);

// ****************************************************************************  
// get/set character key in config, aKey, aKeyLen: key aValue: value to set
// ****************************************************************************  
bool configGetChar(const char* aKey, int aKeyLen, char32_t* aValue);

bool configSetChar(const char* aKey, int aKeyLen, char32_t aValue);

// ****************************************************************************  
// get/set integer key in config, aKey, aKeyLen: key,  aValue: value to set
// ****************************************************************************  
bool configGetInt(const char* aKey, int aKeyLen, int* aValue);

bool configSetInt(const char* aKey, int aKeyLen, int aValue);

// ****************************************************************************  
// get/set string key in config, aKey, aKeyLen: key aValue, aValueLen: value to set
// ****************************************************************************  
bool configGetStr(const char* aKey, int aKeyLen, const char** aValue, int* aValueLen);

bool configSetStr(const char* aKey, int aKeyLen, const char* aValue, int aValueLen);

// ****************************************************************************
// get string from config vector, aKey,aKeyLen: key name, aIndex: index
// aValue,aValueLen: value to get
// ****************************************************************************
bool configGetPart(const char* aKey, int aKeyLen, int aIndex, const char** aValue, int* aValueLen);

// ****************************************************************************
// add string to config vector, aKey,aKeyLen: key name, aValue,aValueLen: value to add
// ****************************************************************************
bool configAddPart(const char* aKey, int aKeyLen, const char* aValue, int aValueLen);

// ****************************************************************************
// clear vector in config, aKey, aKeyLen: key 
// ****************************************************************************
bool configClear(const char* aKey, int aKeyLen);

// ****************************************************************************
// config as JSON string,  aValue,aValueLen: JSON string
// ****************************************************************************
bool configToJSON( const char** aValue, int* aValueLen);

// ****************************************************************************
// parts of config as JSON string
// aValue,aValueLen: JSON string
// aNames, aNameLen : list of config values, separated by ','
// ****************************************************************************
bool configToJSONVal( const char** aValue, int* aValueLen, const char* aNames, int aNamesLen);

// ****************************************************************************
// get config from JSON string,  aValue,aValueLen: JSON string
// ****************************************************************************
bool configFromJSON(const char* aValue, int aValueLen);

// ****************************************************************************
// store config in given file, aFile, aFileLen - path to file
// ****************************************************************************
bool configStore(const char* aFile, int aFileLen);

// ****************************************************************************
// restore config from given file, aFile, aFileLen - path to file
// ****************************************************************************
bool configRestore(const char* aFile, int aFileLen);

// ****************************************************************************
// store templates in given file, aFile, aFileLen - path to file
// ****************************************************************************
bool templateStore(const char* aFile, int aFileLen);

// ****************************************************************************
// restore templates from given file, aFile, aFileLen - path to file
// ****************************************************************************
bool templateRestore(const char* aFile, int aFileLen);

// ****************************************************************************
// set template source with given name, aName, aNamelen - name of template
// aSource, aSourceLen - template source
// ****************************************************************************
bool templateSet(const char* aName, int aNameLen, const char* aSource, int aSourceLen);

// ****************************************************************************
// clear template with given name, aName, aNamelen - name of template
// ****************************************************************************
bool templateClear(const char* aName, int aNameLen);

// ****************************************************************************
// clear all templates
// ****************************************************************************
void templateReset();

// ****************************************************************************
// find template with given name, aName, aNamelen - name of template
// aSource, aSourceLen - template source
// ****************************************************************************
bool templateGet(const char* aName, int aNameLen, const char** aSource, int* aSourceLen);

// ****************************************************************************
// all templates as JSON string,  aValue,aValueLen: JSON string
// ****************************************************************************
bool templatesToJSON( const char** aValue, int* aValueLen);

// ****************************************************************************
// some parts of templates as JSON string
// aValue,aValueLen: JSON string
// aNames, aNameLen : list of template names, separated by ','  
// ****************************************************************************
bool templatesToJSONVal( const char** aValue, int* aValueLen, const char* aNames, int aNamesLen);

// ****************************************************************************
// get templates from JSON string,  aValue,aValueLen: JSON string
// ****************************************************************************
bool templatesFromJSON(const char* aValue, int aValueLen);

</pre>
