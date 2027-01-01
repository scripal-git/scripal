# Matching with Scripal

## source match
The Scripal language is made up of operators and their operands, which are processed one by one, controlled by the logic flow. 
Internally, a position pointer in the scanned text is moved, only forward, never back.  
The key element is the 'match' operator, which compares the text with its operands to determine whether a portion of it matches. It may produce a result (a portion of the scanned text and/or a position) and always has a logical outcome:
'match' or 'no match'.<br>
Other operators specify whether a match produces a result string or is only used to influence the program flow (much like assertions in regular expressions).<br>
Results build up over several matches, and the operators 'end' and 'endlast' finish and store the current result.
The operator 'reset' drops a result sequence without storing it, for when not all conditions are fulfilled.<br>
Code followed by a 'loop' statement is processed repeatedly to search through a text.
Conditions like 'ifMatch' control whether an operator is processed or skipped, as in programming languages. 

## Scripal syntax 
  
The syntax is made up of basic operators and their operands, which are processed sequentially: left to right, top down. Operators are separated by a newline or a semicolon.
They may be grouped in logical blocks with {}, a construct known from high-level languages.<br> 

Operators are followed by operands. There are logical, block, text and number operands.
Operators end with a **;** or at the end of a line.
  <pre>match find( any('t' 'T') ); ifNoMatch endlast; loop;</pre>
 
   is equivalent to

  <pre>match find( any('t' 'T') ) 
ifNoMatch endlast
loop</pre>

The key operator for matching text is **match**.
A match produces either a result region with start and end, or just a virtual position. 

<pre>match all (bow);</pre>
produces a virtual result [pos, nPos] at the beginning of a word: no result region, just a marker at the beginning of the word. **nPos** represents the NULL position. 
**bow** has no physical length, it is not the first letter but the position of this letter.
  
<pre> match all ('house'); </pre> 
produces a result region over the entire word 'house'.
 The result region can be expanded, it is left open for further matches. 
<pre> match all ('summer' blank 'house');  </pre>
produces a result region over the entire text 'summer house'.

The first match produces 'summer', it is expanded by the blank and ends with 'house'. A result region is finalized by the operator **end**. The operator **endLast** closes the region before the last match. **reset** throws away a result region, no result is stored. 
The next match then starts a new result.<br> 
If a Scripal process ends with a result region left open, this region is stored at the end 
of the process.<br>
The operator **moveon count** moves the position pointer count characters ahead. For more operators, see [Scripal language](/docs/Language.md).

Logical operands have parameters enclosed in **(...)** and may be nested.

<pre>match all('summer' blank 'house');</pre>
only matches if all three sub operands match. **all()** corresponds to a logical AND.
  
**all()** is the default operand if no operand is given, therefore
  
<pre>match all('summer' blank 'house'); <=> match ('summer' blank 'house');</pre> 
and  
<pre>match any('dog' 'cat' 'bird');</pre>  
matches if any one of the three sub operands matches. **any()** corresponds to a logical OR.
  
The operator **match** compares at the current position only (at the start, position 0). To find a string anywhere in the text, use the logical operand **find**.

<pre>match find (any('dog' 'cat' 'bird'));</pre> 
scans the text up to the position where the match fits, i.e. it looks for the first 'dog', 'cat' or 'bird'.
  
To find all occurrences in the text and store them separately, use **end** and **loop**.

<pre>match find (any('dog' 'cat' 'bird')); ifmatch end; loop;</pre>
scans the text and finds all occurrences of 'dog', 'cat' or 'bird'
  
Logical operands may be nested even further:  
<pre>match any( all('my' blank 'dog' )  all ('my' blank 'cat'))</pre>
matches 'my dog' or 'my cat'

block operands are for example:<br>
**bot**  - match at begin of text<br>
**bow**  - match at begin of word<br>
**eow**  - match at end of word<br>
**char** - match any character<br>
**char[65, 87]** - match a character in the Unicode range 65..87<br>
**letter** - match any letter<br>
**digit** - match any numerical digit<br>
...<br>

<pre>match find ( bow 'c' );</pre>  
advances to the next word starting with the letter 'c' (bow = begin of word)

<pre>match find ( bow 'c'); match find (eow); end;</pre>  
matches the entire next word starting with the letter 'c'<br><br>
or easier:
<pre>match find ( bow 'c' find (eow) ); end;</pre>  

or, to show more of Scripal's functionality: find a word starting with 'c', then all characters that are not at the end of the word, i.e. not the last character of the word, then add the last character:
     
<pre>match find ( bow 'c' repeat (char !eow) char); end;</pre>
    
text matches case-sensitively
<pre>match ('dog')</pre> 
only matches 'dog', not 'DOG' 
  
<pre>match (~'dog')</pre> 
matches 'dog', 'DOG' or 'Dog'

numbers are easy to match

<pre>match (14)</pre>  
matches the number 14 or 14.0

<pre>match ([0, 10])</pre>
matches any number between 0 and 10
  
<pre>match ([0, @])</pre>  
matches any number between 0 and infinity, i.e. any number >= 0

<pre>match ([@, 0])</pre>  
matches any number <= 0, also negative ones

Signs, thousands separators, lists like '1,2,3', versions and dates like '1.2.3' or '31.12.2026' and scientific notation like '1e5' follow fixed rules, see [numbers in the text](/docs/Language.md#numbers-in-the-text).

similar words are found with the attribute **like**, also together with numbers and other operands

<pre>matchEnd find( like 'Rechnung' blank 'Nr.' blank int[1000,99999] ); loop</pre>
finds 'Rechnung Nr. 12345' and the OCR error 'Rechnunq Nr. 4711', but not 'Mahnung Nr. 5'; the result tag holds the similarity ('similarity=0.88')

<pre>matchEnd find( like[0.7] 'Rechnung' ); loop</pre>
sets the minimum similarity to 0.7 (default 0.8, config value likeMin), like[0.8,0.99] finds similar words but not the word itself, like 'New York' compares two words, see the attribute [like](/docs/Language.md#operand-attributes)

common values come as built-in templates: email, url, ipv4, ipv6, ip, mac, uuid, isodate, time, isodatetime, hexcolor, semver

<pre>matchEnd find( any( <email> <url> ) ); loop</pre>
finds all e-mail addresses and URLs, see [built-in templates](/docs/Language.md#built-in-templates)

for more information see [Scripal language](/docs/Language.md) 

## nearest match

The nearest match finds words or phrases in a text that are similar to a given term.
Example: 
<pre>
scripal "test" "Find words like tests in here." -f 0.8
</pre>
finds the word 'tests', which has a similarity of at least 0.8 to 'test' (0.8 exactly). 0 means no similarity at all, 1 means equal.
In a pattern, the attribute **like** does the same for single words or phrases, combined with any other operand.

## block match

The block match compares how similar two text blocks are.
The result is in the range [0,1], where 0 means no similarity at all and 1 means equal.

<pre>
scripal "This is block 1 to test." "This is block 2 to test here." -g 0.9
</pre>
compares the two blocks and shows the result if it is at least the value of the -g parameter.
'-g 0' always prints the result.

## results
See section **results** in [Scripal language](/docs/Language.md#results) 

## configuration
Many functions, as well as internationalization, depend on configuration settings.<br> See section **configuration** in [Scripal language](/docs/Language.md#configuration) 
