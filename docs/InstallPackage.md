# Packages for Linux distros and MS Windows, language support

## packages

### Ubuntu (AMD64, latest versions)
install deb package:  [https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripal.ubuntu_1.0.9_amd64.deb](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripal.ubuntu_1.0.9_amd64.deb) <br>
headers are installed in **/usr/include/scripal**, the binary in **/usr/bin**, the libraries and other files in **/usr/lib/scripal**<br>
the config file is created in **~/.config/scripal** when the program or library is first started 

### Debian (AMD64, latest versions)
install deb package:  [https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripal.debian_1.0.9_amd64.deb](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripal.debian_1.0.9_amd64.deb) <br>
headers are installed in **/usr/include/scripal**, the binary in **/usr/bin**, the libraries and other files in **/usr/lib/scripal**<br>
the config file is created in **~/.config/scripal** when the program or library is first started 

### Fedora (AMD64, latest versions)
install rpm package:  [https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripal.fedora.1.0.9.x86_64.rpm](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripal.fedora.1.0.9.x86_64.rpm) <br>
headers are installed in **/usr/include/scripal**, the binary in **/usr/bin**, the libraries and other files in **/usr/lib64/scripal**<br>
the config file is created in **~/.config/scripal** when the program or library is first started 

### MS Windows 10 + 11, 64 bit
download zip: [https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalWin.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalWin.zip) <br>
The zip file has this structure:<br>
* inc/ .. header files<br>
* test/ .. test files<br>
* scripal.dll<br>
* scripal.lib<br>
* scripal.exe<br>

Copy scripal.lib, scripal.dll and scripal.exe to your preferred location. Remember the path: the language wrappers need it,
for example **baseInit("pathToDLL")**.  

## Linux build script
To build Scripal on Linux systems, you can run [https://github.com/scripal-git/scripal/blob/main/ship/buildLinux.sh](https://github.com/scripal-git/scripal/blob/main/ship/buildLinux.sh) 

## language support
You can download the Scripal modules for programming languages here:

### C language
[https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalC.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalC.zip)

### C++ language
[https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalC++.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalC++.zip)

### C# language (Windows only)
[https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalCS.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalCS.zip)

### Python3 language
[https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalPython.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalPython.zip)

### JavaScript (Node.js) language
[https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalJS.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalJS.zip)

### Java language
[https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalJava.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.9/scripalJava.zip)

