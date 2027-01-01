# Scripal: Starting in Java

Scripal is most efficient with UTF-8 as the base encoding in Java (the default since Java 18).
Check the default encoding by calling **Charset.defaultCharset()**.
Other encodings cause some performance overhead.

## Installation

[prerequisites](/docs/InstallPrerequisites.md) <br>

### ready-to-use packages and module

[install packages](/docs/InstallPackage.md) <br>

### Java module
Scripal relies on Java Native Access, [https://github.com/java-native-access/jna](https://github.com/java-native-access/jna). <br>
This library must be available.
The Java module is [base.java](/wrapper/java/base.java). It consists of only one file. <br>
See how to use Scripal in Java in [TestScripal.java](/wrapper/java/TestScripal.java) <br>
Make sure to give the correct path to the Scripal shared library when calling **scripal.base.baseInit(path)**: <br>under Linux the path of libscripal.so (empty: /usr/lib/scripal/libscripal.so or /usr/lib64/scripal/libscripal.so), under Windows the folder holding scripal.dll (empty: the current directory).
The function must be called once to initialize the library. <br>
Every thread must call **scripal.base.libInit(config, encoding)** with the full path of the config file (empty for the default) and the encoding of the OS environment. **scripal.base.ENC_DEFAULT** selects the default.  
You must add the JNA jar to the CLASSPATH when using Scripal.
To create the classes in the ./scripal folder, call javac. <br><br>
Example for **Linux**  
<pre>
javac -d . -cp "/usr/share/maven-repo/net/java/dev/jna/jna/debian/jna-debian.jar" base.java  
</pre>
Example for **Windows**
<pre>
javac -d . -cp ".\jna-jpms-5.16.0.jar" base.java
</pre>
Alternatively, use the included jar files in **/wrapper/java/linux** or **/wrapper/java/win**. 
The following examples assume that the scripal package and its classes are in the classpath. <br><br>
**Linux:** example call (find out the path to jna-xxx.jar)
<pre>
java -cp "./linux/scripalwrapper.jar:/usr/share/maven-repo/net/java/dev/jna/jna/debian/jna-debian.jar" TestScripal.java
</pre>
**Windows:** example call (find out the path to jna-xxx.jar)
<pre>
java -cp ".;.\win\scripalwrapper.jar;.\jna-jpms-5.16.0.jar" TestScripal.java
</pre> 
To avoid warnings about native access, pass **--enable-native-access=ALL-UNNAMED** when calling Java.<br>

## run a Java test program 
<pre>
import java.io.IOException;

import scripal.*;

public class MyScripal {
  public static void main(String[] args) throws IOException {
    // init functions
    String lpath = "";
    String osName = System.getProperty("os.name").toLowerCase();
    if (osName.contains("linux")) {
      lpath = "";
    }
    if (osName.contains("win")) {
      lpath = "..\\..\\win\\x64\\Release\\dll";
    }
    scripal.base.baseInit(lpath);
    scripal.base.libInit("", scripal.base.ENC_UTF8);
    scripal.base.logInit("stdout");


    scripal.base.TFScripal obj = new scripal.base.TFScripal("source", "match find(bow 'a'); ifMatch matchEnd find(eow); loop;");
    boolean result = obj.match("Find the words apple, ape and award.");
    System.out.println("source match result: " + result + " , no. of results: " + obj.getResultSize());
    for (int i = 0; i < obj.results.size(); i++) {
      System.out.println(obj.results.text.get(i) + " [" + String.valueOf(obj.results.positions.get(i)[0]) + "," + String.valueOf(obj.results.positions.get(i)[1]) + "]");
    }
  }
}
</pre>

## number formats of other languages
By default numbers are read in the English format (1,234.5). For texts in another format set the locale, for example German (1.234,5):
<pre>
scripal.base.config.setLocale("de");   // throws IllegalArgumentException for an unknown locale
</pre>
or put it in the first line of the pattern: **% = { "locale": "de" }**. All languages: [number formats of languages](/docs/Language.md#number-formats-of-languages-locale) <br>

for more information see [matching with Scripal](/docs/IntroMatching.md) and [library](/docs/LibraryBase.md) 





