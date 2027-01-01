# Scripal: Starting in C++

## Installation

[prerequisites](/docs/InstallPrerequisites.md)<br>

### build from source (or skip to the ready-to-use packages) 

[build Scripal under Linux](/docs/BuildLinux.md) <br>
[build Scripal under Windows](/docs/BuildWindows.md) <br>

### ready-to-use packages  

[install packages](/docs/InstallPackage.md) <br>

### C++ module
See how to use Scripal in C++ in [main.cpp](/wrapper/c++/main.cpp). <br>
Every thread must call **initLibrary(config, encoding)** with the full path of the config file (empty for the default) and the encoding of the OS environment. **ENC_DEFAULT** selects the default. 
For compile options see below.
 
## run a C++ test program

C++ example main.cpp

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

Compile and link against the Scripal library using g++ or Microsoft MSVC; other compilers have not been tested.
The compiler must support at least C++17.

Build the example using g++ (the packages install the headers in /usr/include/scripal and the library in /usr/lib/scripal, /usr/lib64/scripal on Fedora/RedHat): 

<pre>
g++ -c main.cpp -std=c++17 -Wall -o main.cpp.o
g++ -o scripalTest main.cpp.o -L/usr/lib/scripal -Wl,-rpath,/usr/lib/scripal -lscripal 
</pre>

Running scripalTest should print something like:

<pre>
version: 1.0.11

results: 1 , '235'  position: 6, 8
</pre>

Also see the Visual Studio Code (Linux) and Visual Studio (Windows) projects in ./wrapper/c++.<br>

**under Windows**:<br>
To tell Scripal about your Poco build, open the Developer PowerShell in Visual Studio and execute
<pre>
[Environment]::SetEnvironmentVariable("POCO_BASE", "XXX_PATH_XXX", "User")
</pre>
where XXX_PATH_XXX is the full path to your Poco folder. 

For more information see [matching with Scripal](/docs/IntroMatching.md) and [C++ library](/docs/LibraryCPP.md).<br>





