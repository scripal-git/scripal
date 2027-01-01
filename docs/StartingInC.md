# Scripal: Starting in C

## Installation

[prerequisites](/docs/InstallPrerequisites.md) <br>

### ready-to-use packages  

[install packages](/docs/InstallPackage.md) <br>

### C module

See how to use Scripal in C in [main.cpp](/wrapper/c/main.cpp). <br>
Every thread must call **libInitC(config, configLen, encoding)** with the full path of the config file (empty for the default) and the encoding of the OS environment. **SCRIPAL_ENC_DEFAULT** selects the default.<br> 
The header interface.hpp declares the functions with extern "C", so compile your program as C++ (g++, or MSVC with /TP); the library itself is called through plain C functions.<br>
For compile options see below.<br>
All functions that return results in char** parameters allocate and reallocate the necessary memory. Pass a pointer to NULL on the first call.<br>

Example:<br> 
**bool getResultStr(int aObjID, int aIndex, const char\*\* aResult, int\* aResultLen);** <br>
takes **aResult** as a parameter and sets a pointer to the allocated memory in the reference.
The length of the result is returned in aResultLen.<br>
Let **char\*\* aResult** point to NULL on the first call. To free the memory, use **deletePtr(aResult)**.<br>
All memory is handled by internal buffers in the Scripal library; calling **free(aResult)** instead would cause memory leaks!
Always use **deletePtr()** instead of **free()** for memory returned in char** pointers!<br>
C programs must call **libInitC()**, not **libInit()**, so that the same pointer is reused for memory reallocation.

## run a C test program

C example main.cpp

<pre>
#include &lt;stdio.h&gt;
#include &lt;string.h&gt;
#include "scripal/interface.hpp"

int main(int argc, char **argv) {
  libInitC("", 0, SCRIPAL_ENC_UTF8);

  const char* result = NULL;
  const char* source = NULL;
  const char* text = NULL;

  int resultLen;
  int objID, posStart, posEnd;

  // basic methods
  clearErr();
  getVersion(&result, &resultLen);
  printf("Version: %s\n\n", result);

  // matches
  source = "match find(bow 'a'); ifMatch matchEnd find(eow); loop;";
  text = "Find the words apple, ape and award.";
  objID = newCodeObj(source, strlen(source));

  if (match(objID, text, strlen(text))) {
    printf("source match result: true, no. of results: %d\n" , getResultSize(objID));
    for (int i = 0; i < getResultSize(objID); ++i) {
      getResultStr(objID, i, &result, &resultLen);
      getResultPos(objID, i, &posStart, &posEnd);
      printf("'%s', [%d, %d]\n", result, posStart, posEnd);
    }
  }
  printf("\n\n");
  deleteObj(objID);
  deletePtr(result);
}  
</pre>

Compile and link against the Scripal library using g++ or Microsoft MSVC; other compilers have not been tested.

Build the example using g++ (the packages install the headers in /usr/include/scripal and the library in /usr/lib/scripal, /usr/lib64/scripal on Fedora/RedHat): 

<pre>
g++ main.cpp -Wall -o scripalTest -L/usr/lib/scripal -Wl,-rpath,/usr/lib/scripal -lscripal
</pre>

Running scripalTest should print something like:

<pre>
Version: 1.0.12

source match result: true, no. of results: 4
'apple', [15, 19]
'ape', [22, 24]
'and', [26, 28]
'award', [30, 34]
</pre>

Also see the Visual Studio Code (Linux) and Visual Studio (Windows) projects in ./wrapper/c.

**under Windows**:<br>
To tell Scripal about your Poco build, open the Developer PowerShell in Visual Studio and execute
<pre>
[Environment]::SetEnvironmentVariable("POCO_BASE", "XXX_PATH_XXX", "User")
</pre>
where XXX_PATH_XXX is the full path to your Poco folder.

For more information see [matching with Scripal](/docs/IntroMatching.md) and [C library](/docs/LibraryC.md).
<br>


