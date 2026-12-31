# Building Scripal (Windows)

## toolchain essentials 

Install Visual Studio with C++ support: [https://visualstudio.microsoft.com/downloads/](https://visualstudio.microsoft.com/downloads/)

## Git

Install Git: [https://git-scm.com/downloads/win](https://git-scm.com/downloads/win)

## Prepare Scripal

Scripal application:

In a terminal, clone the Scripal repository:
<pre>
git clone -b main https://github.com/scripal-git/scripal.git
</pre>
Make sure that the system path contains the directory holding **git.exe**. 

## Poco C++ libraries (minimum version 1.11.0 required)

In a terminal, clone the Poco repository (Scripal is tested with Poco 1.14.1):
<pre>
git clone -b poco-1.14.1-release https://github.com/pocoproject/poco.git
</pre>

If you are already using Poco, the following libraries are needed:

**PocoFoundation, PocoEncodings, PocoUtil, PocoJSON, PocoXML, PocoZip**

We recommend building the Poco libraries with the Visual Studio solution supplied in the Scripal project.<br>
(see below)

For more information on building Poco, see:
[https://docs.pocoproject.org/current/99150-WindowsPlatformNotes.html](https://docs.pocoproject.org/current/99150-WindowsPlatformNotes.html)

## Scripal
To build Poco for Scripal, first set the environment variable POCO_BASE to the full path of your Poco folder (see above),
for example in PowerShell:
<pre>
[Environment]::SetEnvironmentVariable("POCO_BASE", "XXX_PATH_XXX", "User")
</pre>

Then open the solution **win\Poco4Scripal.sln** in the Scripal repository and build the release or debug version. Select the dynamic and static builds.  
Scripal only runs on x64 and x86. 

To build Scripal, open the Visual Studio solution **\win\scripal.sln**.<br>
Select the debug or release version and the static or dynamic build type.

The solution holds 3 projects: <br>
**scripal-cli**: builds the Scripal console tool scripal.exe in **win\x64\Debug\cli** or **win\x64\Release\cli**<br> 
**scripal-dll**: builds the Scripal DLL in **win\x64\Debug\dll** or **win\x64\Release\dll**<br> 
**scripal-lib**: builds the static library scripal.lib in **win\x64\Debug\lib** or **win\x64\Release\lib**<br> 


