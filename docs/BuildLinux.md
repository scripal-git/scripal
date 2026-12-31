# Building Scripal (Linux)

## toolchain essentials 

Most Linux distros have a preinstalled toolchain. If not,

install the **build-essential** package (Ubuntu, Debian) or the **gcc, g++, make** packages separately.

## Git

install Git: [https://git-scm.com/downloads/linux](https://git-scm.com/downloads/linux)

or use the package 'git' of your Linux distro

## CMake

install CMake: [https://cmake.org/download/](https://cmake.org/download/) 

or use the package 'cmake' of your Linux distro

## build script 

To install the Poco libraries and Scripal, you can run the bash script **buildLinux.sh**<br>
download the script from: [https://github.com/scripal-git/scripal/blob/main/ship/buildLinux.sh](https://github.com/scripal-git/scripal/blob/main/ship/buildLinux.sh) <br>

copy **buildLinux.sh** into the directory where Scripal and the Poco libraries should be installed (recommended: '/opt') and run it there<br>

## or follow the next steps 

## Poco C++ libraries (minimum version 1.11.0 required)

Static and dynamic versions are needed.<br>
The Poco team strongly recommends building the libraries yourself instead of using prebuilt packages.

In a console/terminal (Scripal is tested with Poco 1.14.1, also used by buildLinux.sh and the Windows build):
<pre>
git clone -b poco-1.14.1-release https://github.com/pocoproject/poco.git
</pre>

**Notice for special use cases (skip for default builds and continue with building Poco):**<br>
To link Poco statically into the Scripal libraries, for easier distribution on many AMD64 systems, build Poco as position independent code.
In the file poco/CMakeLists.txt, add the setting for position independent code (-fPIC or -fpic)<br>
The line to insert near the beginning of the file is **set(CMAKE_POSITION_INDEPENDENT_CODE ON)**, for example: 
<pre>
set(PROJECT_VERSION${CPACK_PACKAGE_VERSION_MAJOR}.${CPACK_PACKAGE_VERSION_MINOR}.${CPACK_PACKAGE_VERSION_PATCH})
set(RELEASE_NAME "Unstable-trunk")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
</pre>
The Scripal targets scripal, a_scripal and so_scripal link Poco statically and need this position independent Poco build.<br>
The Scripal targets scripal_d, a_scripal_d and so_scripal_d link the installed dynamic Poco libraries and are used for standard builds.

**Now build the Poco libraries:**
<pre>
cd poco
rm -rf build

# build Poco dynamic 
cmake -H./ -B./build -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON -DENABLE_TESTS=OFF -DENABLE_SEVENZIP=ON -DENABLE_NETSSL=OFF -DENABLE_CRYPTO=OFF -DENABLE_JWT=OFF -DENABLE_NET=OFF -DENABLE_DATA=OFF -DENABLE_DATA_MYSQL=OFF -DENABLE_DATA_SQLITE=OFF -DENABLE_DATA_POSTGRESQL=OFF -DENABLE_DATA_ODBC=OFF -DENABLE_MONGODB=OFF -DENABLE_REDIS=OFF -DENABLE_APACHECONNECTOR=OFF -DENABLE_ENCODINGS=ON -DENABLE_JSON=ON -DENABLE_ZIP=ON  -DENABLE_XML=ON          
cmake --build ./build
sudo cmake --install ./build
sudo ldconfig

# build Poco static
cmake -H./ -B./build -DBUILD_SHARED_LIBS=OFF -DENABLE_TESTS=OFF -DENABLE_SEVENZIP=ON -DENABLE_NETSSL=OFF -DENABLE_CRYPTO=OFF -DENABLE_JWT=OFF -DENABLE_NET=OFF -DENABLE_DATA=OFF -DENABLE_DATA_MYSQL=OFF -DENABLE_DATA_SQLITE=OFF -DENABLE_DATA_POSTGRESQL=OFF -DENABLE_DATA_ODBC=OFF -DENABLE_MONGODB=OFF -DENABLE_REDIS=OFF -DENABLE_APACHECONNECTOR=OFF -DENABLE_ENCODINGS=ON -DENABLE_JSON=ON -DENABLE_ZIP=ON -DENABLE_XML=ON           
cmake --build ./build
sudo cmake --install ./build
sudo ldconfig
</pre>

## Scripal

<pre>
git clone -b main https://github.com/scripal-git/scripal.git
</pre>

Switch to the Scripal build directory cmake-build: 
<pre>
cd scripal/cmake-build
</pre>

then run 

<pre>
cmake .
cmake --build . --target scripal_d a_scripal_d so_scripal_d 
sudo cmake --install . 
sudo ldconfig
</pre>

To build the targets that link Poco statically (needs the position independent Poco build above):
<pre>
cmake --build . --target scripal a_scripal so_scripal 
</pre>

Both variants write the same files (scripal, libscripal.so, libscripal.a). A plain 'cmake --build .' builds only scripal, a_scripal and so_scripal; the *_d targets must be named. When switching between the variants, run 'cmake --build . --target clean' first, otherwise files last built by the other variant are not relinked.

To switch between release and debug configurations, use instead of the standard configuration with 'cmake .'

<pre>
cmake -S . -B ./ -D CMAKE_BUILD_TYPE=Debug
</pre>

or 

<pre>
cmake -S . -B ./ -D CMAKE_BUILD_TYPE=Release
</pre>

To clean the entire project build:<br>
<pre>
cd scripal/cmake-build
cmake --build . --target clean
</pre>

Files are stored in: <br>
headers : **/usr/include/scripal**<br>
binary  : **./scripal** (the scripal folder; it is not installed)<br>
shared library : **/usr/lib/scripal**<br>
static library : **/usr/local/lib**<br>

## VS Code

The repository contains no VS Code settings. CMakeLists.txt is in cmake-build, not in the top folder, so the CMake Tools extension needs to be told where it is. Add to **.vscode/settings.json** in the scripal folder:

<pre>
{
  "cmake.sourceDirectory": "${workspaceFolder}/cmake-build",
  "cmake.buildDirectory": "${workspaceFolder}/cmake-build"
}
</pre>

Then select the variant **Release** (status bar, or "CMake: Select Variant"). The extension then builds in cmake-build like the commands above; with the variant Debug it would change the same build to a debug build.

To debug with gdb without touching the release build, build a debug version in a separate folder. The binary is written to **cmake-build/scripal** (one level above the build folder), the release binary **./scripal** stays as it is:

<pre>
cmake -S cmake-build -B cmake-build/debug -D CMAKE_BUILD_TYPE=Debug
cmake --build cmake-build/debug --target scripal
</pre>

In **.vscode/launch.json** use **${workspaceFolder}/cmake-build/scripal** as "program".
