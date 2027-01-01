# Scripal: Starting in Python3 (minimum version 3.8)

Earlier Python versions are not supported, Python3 should be at least 3.8.1. Scripal is most efficient with UTF-8 as the base encoding in Python3.
Check the default encoding by calling **locale.getpreferredencoding()**,
or set **PYTHONUTF8=1** to force UTF-8.
Other encodings cause some performance overhead.

## Installation

[prerequisites](/docs/InstallPrerequisites.md) <br>

### ready-to-use packages and module 

[install packages](/docs/InstallPackage.md) <br>

### Python module
Scripal uses ctypes [https://docs.python.org/3/library/ctypes.html](https://docs.python.org/3/library/ctypes.html), which is part of the Python standard library. <br>

The Python Scripal module is [scripal.py](/wrapper/python/scripal.py). It is not available on pip and consists of only one file. <br>
See how to use Scripal in Python in [test.py](/wrapper/python/test.py) <br>
Make sure to give the correct path to the Scripal shared library when calling **scripal.baseInit(path)**: under Linux the absolute path of libscripal.so (empty: /usr/lib/scripal/libscripal.so or /usr/lib64/scripal/libscripal.so), under Windows the folder holding scripal.dll (empty: the current directory).
The function must be called once to initialize the library. <br>
Every thread must call **scripal.libInit(config, encoding)** with the full path of the config file (empty string for the default) and the encoding of the OS environment. **scripal.ENC_DEFAULT** selects the default.  
 

## run a Python test program 
<pre>
import os
import sys
import scripal
if sys.platform == "linux":
  lpath = ""
if sys.platform == "win32":  
  cwd = os.getcwd()
  lpath = cwd + "\\..\\..\\win\\x64\\Release\\dll"

scripal.baseInit(lpath)
scripal.libInit("", scripal.ENC_UTF8)

obj = scripal.TFScripal("source", "match find(bow 'a'); ifMatch matchEnd find(eow); loop;")
result = obj.match("Find the words apple, ape and award.")
print ("source match result: ", result , " , no. of results: " , obj.getResultSize())
for i in range(0, obj.results.size()):
  print(obj.results.text[i], obj.results.positions[i])
</pre>

## number formats of other languages
By default numbers are read in the English format (1,234.5). For texts in another format set the locale, for example German (1.234,5):
<pre>
scripal.config.setLocale("de")   # raises ValueError for an unknown locale
</pre>
or put it in the first line of the pattern: **% = { "locale": "de" }**. All languages: [number formats of languages](/docs/Language.md#number-formats-of-languages-locale) <br>

for more information see [matching with Scripal](/docs/IntroMatching.md) and [library](/docs/LibraryBase.md) 





