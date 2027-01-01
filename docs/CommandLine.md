# Using Scripal from the command line

## Installation

[prerequisites](/docs/InstallPrerequisites.md) <br>

## build from source (or skip to the ready-to-use packages)

[build Scripal under Linux ](/docs/BuildLinux.md) <br>
[build Scripal under Windows ](/docs/BuildWindows.md) <br>

## ready-to-use packages  

[install packages](/docs/InstallPackage.md) <br>
Under Windows, the [installer](/docs/InstallPackage.md#ms-windows-10--11-64-bit-installer) can add Scripal to the PATH, so that `scripal` runs in every cmd and PowerShell window. <br>

## running Scripal

call Scripal with

<pre>
scripal [options] [--] [source] [text]
</pre>

where options are:
<pre>
-?                           : show version, usage and end
--                           : end of options, the following arguments are source and text
                               (for a text that starts with '-')
-a path (--sourcefile=path)  : path to file holding source, may hold encoding e.g. utf8//path 
-b path (--textfile=path)    : path to file holding text, may hold encoding e.g. utf8//path
-c path (--config=path)      : use alternative config file, create if missing
                               'reset' to create/reset default config file
-d path (--outfile=path)     : path to output file
-e (--example)               : run built-in examples
-f dist (--nearest=dist)     : no source-> use nearest algorithm to find text
                               store results with distance >= dist, dist = 0..1, 1 = equal
-g dist (--block=dist)       : no source-> block comparison
                               match if distance >= dist, 0 means not at all, 1 fully equal
-k (--convert)               : convert file -a (specify encoding in path enc//..) to
                               file -b enc//..
-m (--main)                  : run main test (for developers)
-n (--single)                : run single test (for developers)
-o (--recursive)             : scan all files in subdirectories, use with -p
-p path (--path=path)        : scan all files in path
-q ext (--extension=ext)     : scan all files with given extension, use with -p
-r string (--replace=string) : replace occurrences with given string
                               if in file, '_' is appended to output filename, filename_
-s (--split)                 : split file
-t (--time)                  : show execution time
-u (--csv)                   : results as CSV, else human readable format
-v (--json)                  : result as JSON, else human readable format
-w (--verbose)               : results in verbose readable format
                               ([file], result, tag, pos start, pos end)
-x (--debugcomp)             : debug compilation
-y (--debugrun)              : debug run
-z (--showcode)              : show compiled code
</pre>

## escape arguments

depending on your operating system, remember to escape arguments properly

a text (or source) that starts with '-' would be read as an option: put **--** before source and text
<pre>
scripal -- "matchEnd find( int[-200,200] ); loop" "-150 201 99"
</pre>

escape ' in Linux (bash) inside single quotes, or put the source in double quotes
<pre>
./scripal 'match find( '\''file'\''); end; loop;' -p '../test/' 
./scripal "match find( 'file'); end; loop;" -p '../test/' 
</pre>

## examples

find the term 'bee' in a given string
<pre>
scripal "match find( all ('bee'))"   "i can see a honey bee"
</pre>

find the term 'bee' in a given string, show the compilation result and the compiled code, and run the parser in debug mode
<pre>
scripal --debugcomp --debugrun --showcode "match find( all ('bee'))"   "i can see a honey bee"
</pre>

file match, the Scripal source is in source.txt and the text to match in text.txt
<pre>
scripal -a source.txt -b text.txt
</pre>

file match, the Scripal source is in source.txt and the text to match in text.txt, output to resultOut.txt
<pre>
scripal -a source.txt -b text.txt -d resultOut.txt
</pre>

nearest match, compare the term "test" with the text in nearestTxt.txt, similarity >= 0.9
<pre>
scripal "test" -b nearestTxt.txt -f 0.9 
</pre>

nearest match, compare the text in nearestSrc.txt with the text in nearestTxt.txt, similarity >= 0.9
<pre>
scripal -a nearestSrc.txt -b nearestTxt.txt -f 0.9
</pre>

block match of the words "test" and "test1", similarity >= 0.9
<pre>
scripal "test" "test1" -g 0.9
</pre>

block match of the text in blockSrc.txt with blockTxt.txt, similarity >= 0.9
<pre>
scripal -a blockSrc.txt -b blockTxt.txt -g 0.9
</pre>

file search for the word "case" in all files in the directory test and its subdirectories (directory in UNIX notation)
<pre>
scripal "match find('case'); end; loop;" -p "./test/" -o
</pre>

file search for the word "case" in all files with the extension "txt" in the directory test and its subdirectories
<pre>
scripal "match find('case'); end; loop;" -p "./test/" -q "txt" -o
</pre>

search for files containing the term "case" using the nearest match
<pre>
scripal "case" -p "./test/" -q "txt" -o -f 0.9
</pre>

file search for the files most similar to the term "test" using the block match
<pre>
scripal "test" -p "./test/" -q "txt" -o -g 0.9
</pre>

replace the word "dog" (all occurrences) in a text with "cat"
<pre>
scripal "match find('dog'); end; loop;" "look for dog, my dog should be replaced with another animal, it's a dog's life" -r "cat"
</pre>

replace the word "dog" (all occurrences) in the file dog.txt with "cat", the result is written to dog.txt_
<pre>
scripal "match find('dog'); end; loop;" -b dog.txt -r "cat"
</pre>

find the amounts between 1000 and 5000 in German number format (1.234,5), the first line of the pattern sets the locale
<pre>
scripal "% = { \"locale\": \"de\" }
matchEnd find( [1000,5000] ); loop" "Summe: 1.234,50 EUR, Rabatt 0,5 %, Gesamt 6.000 EUR"
</pre>

split a string at spaces
<pre>
scripal "match find( blank ); ifMatch end; loop" "    test1 test2    test3   " -s
</pre>

split the file testSplit.txt at spaces and store the parts in testSplitRes.txt 
<pre>
scripal "match find( blank ); ifMatch end; loop" -b testSplit.txt -s --outfile=testSplitRes.txt
</pre>

convert a file to utf16l, latin1 or win1250, put the encoding before the file name with //
<pre>
scripal -k -a utf8//text.txt -b utf16l//text_utf16l.txt
scripal -k -a utf8//text.txt -b latin1//text_latin1.txt
scripal -k -a utf8//text.txt -b win1250//text_win1250.txt
</pre>

## encodings

default<br>
utf8<br>
utf16l<br>
utf16b<br>
utf32l<br>
utf32b<br>
ascii<br>
cp932<br>
cp936<br>
cp949<br>
cp950<br>
latin1<br>
latin2<br>
latin9<br>
win874<br>
win1250<br>
win1251<br>
win1252<br>
win1253<br>
win1254<br>
win1255<br>
win1256<br>
win1257<br>
win1258<br>
