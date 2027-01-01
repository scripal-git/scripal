// Copyright © 2025 Oliver Flick + Miroslaw Kuziemski
// License:  BSL 1.0

// Scripal syntax guide for AI agents. Served by the scripal_syntax_guide tool
// and the scripal://syntax resource. Keep examples verified against the library.

"use strict";

const SHORT_INSTRUCTIONS = `Scripal is a deterministic text matcher, a readable alternative to regex, which understands numbers and number ranges.
Use it whenever you need exact answers about text instead of eyeballing it: numbers in a range, IDs, dates, IP addresses, counts, fuzzy/similar words, text similarity.
Quick start: scripal_find_numbers needs no syntax. For anything else write a pattern for scripal_match, e.g.
  matchEnd find( int[380,1400] ); loop          -> every integer from 380 to 1400
  matchEnd find( 'ATX-' int[103,206] ); loop    -> IDs ATX-103 .. ATX-206
If a pattern fails to compile, read the error (it marks the position with ->>>), or call scripal_check_pattern / scripal_syntax_guide.
To change files use scripal_replace_file, scripal_replace_files, scripal_split_file or scripal_convert_file: they keep a .bak backup;
run them with dry_run=true first and show the user what will change.`;

const SYNTAX_GUIDE = `# Scripal pattern syntax (cheat sheet)

A pattern is a small program run left to right over the text. Statements end with ';' or a newline. Comments: // ...

## The one idiom you need most
    matchEnd find( OPERANDS ); loop
= "find every place where OPERANDS match, store each as a result". Without 'loop' only the first hit is returned.

## Operators (statements)
- match OPD        match at the current position, keep the result open (to extend it)
- matchEnd OPD     match and store the result
- end              store the open result up to the end of the last match
- tag 'label'      label the result just stored: matchEnd find( ... ); tag 'id'; loop  (before matchEnd: labels the next results)
- loop             repeat from the start (or the preceding { } block) until end of text
- ifMatch S | ifNomatch S | else S    conditionals; S may be a { } block
- name #x#         remember the result as name #x#, reuse it later as an operand: find( #x# )
- reset, moveon N, exit

## Operands
- 'text' "text" \`text\`   literal text           ~'text'  ignore case
- 'isn\\'t'                 a backslash escapes the delimiter (\\' \\" \\\`) and itself (\\\\), other backslashes stay ('C:\\temp')
- 380                      a number (as a whole word)
- [1,200]                  any number in range (ints and decimals)
- [1900,@]                 @ = infinity: every number from 1900 on
- int[@,-1]                @ as the start: no lower limit, here every negative integer
- int[-200,200]            integers only
- embedded[0,255]          digits anywhere, also inside words: A17, ID45ctx, #45, hgf-300-GHT (no decimal point)
- hex[1,ff00] oct[..] bin[..]   number bases (bounds in that base); hex finds 0x1F and 1F, bin 0b101;
                           embedded hex[1,ff00] finds 1F in 0x1F, not e in value
                           (words of hex letters only, like cafe or bad, are valid hex numbers)
- numbers: 1,234.5 -3 .5 1e5 2.5E-3 are numbers; '5.' at a sentence end is 5; '1,2,3' is a list (1, 2, 3);
                           1.2.3, 192.168.0.1 and 31.12.2026 are no numbers (use embedded for their parts)
- word letter digit char char[65,90] space blank(all whitespace) eol
- bow eow bos eos bol bot eot   begin/end of word, sentence, line, text (positions only)
- #name#                   text remembered with the name operator
- like 'Rechnung'          similar words (fuzzy, case insensitive, whole words): finds Rechnunq, RECHNUNGEN;
                           like[0.7] 'x' minimum similarity (default 0.8, config likeMin),
                           like[0.8,0.99] 'x' similar but not identical, like 'New York' as many words as the term,
                           like #name#; the result tag holds the similarity: similarity=0.88

## Logical operands
- all( a b c )        a, then b, then c, in this order (default for plain parentheses)
- any( a b c )        one of them (OR)
- every( a b c )      all of them, any order
- each( a b c )       as many as possible, in order
- find( ... )         scan forward until it matches
- findAt[min,max]( ... )   find only min..max characters ahead
- repeat[min,max]( ... )   repetition; repeat[3]( digit ) = exactly 3 digits
- isWord(..) isUpper(..) isLower(..) int isNumber[min,max](..)
- break( x )          inside find(): abort the search when x is seen

## Attributes (prefix an operand)
~ ignore case | ! not | try (optional) | at / skip / test (match without producing a result) |
unless 'x' (only if not preceded by x) | last / notlast (condition for the last repetition) |
like 'x' / like[min] 'x' / like[min,max] 'x' (similar words, see Operands)

## Templates (reusable fragments, like macros)
    < road = { any( ~'street' ~'avenue' ~'road' ) } >
    matchEnd find( int[1,99999] blank word blank < road > ); loop
built-in templates (1.0.12+): <email> <url> <ipv4> <ipv6> <ip> <mac> <uuid> <isodate> (yyyy-mm-dd)
<time> (h:mm[:ss[.f]]) <isodatetime> <hexcolor> <semver>; not found inside a longer value (1.2.3.4.5),
form only (2026-02-31 is found); a template of the same name you define replaces the built-in one
    matchEnd find( any( <email> <url> ) ); loop

## Inline configuration (first line of the pattern)
    % = { "locale": "de" }
number format of a language: de, es, it, nl (1.234,5), fr, ru, pl, sv (1 234,5), de-CH (1’234.5);
or set the characters yourself: % = { "decimalPoint": ",", "thousandsSep": "." }
minimum similarity of like: % = { "likeMin": 0.7 }; algorithm: % = { "patternNearest": 102 } (Jaro-Winkler, more tolerant)

## Verified examples
- integers 100..200 ............ matchEnd find( int[100,200] ); loop
- any numbers 1..200 (incl. 7.5)  matchEnd find( [1,200] ); loop
- negative range ................ matchEnd find( int[-100,-10] ); loop
- numbers after a prefix (A17) .. matchEnd find( embedded[0,9999] ); loop
- e-mail addresses ............. matchEnd find( <email> ); loop
- IPv4 with a port .............. matchEnd find( <ipv4> ':' int[1,65535] ); loop
- hex 0001..ff00 in 0x01e6 ...... matchEnd find( embedded hex[1,ff00] ); loop
- IDs ATX-4-103..ATX-4-206 ...... matchEnd find( 'ATX-4-' int[103,206] ); loop
- IPv4 addresses ................ matchEnd find( embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] ); loop
- dates 1900-2099 (y.m.d) ....... matchEnd find( embedded[1900,2099] '.' embedded[1,12] '.' embedded[1,31] ); loop
- US phone (123) 456-7890 ....... matchEnd find( '(' repeat[3]( digit ) ') ' repeat[3]( digit ) '-' repeat[4]( digit ) ); loop
- words starting with 'a' ....... match find( bow 'a' ); ifMatch matchEnd find( eow ); loop
- any of several words .......... matchEnd find( any( ~'city' ~'town' ) ); loop
- 'bee' unless after 'honey ' ... matchEnd find( unless 'honey ' 'bee' ); loop
- label results ................. matchEnd find( int[1,9] ); tag 'digit'; loop
- similar words (OCR errors) .... matchEnd find( like 'Rechnung' ); loop
- fuzzy word + number ........... matchEnd find( like 'Rechnung' blank 'Nr.' blank int[1000,99999] ); loop
- similar, not identical ........ matchEnd find( like[0.8,0.99] 'Rechnung' ); loop
- similar phrase ................ matchEnd find( like 'New York' ); loop
- split on space/comma/dot ...... match find( any(' ' ',' '.') ); ifMatch end; loop      (use with scripal_split)

## Results
Each result has the matched text, line, column (1-based, in characters) and byte positions.
Byte positions are inclusive [first byte, last byte] in UTF-8; -1 means "open"/no position (e.g. bow returns only a start).

## Tips
- Numbers are matched as numbers, not digits: int[380,1400] does NOT match 1401 or 13800. No digit-by-digit regex needed.
- A bare number/range matches numbers not preceded by a letter; letters may follow (45 in '45kg', 7.5 in '7.5kg').
  Use embedded for numbers inside words or after letters/symbols (A17, ID45ctx, #45).
- A number right after matched text is taken as is: 'ATX-' int[103,206] finds ATX-103, 'ATX' int[103,206] finds ATX103.
- like compares whole words at word starts: put blank between a like operand and the next operand.
  For a list of similar words in a text without a pattern, scripal_find_similar is simpler.
- Use scripal_check_pattern with a sample text and debug=true to see how a pattern executes step by step.
`;

module.exports = { SHORT_INSTRUCTIONS, SYNTAX_GUIDE };
