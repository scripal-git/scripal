# Scripal: Starting in C#

## Installation

[prerequisites](/docs/InstallPrerequisites.md)<br>

### build from source (or skip to the ready-to-use packages) 

[build Scripal under Linux](/docs/BuildLinux.md) <br>
[build Scripal under Windows](/docs/BuildWindows.md) <br>

### ready-to-use packages  

[install packages](/docs/InstallPackage.md) <br>

### C# module

To use Scripal with C#, you need the C/C++ library scripal.dll and the C# wrapper for it.<br>
The Scripal repository contains the solution **\scripal\wrapper\cs\ScripalWrapper.sln** with the C# wrapper and an example project.<br>
Reference the project **ScripalWrapper.csproj** in your own C# project, and put **scripal.dll** in the execution directory.
 
## run a C# test program

C# example 

<pre>
using ScripalWrapper;  // the namespace of the C# wrapper (ScripalWrapper.csproj)

Scripal.baseInit(Environment.CurrentDirectory);
Scripal.libInit("", Scripal.ENC_UTF8);

// using: the native object is deleted (Dispose) when obj goes out of scope
using ScripalWrapper.TFScripal obj = new ScripalWrapper.TFScripal("source", "match find(bow 'a'); ifMatch matchEnd find(eow); loop;");
var result = obj.match("Find the words apple, ape and award.");
Console.WriteLine("source match result: " + result + " , no. of results: " + obj.getResultSize());

for (int i = 0; i < obj.results.size(); i++)
{
    Console.WriteLine(obj.results.text[i] + "; position:" + obj.results.positions[i][0] + "-" +  obj.results.positions[i][1]);
}

Console.ReadKey();
</pre>


**TFScripal** objects hold native memory: release them with **Dispose()** or a **using** statement, on the thread that created them
(the library keeps its objects per thread, so the garbage collector cannot release them).<br>

## number formats of other languages
By default numbers are read in the English format (1,234.5). For texts in another format set the locale, for example German (1.234,5):
<pre>
Scripal.config.setLocale("de");   // throws ArgumentException for an unknown locale
</pre>
or put it in the first line of the pattern: **% = { "locale": "de" }**. All languages: [number formats of languages](/docs/Language.md#number-formats-of-languages-locale) <br>

For more information see [matching with Scripal](/docs/IntroMatching.md) and [library](/docs/LibraryBase.md) <br>





