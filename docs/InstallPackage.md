# Packages for Linux distros and MS Windows, language support

## packages

### Ubuntu (AMD64, latest versions)
install deb package:  [https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripal.ubuntu_1.0.10_amd64.deb](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripal.ubuntu_1.0.10_amd64.deb) <br>
headers are installed in **/usr/include/scripal**, the binary in **/usr/bin**, the libraries and other files in **/usr/lib/scripal**<br>
the config file is created in **~/.config/scripal** when the program or library is first started 

### Debian (AMD64, latest versions)
install deb package:  [https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripal.debian_1.0.10_amd64.deb](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripal.debian_1.0.10_amd64.deb) <br>
headers are installed in **/usr/include/scripal**, the binary in **/usr/bin**, the libraries and other files in **/usr/lib/scripal**<br>
the config file is created in **~/.config/scripal** when the program or library is first started 

### Fedora (AMD64, latest versions)
install rpm package:  [https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripal.fedora.1.0.10.x86_64.rpm](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripal.fedora.1.0.10.x86_64.rpm) <br>
headers are installed in **/usr/include/scripal**, the binary in **/usr/bin**, the libraries and other files in **/usr/lib64/scripal**<br>
the config file is created in **~/.config/scripal** when the program or library is first started 

### MS Windows 10 + 11, 64 bit: installer
download the installer: [https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripal-setup-1.0.10.exe](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripal-setup-1.0.10.exe) <br>

The installer asks whether to install **for you only** (no admin rights needed, folder **%LOCALAPPDATA%\Programs\Scripal**) or **for all users** (folder **C:\Program Files\Scripal**). It installs:
* **scripal.exe** (command line tool) and **scripal.dll** (library for the language wrappers and the MCP server), always
* **developer files**, optional (installation type "Full"): the C/C++ headers in **include** and the static library **lib\scripal.lib**
* optionally the install folder in the **PATH**, so that `scripal` runs in every cmd and PowerShell window (open a new window after the installation)
* Start menu entries: a command line window with Scripal, the documentation, the uninstaller

Uninstall in **Settings > Apps** (or with the Start menu entry); the uninstaller also removes the PATH entry. A new version is installed over the old one.

The wrappers need the folder of scripal.dll, for example **baseInit("C:\\Users\\you\\AppData\\Local\\Programs\\Scripal")**.

**Windows SmartScreen** may warn that the installer is from an unknown publisher, since it is not signed: click **More info** and **Run anyway**.

**scripal.dll needs the Microsoft Visual C++ Redistributable 2015-2022 (x64)**, which is on most computers; if it is missing, the installer offers the download ([https://aka.ms/vs/17/release/vc_redist.x64.exe](https://aka.ms/vs/17/release/vc_redist.x64.exe)). scripal.exe runs without it.

Silent installation, for scripts and software distribution:
<pre>
scripal-setup-1.0.10.exe /VERYSILENT /CURRENTUSER /TASKS=addtopath /COMPONENTS=main,dev
"%LOCALAPPDATA%\Programs\Scripal\unins000.exe" /VERYSILENT
</pre>
/ALLUSERS instead of /CURRENTUSER installs for all users (admin rights), /DIR="folder" sets the folder, /COMPONENTS=main installs without the developer files.

### MS Windows 10 + 11, 64 bit: zip
download zip: [https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalWin.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalWin.zip) <br>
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
[https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalC.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalC.zip)

### C++ language
[https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalC++.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalC++.zip)

### C# language (Windows only)
[https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalCS.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalCS.zip)

### Python3 language
[https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalPython.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalPython.zip)

### JavaScript (Node.js) language
[https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalJS.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalJS.zip)

### Java language
[https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalJava.zip](https://github.com/scripal-git/scripal/releases/download/Scripal-1.0.10/scripalJava.zip)

