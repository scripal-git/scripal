# Scripal language

## terminology 

* **source:** Scripal instructions, the pattern to use

* **code:** compiled Scripal instructions

* **text:** the text to scan

* **match:** a condition is fulfilled, an operand matches a portion of the text<br> 
a match doesn't always produce a result, it is a logical condition  

* **result:** result string and/or result positions; results are stored in an array, available as CSV or JSON, and returned at the end of the match process<br>
a result only occurs in case of a match

* **result region:** a result string, part of the text, with a begin and an end

* **result positions:** the byte positions of a result region in the original text, or a virtual position (one side may be nPos)

* **nPos:** nPos denotes an invalid position or no position  

* **tags:** a tag describes a result 

* **names:** result strings can be given a name for further use

* **template:** a template holds a part of the source to be used repeatedly



**All operations are of the form** 
<pre>
  |condition| operator |attributes| |operand| |(...)|  
</pre>

where |element| means the element is optional, and element1|element2 means one of them can be chosen  

* conditions are keywords controlling the program flow

* operators are executed one by one and set the type of operation (examples: match, loop etc.)

* an operand may be logical, a block operand, value(s), text or a name

* attributes further specify the behavior of operands

* controls can appear anywhere; they separate operators or operands, denote operand types etc. and are often
  special characters like ';' '"' '[' and others 


## operators

- <b>match</b> opd                      : match operand(s) with text, leaving result open for more matches
  <pre>example: match 'dog'; </pre>
  matches 'dog' at the current position in the text

- <b>matchEnd</b> opd                      : match operand(s) with text and store result
  <pre>example: matchEnd 'dog'; </pre>
  matches 'dog' at the current position in the text and finalizes the result

- <b>reset</b>                          : reset (throw away) the result, the next match starts a new result 

- <b>end</b>                            : end the result region at the end of the last match, store the result text and/or result position; a region still open at the end of the text is stored as well, no end necessary 

- <b>endlast</b>                        : end the result region before the start of the last match; a region still open at the end of the text is stored as well, no end necessary 

- <b>replace</b>                        : end the result region at the end of the last match, replace the last result/position with the new one

- <b>name</b> #name#                     : the result is not stored but used as the name given after the operator. The text held by the name can be used in further matches.
  <pre>example: match find( 'AA' repeat[3]( digit ) ); name #code#; end; match find( #code# );</pre> 
  stores the result 'AA' plus 3 digits under the name 'code' (much like a variable), and the second match finds the next occurrence of that text<br>
  the name is set when the result is finished, here by end; setting a name again (e.g. in a loop) replaces its value (since version 1.0.12)

- <b>nameAdd</b> #name#                  : the result is stored and also used as the name given after the operator

- <b>tag</b> text                       : tag the result; each result has a tag with the same index that explains the result
  <pre>example: matchEnd 'test'; tag 'test tag' ;</pre> 
  stores the current result with the tag 'test tag'<br>
  a tag after matchEnd/end labels the result just stored, a tag before it labels the next result 

- <b>setMatch</b>                       : set the last operation as matched (without a result) for the condition logic

- <b>setNomatch</b>                     : set the last operation as not matched for the condition logic

- <b>loop</b>                           : repeat the block if it follows a block {}, otherwise repeat from the beginning of the code<br>the loop ends at the end of the text 
  <pre>example: match find('test'); loop;</pre> 
  or
  <pre>match 'pre'; ifMatch {match find('test'); loop;}</pre> 

- <b>total</b> number                   : the preceding block {} must match at least number times, if number is not given, 1 is the default<br>
if there are fewer matches -> reset, else the whole block counts as a match
  <pre>example: { match find( all(letter char)); end; } total 2</pre> 
  must match at least 2 times
- <b>moveon</b> number                  : move the position pointer in the text by number code points, if number is omitted -> move ahead one code point<br> does not influence the match logic 
                                          
- <b>exit</b>                           : quit the entire process

## operator conditions

- <b>ifMatch</b>                        : if the last operation was a match, perform the following operation, either a single operation or an entire block in {} 

- <b>ifNomatch</b>                      : if the last operation wasn't a match, perform the following operation, either a single operation or an entire block in {}

- <b>ifMatched</b>                      : if any match has occurred so far, perform the following operation, either a single operation or an entire block in {}

- <b>ifNoMatched</b>                    : if no match has occurred so far, perform the following operation, either a single operation or an entire block in {}

- <b>else</b>                           : alternative branch of the previous block or operator

## operands 

  - a logical operand has sub operands and is of the form 
   |attribute| logic |value|[value range]| ( operand1 operand2 ...)

  - a block operand is of the form
   |attribute| block |value|[value range]|

  - a number is of the form
   |attribute| number or |attribute| [number range]
   
  - text is of the form<br>
   |attribute| 'text'  
   |attribute| "text"  
   |attribute| \`text\`

  - a name is of the form
   |attribute| #name#  

value or number ranges are written as [x, y], where @ = infinity as the end, example: [0, @]<br>
@ as the start of a number range means no lower limit (negative infinity): [@,10] finds every number up to 10, also negative ones, int[@,-1] every negative integer; in counts like repeat[@,3] or findAt[@,5], @ as the start means 0<br>
how numbers are recognized in the text (signs, lists, versions, dates, prefixes, scientific notation): see [numbers in the text](#numbers-in-the-text)
 
many operands push the position pointer further

 
## text operand 

'<b>text</b>', "<b>text</b>", <b>\`text\`</b>: match text<br>
<pre>example: match ('test')</pre>
matches the word 'test'<br><br>
Any of the three delimiters '', "", `` can be used.
To match text with double quotes, delimit it with single quotes.<br>
example: ' it is no "surprise" '<br>
A backslash escapes the delimiter and itself: `'isn\'t'` matches `isn't`, `"say \"hi\""` matches `say "hi"`, `'\\'` matches one backslash; any other backslash is part of the text: `'C:\temp'` matches `C:\temp` (since version 1.0.12).<br>

special attributes: ~, like (similar words instead of the exact text)

##  name operand 

\#<b>name</b>\# : match the text held in the given name

<pre>example: match (#ph#)</pre>
matches the text held in the name 'ph'<br><br>
special attributes: ~, like (words similar to the text held in the name)

## number or number range 

attribute <b>number</b> or

attribute <b>[number min,number max]</b>

<pre>example: match ([3,5])</pre>
matches all numbers >= 3 and <= 5   
The number must not be directly preceded by a letter or a digit; numbers as in '100 times' or 'I was born in 1989.' are found.
Letters may follow the number, so numbers with units are found: '10am', '45kg' and '7.5kg' give 10, 45 and 7.5.
To find numbers preceded by letters, as in 'A17', 'ID45ctx' or 'hgf-300-GHT', use the attribute embedded (digits only, no decimal point).
This check only applies while searching: if the number directly follows text matched by the previous operand, that text belongs to the operand and is not checked. 'ATX-' int[103,206] finds 'ATX-103' and 'ATX' int[103,206] finds 'ATX103' (since version 1.0.7).
The decimal point in Scripal source is always '.', example: 0.355. The decimal point of the scanned text is set in the config and may be locale specific.    
Range bounds may use scientific notation ([1e2,2e2]) and, for hex, oct and bin, the prefix (hex[0x10,0x20]); hex, oct and bin bounds are written in their base: hex[1F,1F] is 31, bin[101,101] is 5.
The range start must not be greater than the range end, [10,1] is a compile error. Use @ for an open end, example: [1900,@]   
special attributes: int, hex, oct, bin, embedded

### numbers in the text

The examples use the default configuration (decimalPoint '.', thousandsSep ','), the German configuration is `% = { "locale": "de" }` (the same as `% = { "decimalPoint": ",", "thousandsSep": "." }`). The results are for [@,@] unless another range is given.

| text | English (default) | German | rule |
|---|---|---|---|
| `-5`, `+4` | -5, +4 | -5, +4 | a sign belongs to the number: [0,10] does not find 5 in '-5' |
| `3-5` | 3, 5 | 3, 5 | a minus directly after a digit is a dash between two numbers |
| `3.6.-900` | 3.6, -900 | 3, 6, -900 | a sign after a decimal point starts a new number (since 1.0.11) |
| `1,234,567` | 1234567 | 1, 234, 567 | thousands grouping: 1 to 3 digits, then groups of exactly 3 |
| `1,5` | 1, 5 | 1.5 | an invalid group ends the number before the separator |
| `0,100` | 0, 100 | 0.1 | no leading zero in a thousands grouping (since 1.0.11) |
| `1,2,3`, `0,100,55` | 1, 2, 3 / 0, 100, 55 | 1, 2, 3 / 0, 100, 55 | ',' between digits more than once: a list, each part is a number (since 1.0.11) |
| `10,200,300` | 10200300 | 10, 200, 300 | a run that is a valid thousands grouping as a whole is one number |
| `20,40,675,0,100` | 20, 40, 675, 0, 100 | 20, 40, 675, 0, 100 | a run that is no valid thousands grouping as a whole is a list, also if a part like `40,675` looks like one (since 1.0.11) |
| `40,675` | 40675 | 40.675 | one separator alone: a number |
| `12.345.678` | no number | 12345678 | valid thousands grouping with '.' |
| `1.2.3`, `192.168.0.1`, `31.12.2026` | no number | no number | '.' between digits more than once: a version, IP address or date (since 1.0.11) |
| `Price is 5.` | 5 | 5 | a decimal point without a digit after it ends the sentence (since 1.0.11) |
| `1e5`, `2.5E-3` | 100000, 0.0025 | 100000, but 2 and 5E-3 (`2,5E-3` is 0.0025) | scientific notation, the exponent directly after the digits; int rejects it (since 1.0.11) |
| `5kg`, `10am`, `5em` | 5, 10, 5 | 5, 10, 5 | letters may follow a number (units) |
| `A17`, `ID45ctx` | no number | no number | a number must not be preceded by a letter; use embedded |
| `1.5`, `v1.2` | 1.5, no number | 1, 5 / 2 | with thousandsSep '.', one '.' between digits is an invalid group: the parts are numbers |
| `0x1F`, `0o17`, `0b101` | no number | no number | a prefixed number is no decimal number; hex finds 0x1F (31), oct 0o17, bin 0b101 (since 1.0.11) |

Special cases:
- **Dates and versions:** to find the parts of '31.12.2026', '1.2.3' or '192.168.0.1', use embedded: `embedded[1900,2099]` finds 2026 in '31.12.2026', `embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] '.' embedded[0,255]` finds IP addresses.
- **Lists without spaces:** digit groups joined by ',' more than once are checked as a whole. In the default configuration the run is one number only if it is a valid thousands grouping as a whole ('1,234,567', '10,200,300'), otherwise it is a list: '3.6,-900,20,40,675,0,100' gives 3.6, -900, 20, 40, 675, 0, 100, and '1,234,5' gives 1, 234, 5. In the German configuration every such run is a list. A single separator says nothing about a list: '40,675' is 40675 (default) or 40.675 (German). Write lists with a space after the comma ('10, 200, 300') to be sure.
- **The sentence end:** in 'Version 1.2. Next', 1.2 is found (default configuration), the period ends the sentence.
- **Groups of a number** are not numbers of their own: [0,1000] finds nothing in '1,234,567' (default) or '1.234.567' (German).
- **number formats of other languages:** see [number formats of languages](#number-formats-of-languages-locale).
- **embedded** numbers are digits anywhere and ignore all of these rules: embedded[0,1000] finds 3, 6, 900 in '3.6.-900' (with a negative range like embedded[@,@] the sign counts: -900), embedded finds 31, 12, 2026 in '31.12.2026' and embedded hex finds 1F in '0x1F'.

### number formats of languages (locale)

The configuration key **locale** (`% = { "locale": "de" }`) and config.setLocale set decimalPoint and thousandsSep for a language (since version 1.0.11). A built-in table gives the same result on every computer, also where no locales are installed (Docker, servers). It holds 30 languages and 6 regional variants:

| decimal point | thousands separator | example | locales |
|---|---|---|---|
| `.` | `,` | 1,234.5 | en (English), ja (Japanese), zh (Chinese), ko (Korean), he (Hebrew), th (Thai), es-MX, es-US (Spanish in Mexico and the USA), C, POSIX |
| `,` | `.` | 1.234,5 | de (German), nl (Dutch), es (Spanish), it (Italian), pt (Portuguese), da (Danish), el (Greek), tr (Turkish), id (Indonesian), ro (Romanian), hr (Croatian), sl (Slovenian), sr (Serbian) |
| `,` | U+202F narrow no-break space | 1 234,5 | fr (French) |
| `,` | U+00A0 no-break space | 1 234,5 | ru (Russian), uk (Ukrainian), pl (Polish), cs (Czech), sk (Slovak), sv (Swedish), fi (Finnish), nb, no (Norwegian), hu (Hungarian), bg (Bulgarian), fr-CA (French in Canada) |
| `.` | U+2019 ’ | 1’234.5 | de-CH, de-LI, it-CH (Switzerland, Liechtenstein) |

- **spellings:** a language ('de'), a language and region ('de_DE', 'de-DE'), also with an encoding or modifier ('de_DE.UTF-8', 'de_DE@euro'), upper or lower case. A region not in the table uses its language: 'de-AT' and 'pt-BR' give ',' and '.'
- **other languages** are looked up in the locales of the system: under Linux the installed locales (`locale -a`), under Windows the Windows locale names ('ca-ES' gives ',' and '.')
- **unknown locales** ('xx', 'klingon') are an error, the number format is not changed
- **'' (empty)** is the locale of the environment: LANG or LC_ALL under Linux, the user's region setting under Windows. This is only used when asked for: the default format stays '.' and ',', so a pattern gives the same result on every computer
- **one character:** the thousands separator is one character. French texts often use a plain space or U+00A0 instead of U+202F: set thousandsSep after the locale, `% = { "locale": "fr", "thousandsSep": "\u00a0" }`. A plain space as thousands separator is possible (`"thousandsSep": " "`), but then lists like '10 200 300' are one number
- **explicit values win:** decimalPoint and thousandsSep in the same configuration override the locale
- **Scripal source:** the decimal point in patterns is always '.', [1.5,2.5] is the same with every locale
- only the configuration of the current thread changes, not the locale of the program

## logical operand

logical operands don't set results themselves, they combine or test other operands 

- <b>all</b>(opd1 opd2..)                : match all operands in consecutive order, from the current position on (logical 'and') 
the default operand: if only a group (xx ) is given, 'all' is assumed 
  <pre>example: all('my' blank 'friend' blank 'Greg')</pre>
  only matches if all terms are found in this order: 'my friend Greg' 

- <b>any</b>(opd1 opd2..)                : match any one of the operands (logical 'or')  
  <pre>example: any('cat' 'dog' 'hamster' 'tyrannosaurus rex')</pre> 
  matches if any one of the terms occurs

- <b>each</b>(opd1 opd2..)               : match the operands in consecutive order as long as they match 
  <pre>example: each('my' blank 'cat' blank 'is' blank 'hungry')</pre> 
  is meant to match 'my', 'my cat', 'my cat is' etc.<br>
  'each' matches as long as possible in the given order

- <b>every</b>(opd1 opd2..)              : match the operands in any order, set the position to the last one found (if found)
  <pre>example: every('dog' 'cat' 'hamster')</pre> 
  matches 'dog', also 'cat' and 'dog', also 'dog' and 'cat'; the order is not relevant, 'every' matches as long as possible in any order

- <b>find</b>(opd1 opd2..)               : scan until all operands match, move the position pointer to the first match 
  <pre>example: find('dog')</pre>
  moves the position pointer until 'dog' is found

- <b>findAt</b>[min|,max|] (opd1 opd2..) : like find, but the match must start min to max characters from the current position, move the position pointer to the first match 
  <pre>example: findAt[1,5] ('dog')</pre> 
  moves the position pointer to 'dog', but only if the term starts 1 to 5 characters from the current position
                                 
- <b>break</b> (opd1 opd2..)            : break the parent operand if all sub operands match
  <pre>example: find( break('cat') 'dog')</pre> 
  looks for the term 'dog', but if 'cat' is found first, the find operation is aborted

- <b>repeat</b>[min,max] (opd1 opd2..) : all sub operands must match at least min and at most max times, use '@' for infinite; without a range -> repeat as long as all sub operands match       
  <pre>example: repeat[1,3] (space)</pre>
  succeeds if one to three spaces are found (more spaces are not included)

- embedded|int|bin|oct|hex <b>isNumber</b>|[min,max]|(opd1)    : is the match of opd1 a number?<br>if [min,max] is given: is it in this range? 
  <pre>example: int isNumber( repeat[1,@](digit) )</pre> 
  succeeds if the entire match is an integer number<br>
  see the attribute description further down 

- <b>isWord</b>(opd1)                    : is the match of opd1 a whole word?
  <pre>example: isWord('grape' any(eow 's' 'fruit'))</pre> 
  succeeds for the whole words 'grape' (eow), 'grapes' or 'grapefruit'<br>
  without eow the word 'grape' would not be found

- <b>isUpper</b>(opd1)                   : is the match of opd1 all upper case?
  <pre>example: isUpper('GRAPE')</pre> 
  succeeds if the word 'GRAPE' is all upper case

- <b>isLower</b>(opd1)                   : is the match of opd1 all lower case?
  <pre>example: isLower('grape')</pre> 
  succeeds if the word 'grape' is all lower case

## block operand

block operands set matches and results 

- <b>space</b> : match a single space

- <b>blank</b> : match all contiguous white space in the text 

- <b>char</b>\[begin[, end]] : match any code point<br> 
                                           if a single value or a range is given -> match this Unicode value or range   
  <pre>example: match char</pre>
  matches any single character 
  <pre>example: match (char[65])</pre>
  matches the character 'A'
  <pre>example: match (char[65,67])</pre>
  matches the character 'A', 'B' or 'C'

- <b>letter</b> : match a letter, that is a character which is part of an alphabet

- <b>digit</b> : match a digit, recognizes digits in most scripts, not just 0,1,2..., see **config.translateDigits**  

- <b>word</b> : match any word

- <b>bos</b> : match the beginning of a sentence, the first non-space character in a sentence<br>
a BOM does not count as the beginning of a sentence<br>
sentences start at the beginning of the text and after end-of-sentence markers<br>                                       (only returns the position [pos, nPos])
                                          
- <b>eos</b> : match an end-of-sentence sequence, that is markers like '.' (see config.sentenceEnd)
                                          
- <b>bol</b> : match the beginning of a line (includes the beginning of the text)<br>                                       might be a BOM if present, the BOM marks the beginning of the first line<br>
(only returns the position [pos,nPos])                                    

- <b>eol</b> : match all consecutive end-of-line control characters like line feed

- <b>bot</b> : match the beginning of the text, the first byte (might be the start of a BOM if present)<br>
(only returns the position [pos,nPos])

- <b>eot</b> : match the end of the text, the position after the last byte<br>
(only returns the position [nPos,pos])

- <b>bow</b> : match the beginning of a word<br>
(only returns the position [pos,nPos]) 

- <b>eow</b> : match the end of a word (that is the character after the word)<br>
(only returns the position [nPos,pos]) 

- <b>bomark</b> : match a byte order mark  

- <b>move</b>[count] : move the position pointer count characters ahead and expand the result region<br> 
move is an operand: 'match find( 'pass' move[2] letter )' finds 'pass12x'; the operator to move without a match is moveon 
                                           
## operand attributes

attributes further specify the behavior of operands 

An attribute needs an operand after it: 'find( int )' is a compile error ("attribute without operand"), write 'find( int[0,@] )'.
int and embedded apply to numbers, number ranges and isNumber, hex, oct and bin also to digit; on any other operand they are a compile error (since version 1.0.9).
like applies to text and names only; on any other operand it is a compile error (since version 1.0.12).

- <b>~</b>                               : ignore case<br>(use for text matching only)
  <pre>example: match (~'dog')</pre> 
  matches 'dog' case-insensitively, 'Dog' matches as well  

- <b>!</b>                               : logical not, match by exclusion (mismatch)
  <pre>example: match (!'dog')</pre> 
  matches any text but 'dog'

- <b>int</b>                             : match an integer number that is clearly an integer in the text: not preceded by letters, and not followed by a decimal point unless at the end of a sentence. Letters may follow, as in '145kg'.<br>
(use for number matching only)
  <pre>example: match (int 145)</pre> 
  matches the number 145 in '145', '145kg' or '145.' at the end of a sentence, not in 145.13 or -145

- <b>embedded</b>                        : match a natural number (digits only) anywhere, also embedded in words, phrases or any characters<br>
  <pre>example: match find(embedded 145)</pre> 
  finds 145 in 'a145b' or '.145.'<br>
  an embedded number consists of digits only: in '7.5' the numbers 7 and 5 are found separately<br>
  a sign is ignored if no negative numbers are searched for: embedded[0,1000] finds 300 in 'hgf-300-GHT' (and 42 in '-42'), embedded[-1000,1000] finds -300<br>
  with hex, oct or bin an embedded number must not be preceded or followed by a letter, since letters may be digits there: 'embedded hex' finds '1F' in '0x1F', but not 'b' in 'but' or 'e' in 'value'. Only the prefixes 0x, 0o and 0b may come directly before the number (since version 1.0.7).<br>
  words made of hex digits only, like 'cafe', 'bad' or 'beef', are valid hex numbers and are found

- <b>hex</b>                             : use hexadecimal format<br>
(use for number matching only)
  <pre>example: match (hex a015f)</pre> 

- <b>oct</b>                             : use octal format<br>
(use for number matching only)
  <pre>example: match (oct 0157)</pre> 

- <b>bin</b>                             : use binary format<br>
(use for number matching only)
  <pre>example: match (bin 01001)</pre> 

- <b>at</b>                              : conditional match, set the position pointer to the beginning of the match but produce no result  
  <pre>example: match (find (at 'test'))</pre>
  finds the word 'test' and sets the match condition to true, but produces no result<br> 
  the position pointer is at the first 't' of 'test'

- <b>skip</b>                            : conditional match, set the position pointer to the end of the match but produce no result
  <pre>example: match (find (skip 'test'))</pre> 
  finds the word 'test' and sets the match condition to true, but produces no result<br> 
  the position pointer is after the last 't' of 'test'

- <b>test</b>                            : conditional match, don't move the position pointer and produce no result
  <pre>example: match (find (test 'is')); ifMatch match find ('contained')</pre>
  finds the word 'contained' only if the word 'is' occurs anywhere in the text; test only sets the match condition

- <b>try</b>                             : include the operand if it matches, but the match condition is true in any case
  <pre>example: match (try 'dog')</pre> 
  matches 'dog', but also matches if 'dog' is not found  
  try includes the text if possible, in any case the condition is fulfilled

- <b>last</b>                            : set the condition for the last repetition of a repetitive operand, the last repetition must fulfill it
  <pre>example: match repeat[2,@]( last ~'S' letter )</pre> 
  matches all contiguous letters, the last letter must be 's' or 'S'

- <b>notlast</b>                         : set the condition for the last repetition of a repetitive operand, the last repetition must not fulfill it
  <pre>example: match repeat[2,@]( notlast ~'S' letter )</pre> 
  matches all contiguous letters if the last letter is not 's' or 'S' ('dog' matches, 'dogs' does not)

- <b>unless</b>                          : a condition for the text before the current match
  <pre>example: match ( unless 'honey ' 'bee' )</pre> 
  matches the word 'bee' if it is not preceded by 'honey '
  unless only looks back, the text it matches may be the start of the next operand: find( unless letter 'v' digit ) finds 'v1' in 'ver v1' but not in 'xv1'; if the operand after unless is blocked, the whole sequence fails at that position, even if that operand has try

- <b>like</b>                            : fuzzy match, words similar to the text (since version 1.0.12)<br>
(use for text and names only)
  <pre>example: matchEnd find( like 'Rechnung' blank 'Nr.' blank int[1000,99999] ); loop</pre> 
  finds 'Rechnung Nr. 12345', but also OCR errors like 'Rechnunq Nr. 4711'<br>
  forms:
  - <b>like 'text'</b>: similarity from the config value likeMin (default 0.8) to 1
  - <b>like[min] 'text'</b>: similarity from min to 1: like[0.7] 'Rechnung'
  - <b>like[min,max] 'text'</b>: similarity from min to max, as with number ranges: like[0.8,0.99] 'Rechnung' finds similar words, but not 'Rechnung' itself; @ is 0 as the start and 1 as the end
  - <b>like #name#</b>: words similar to the text held in the name

  similarity (0: not similar, 1: equal):
  - it comes from the algorithm of the config value patternNearest and is always case insensitive (~ is not needed): Levenshtein (1, 3), Levenshtein optimized for words (2, the default: 0.8 times less if the first 75 % of the term differ), Jaro (100) or Jaro-Winkler (101, 102, more tolerant of swapped letters)
  - examples with the default: 'Rechnunq' 0.88 (one letter at the end), 'RECHNUNGEN' 0.80, 'Rehcnung' 0.60 (letters swapped near the start)
  - the result tag holds it with two decimals: 'similarity=0.88', after a tag of the pattern 'invoice similarity=0.88'; with several like operands in one result the lowest one; it is also the rating of the result
  - operands that don't add to the result leave no similarity in the tag: test, skip, at, last, notlast and alternatives that failed

  words:
  - whole words only: a word is a run of characters without white space and without the separators of the config value separators. like matches only where a word starts, that is after white space, a separator or at the start of the text: 'Rechnung:' and '(Rechnung)' match, the 'Rechnung' in 'XRechnung' or in 'x' like 'Rechnung' on 'xRechnung' does not; 'Nr.' like 'Rechnung' finds 'Nr.Rechnung', since '.' is a separator. Put blank or another operand for the separator between a like operand and the next word
  - phrases: a term with several words compares as many words of the text: like 'New York' finds 'new  york' and 'NEW YORK', any separators may stand between the words of the text
  - separators in the term only divide words and are not part of the match: like 'Rechnung Nr.' ends after 'Nr'; match the '.' with a following operand
  - a length pre-filter skips words that are too short or too long to be similar enough

  combinations: like is an attribute of a text or name operand, in any logical operand (find, findAt, any, all, every, each, repeat, isWord ...) and with the attributes !, try, at, skip, test, unless, last and notlast; ~ changes nothing; int, embedded, hex, oct and bin are a compile error with like, as like on a number, a block operand or a text without a word (like '...'). In templates the similarity may be an argument: < fuzzy = { like[<2>] <1> } > ... < fuzzy {'Rechnung'}{0.7} >
  <pre>example: % = { "likeMin": 0.7 }
matchEnd find( like 'Rechnung' ); loop</pre> 
  finds 'Rechnung', 'Rechnunq', 'Rechnxng' and 'RECHNUNGEN' with a similarity of at least 0.7
 
## controls 

controls have various functions: grouping operator blocks, ending lines etc.

- <b>{}</b>                              : operator block

- <b>\n \r \n\r</b>                      : line end and operator end

- <b>;</b>                               : operator end
  <pre>example: match ( 'test' );</pre>

- <b>//</b>                              : comment up to end of line
  <pre>example: match ( 'test' ) // remark here<br>// final remark</pre>

## results  

Scripal is UTF-8 based, all internals use this encoding. Result positions are byte positions, not character positions, since character positions are of little use for further processing in many programming languages.
Result regions may be open, that is only one side is a byte position, denoting everything from here [byte pos, nPos] or up to here [nPos, byte pos]. nPos represents the NULL position.
**Result positions are related to the position in the UTF-8 representation of the text.** <br>
If the character encoding is different, positions take time to calculate, so they are set to NaN (not a number). Set **config.positionType** to POS_OFFSET for byte positions in the native encoding or POS_COUNT for character counts (0..., also for UTF-8 text; a byte order mark is not counted).
These two settings take extra processing time, use them if the positions are needed.
nPos is written as -1 in JSON results, NaN as -2. In the other result formats, the words are written out.

Example: the position [2,7] means the result spans bytes 2 to 7, so 7 is the last byte of the last code point of the result region.<br>
Virtual positions are open ranges. 
For example, for the operand 'bow' (begin of word) only the start position is returned, no region is involved: [8,nPos] means the word starts at byte position 8.<br>
Results are held in arrays or can be obtained in JSON or CSV format. 

## templates 

<b>\<name = template\></b>                       : denote template

Templates are used for repeated expressions, like macros. By giving the name of the template, you use a code fragment several times.
A change in the template changes all instances.

<pre>< roadMarker = { any( ~'avenue' ~'ave.' ~'road' ~'street' ~'boulevard'  ~'drive'  ~'lane' ) } >  
match find( int[1,10000] blank repeat[1,3]( !( < roadMarker > ) word ) blank < roadMarker > ) 
ifMatch { 
  matchEnd ( ',' blank int[1,@] repeat[1,3]( blank word ) at any(',' eol eot ))
} 
</pre>
defines **roadMarker** as a template to match any road type<br>
the entire expression matches an address like 
**1007 Mountain Drive, 63527 Gotham City**  
  
define a template in the source with  
<pre>< name = { code } ></pre>

templates may have arguments 
<pre> <1> <2> ..</pre>
<pre>example: < person  = { match find ( <1> space <2>) } > </pre>
which are replaced by the caller's arguments in: <br>
<pre>< person {'mike'}{'myers'} ></pre>

<1> and <2> in the template person are replaced by **'mike'** and **'myers'**
so the template **person** matches the first name and surname 

arguments may be any part of the source, also attribute values:
<pre>< fuzzy = { like[<2>] <1> } >
matchEnd find( < fuzzy {'Rechnung'}{0.7} > ); loop</pre>
finds words similar to 'Rechnung' with a similarity of at least 0.7 (template calls with arguments work anywhere in the source since version 1.0.12)

### built-in templates

Scripal has templates for common searches (since version 1.0.12). Use them like your own templates, the name is case insensitive:
<pre>matchEnd find( < email > ); loop
matchEnd find( any( <ipv4> <url> ) ); loop
matchEnd find( 'IP: ' <ipv4> ':' int[1,65535] ); loop</pre>

| template | finds | examples | not found |
|---|---|---|---|
| `<email>` | e-mail addresses, also with non-ASCII letters (a practical form, not every RFC 5322 address) | `john.doe+x@mail.example.com`, `Ümlaut@bücher.de` | `a@b`, `bad@` |
| `<url>` | http, https and ftp URLs with host, port, path, query and fragment; a '.', ',', ')' ... at the end belongs to the sentence | `https://example.com/a?x=1#top`, `http://localhost:8080/p` | the last ')' of `.../Foo_(bar)` |
| `<ipv4>` | IPv4 addresses, each part 0..255 | `192.168.0.1` | `1.2.3.4.5`, `10.0.0.256`, `a1.2.3.4` |
| `<ipv6>` | IPv6 addresses: full, compressed with '::', with an IPv4 part | `2001:db8::1`, `::1`, `::ffff:192.0.2.1` | `std::vector`, `Class::def`, `12:30` |
| `<ip>` | `<ipv4>` or `<ipv6>` | `10.0.0.1`, `fe80::1` | |
| `<mac>` | MAC addresses with ':' or '-' | `00:1A:2b:3C:4d:5E`, `00-1a-2b-3c-4d-5e` | 5 or 7 groups, mixed separators |
| `<uuid>` | UUIDs (8-4-4-4-12 hex digits), any case | `123e4567-e89b-12d3-a456-426614174000` | a shorter or longer last group |
| `<isodate>` | ISO dates yyyy-mm-dd, year 1000..9999, month 1..12, day 1..31 | `2026-01-15` | `2026-13-01`, `2026-1-5`, `12026-01-15` |
| `<time>` | times h:mm, hh:mm, hh:mm:ss, hh:mm:ss.fraction, hours 0..23 | `7:05`, `23:59:59`, `10:30:00.123` | `24:00`, `10:60`, `12:30:45:11` |
| `<isodatetime>` | ISO date and time with 'T' or a space, optional zone Z, +hh:mm, -hhmm | `2026-01-15T10:30:00Z`, `2026-01-15 10:30` | `2026-01-15T25:00` |
| `<hexcolor>` | colors #rgb, #rgba, #rrggbb, #rrggbbaa | `#fff`, `#FFAA00` | `#abcde`, `#ggg` |
| `<semver>` | semantic versions with pre-release and build, optional 'v' | `1.2.3`, `v2.0.0-rc.1+build.5` | `1.2`, `1.2.3.4` |

- a value is not found as a part of a longer one: `<ipv4>` finds nothing in `1.2.3.4.5`, `<isodate>` nothing in `12026-01-15`
- the checks are of the form, not of the meaning: `<isodate>` finds `2026-02-31`, `<email>` does not know whether a domain exists
- limits: `<ipv6>` finds the last 8 groups of a longer colon chain (`1:2:...:9`) and skips addresses like `1::1` (a group of one digit before '::', else `x::y` in program code would be found); `<semver>` finds `v1.2.3` in `abcv1.2.3`
- a template of the same name that you define (`< email = { ... } >`, templates.set) is used instead of the built-in one; after templates.clear / reset the built-in one is used again; templates.toJSON with the name shows the source of a built-in template ("all" lists your own templates only)

## configuration

The configuration can be set with special methods. The configuration is bound to a thread: all Scripal objects in a thread share the same configuration.
Configuration data can also be given at the beginning of the source as % = { ... }; this configuration is only used for that object.<br> 
<pre>example: % = { "showCode" : true, "posSign" : "+"  } </pre>
The '=' is optional. A '%' in a text ('50%') or in a comment is no configuration; a '%' elsewhere must start % = { ... }, and the block must end with '}', otherwise the pattern does not compile (since version 1.0.12).<br>

If a config file exists at the default location, it is used implicitly. Create it by calling 
<pre>scripal -c reset</pre>

the default path is:<br>
**Linux** : ~/.config/scripal/scripal.cnf<br>
**MS Windows** : .\scripal.cnf<br>

config values:

- debugCompile                           : boolean, compile source with debug option (default: false)

- debugRun                               : boolean, run code with debug option (default: false)

- showCode                               : boolean, show compiled code (default: false)

- measureTime                            : boolean, if true, measure the process time in milliseconds (default: false)

- useEmpty                               : boolean, also store empty results in replace/split operations (default: false)

- translateDigits                        : boolean, set true to convert digits of the current language to 0,1 .., slight performance penalty (default: false)

- verboseResult                          : boolean, set true for very detailed results (default: false)

- locale                                 : string, sets decimalPoint and thousandsSep for a language, as config.setLocale: 'de' (1.234,5), 'fr' (1 234,5), 'de-CH' (1’234.5), 'en' (1,234.5); decimalPoint and thousandsSep given in the same configuration win; an unknown locale is an error; all languages: [number formats of languages](#number-formats-of-languages-locale) (since version 1.0.11)<br>
  <pre>example: % = { "locale": "de" }</pre>

- decimalPoint                           : character, decimal point of the current language (default: '.')

- thousandsSep                           : character, thousands separator of the current language (default: ',')<br>
  grouping is strict: 1 to 3 digits without a leading zero before the first separator, then groups of exactly 3 digits, none after the decimal point; otherwise the number ends before the separator: '1,234,567' and '1,500' are single numbers, '1,5' is 1 and 5, '150,5' is 150 and 5, '0,100' is 0 and 100. The groups of a number are not numbers of their own ([0,1000] finds nothing in '1,234,567'), except for embedded numbers. See [numbers in the text](#numbers-in-the-text) for lists, dates and versions

- posSign                                : character, + sign of the current language (default: '+')

- negSign                                : character, - sign of the current language (default: '-')

- encoding                               : integer, encoding used in the environment (default: ENC_DEFAULT to guess the best encoding), see the section **encodings** further down 

- logEncoding                            : integer, encoding used for logging (file or console) (default: ENC_DEFAULT to guess the best encoding), see the section **encodings** further down 

- maxFileSize                            : integer, maximum size in MB of a file to load for file matching, prevents out-of-memory errors (default: 1000) 

- patternNearest                         : integer, pattern used for nearest match and the attribute like (default: PATTERN_LEVENPLUS_WORD)<br>
PATTERN_LEVEN_WORD = 1 : Levenshtein distance, find similar word<br>
PATTERN_LEVENPLUS_WORD = 2: Levenshtein distance, optimized for word match<br>
PATTERN_LEVEN = 3 : Levenshtein distance, find similar phrase<br>
PATTERN_JARO = 100 : Jaro distance, find similar phrase<br>
PATTERN_JAROWINKLER = 101 : Jaro-Winkler distance, find similar phrase<br>
PATTERN_JAROWINKLER_WORD = 102 : Jaro-Winkler distance, find similar word<br>

- likeMin                                : number, minimum similarity (0..1) of the attribute like without brackets (default: 0.8); like[min] and like[min,max] win (since version 1.0.12)<br>
  <pre>example: % = { "likeMin": 0.7 }</pre>
  C++: config.set("likeMin", 0.7); C: configFromJSON, wrappers (Python, JavaScript, Java, C#): config.fromJSON with { "likeMin": 0.7 }

- patternBlock                           : integer, pattern used for block match (default: PATTERN_JARO)<br>
PATTERN_JARO = 100 : Jaro distance, compare blocks using the Jaro distance<br>
PATTERN_JAROWINKLER = 101 : Jaro-Winkler distance, compare blocks using the Jaro-Winkler distance<br>
PATTERN_JAROWINKLER_WORD = 102 : Jaro-Winkler distance, compare blocks using the word based Jaro-Winkler distance<br>

- positionType                           : integer, type of result positions (default: POS_UTF8)<br>
POS_UTF8 = 1: result positions are UTF-8 byte offsets, or NaN if another encoding is used (fast)<br>
POS_OFFSET = 2: result positions are byte offsets in the native encoding of the text<br>
POS_COUNT = 3: result positions are character counts (0,1..)<br>

- logChannel                             : string, log channel to use, 'default', 'stdout', 'buffer' or a file name (default: 'default')<br>
                                           'default': log to stdout in the Scripal binary, don't log in the Scripal library   

- pdfReader                              : string, path to the binary pdftotext (see the install document) (default: 'pdftotext')

- frmReader                              : string, path to the binary pandoc (see the install document) (default: 'pandoc')

- appPath                                : string, path to application data (templates) (default: '/usr/lib/scripal' or '/usr/lib64/scripal' under Linux, '..\\..\\' under Windows)

- sentenceEnd                            : array, end-of-sentence signs (default: '.', '!', '?')

- separators                             : array, word separators (default: ' ', '.', '!', '?', ',', ';', ':', '/', '(', ')', '[', ']', '{', '}')

- abbreviations                          : array, abbreviations to distinguish a word from the end of a sentence (default: empty)

##  encodings

Scripal uses UTF-8 internally, so matching a UTF-8 string or file is the fastest operation. 
It supports various other encodings: UTF-16BE, UTF-16LE, UTF-32BE, UTF-32LE, Latin and Windows code pages. 

The internal encodings are:

* ENC_DEFAULT  = 1   , use the encoding given in config.encoding; for files, a byte order mark (UTF-8, UTF-16, UTF-32) is detected first, and a file without one that is not valid UTF-8 is read as Windows-1252 (a superset of the printable Latin-1 characters) if the default encoding is UTF-8. Be careful: the encoding of a console is sometimes not specified, we recommend Windows Terminal and PowerShell with UTF-8 encoding  
* ENC_UTF8     = 2   , UTF-8
* ENC_UTF16L   = 3   , UTF-16LE
* ENC_UTF16B   = 4   , UTF-16BE
* ENC_UTF32L   = 5   , UTF-32LE
* ENC_UTF32B   = 6   , UTF-32BE
* ENC_ASCII    = 10  , ASCII, extended ASCII (up to 255)
* ENC_CP932    = 11  , CP932 DBCS, Japanese characters
* ENC_CP936    = 12  , CP936 DBCS, simplified Chinese characters
* ENC_CP949    = 13  , CP949 DBCS, Korean characters
* ENC_CP950    = 14  , CP950 DBCS, traditional Chinese characters (Big5)
* ENC_LATIN1   = 30  , Western Europe Latin-1, ISO 8859-1
* ENC_LATIN2   = 31  , Central Europe Latin-2, ISO 8859-2
* ENC_LATIN9   = 32  , Western Europe Latin-9, ISO 8859-15
* ENC_WIN874   = 50  , Windows Codepage 874, Thai characters
* ENC_WIN1250  = 51  , Windows Codepage 1250, Central Europe
* ENC_WIN1251  = 52  , Windows Codepage 1251, Cyrillic
* ENC_WIN1252  = 53  , Windows Codepage 1252, Western Europe
* ENC_WIN1253  = 54  , Windows Codepage 1253, Greek
* ENC_WIN1254  = 55  , Windows Codepage 1254, Turkish
* ENC_WIN1255  = 56  , Windows Codepage 1255, Hebrew
* ENC_WIN1256  = 57  , Windows Codepage 1256, Arabic
* ENC_WIN1257  = 58  , Windows Codepage 1257, Baltic
* ENC_WIN1258  = 59  , Windows Codepage 1258, Vietnamese

