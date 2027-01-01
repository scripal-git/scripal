# Scripal templates

A template is a named piece of a pattern: write it once and use it by its name, like a function.
Scripal comes with templates for the values programmers search for most often, ready to use in every pattern (since version 1.0.12).
You can also write your own; see [templates in the language reference](/docs/Language.md#templates) for definitions and arguments.

every e-mail address:
```
matchEnd find( <email> ); loop
```
e-mail addresses and URLs:
```
matchEnd find( any( <email> <url> ) ); loop
```
an IPv4 address with a port:
```
matchEnd find( <ipv4> ':' int[1,65535] ); loop
```
a date and a time:
```
matchEnd find( <isodate> blank <time> ); loop
```

`matchEnd find( <ipv4> ':' int[1,65535] ); loop` on *10.0.0.1:8080 10.0.0.2:99999 1.2.3.4.5:80 192.168.0.1:443* finds `10.0.0.1:8080` and `192.168.0.1:443`: 99999 is not a port, and 1.2.3.4.5 is no IPv4 address.

## using a template

- write the name in angle brackets: `<ipv4>`; blanks and case don't matter: `< IPv4 >` is the same
- a template is one operand: use it in find, any, all, repeat, with try, test, skip ..., and combine it with numbers, texts and other templates
- templates need no setup: they are part of the library and available as soon as it is loaded, in every language (C++, C, Python, Java, C#, JavaScript, the command line and the MCP server)
- your own templates may use them:
```
< endpoint = { <ipv4> ':' int[1,65535] } >
matchEnd find( 'server ' <endpoint> ); loop
```
  finds `server 10.0.0.1:8080` in *server 10.0.0.1:8080, client 10.0.0.2:80*
- a longer template may go over several lines, with comments:
```
< logEntry = {
  // date, time, level and the client address
  all( <isodate> blank <time> blank
       any( 'ERROR' 'WARN' )        // only problems
       blank 'from ' <ip> )
} >
matchEnd find( <logEntry> ); loop
```
  in the log
```
2026-01-15 10:30:00 INFO from 10.0.0.1
2026-01-15 10:31:12 ERROR from 10.0.0.7
2026-01-15 10:32:40 WARN from fe80::1
2026-13-01 10:33:00 ERROR from 10.0.0.8
```
  it finds `2026-01-15 10:31:12 ERROR from 10.0.0.7` and `2026-01-15 10:32:40 WARN from fe80::1`: the first line is only INFO, the last one has no valid date (month 13).<br>
  Comments and empty lines of the body are removed, and a line break inside ( ) or [ ] counts as a blank. That is why the parts are enclosed in all( ... ): a line break outside brackets ends a statement, as everywhere in a pattern. See [templates in the language reference](/docs/Language.md#templates).

## built-in templates

### network

| template | finds | examples | not found |
|---|---|---|---|
| `<ipv4>` | IPv4 addresses, each part 0..255 | `192.168.0.1`, `10.0.0.255` | `1.2.3.4.5`, `10.0.0.256`, `999.1.1.1`, `a1.2.3.4` |
| `<ipv6>` | IPv6 addresses: full, compressed with '::', with an IPv4 part | `2001:db8::1`, `::1`, `::`, `::ffff:192.0.2.1` | `std::vector`, `Class::def`, `12:30` |
| `<ip>` | `<ipv4>` or `<ipv6>` | `10.0.0.1`, `fe80::1` | |
| `<mac>` | MAC addresses with ':' or '-' | `00:1A:2b:3C:4d:5E`, `00-1a-2b-3c-4d-5e` | 5 or 7 groups, mixed separators `00:1a-2b:...` |
| `<email>` | e-mail addresses, also with non-ASCII letters | `john.doe+x@mail.example.com`, `Ümlaut@bücher.de` | `a@b`, `bad@` |
| `<url>` | http, https and ftp URLs with host, port, path, query and fragment | `https://example.com/a?x=1#top`, `http://localhost:8080/p` | `www.example.com` (no scheme) |

### identifiers and versions

| template | finds | examples | not found |
|---|---|---|---|
| `<uuid>` | UUIDs (8-4-4-4-12 hex digits), any case, also in braces | `123e4567-e89b-12d3-a456-426614174000` | a shorter or longer last group |
| `<semver>` | semantic versions with pre-release and build, optional 'v' | `1.2.3`, `v2.0.0-rc.1+build.5`, `10.20.30-alpha` | `1.2`, `1.2.3.4` |
| `<hexcolor>` | colors #rgb, #rgba, #rrggbb, #rrggbbaa | `#fff`, `#FFAA00`, `#12345678` | `#abcde`, `#ggg`, `#1234567` |

### date and time

| template | finds | examples | not found |
|---|---|---|---|
| `<isodate>` | ISO dates yyyy-mm-dd, year 1000..9999, month 1..12, day 1..31 | `2026-01-15`, `1999-12-31` | `2026-13-01`, `2026-1-5`, `12026-01-15` |
| `<time>` | times h:mm, hh:mm, hh:mm:ss, hh:mm:ss.fraction, hours 0..23 | `7:05`, `23:59:59`, `10:30:00.123` | `24:00`, `10:60`, `12:30:45:11` |
| `<isodatetime>` | ISO date and time with 'T' or a space, optional zone Z, +hh:mm, -hhmm | `2026-01-15T10:30:00Z`, `2026-01-15 10:30`, `2026-01-15T10:30:00.5+01:00` | `2026-01-15T25:00` |

## what the templates check

- **whole values:** a value is not found as a part of a longer one: `<ipv4>` finds nothing in `1.2.3.4.5`, `<isodate>` nothing in `12026-01-15`, `<uuid>` nothing in a UUID with a 13-digit last group
- **punctuation:** a '.', ',', ')' ... after a value belongs to the sentence: `see https://example.com/docs.` gives `https://example.com/docs`, `mail ok@x.de.` gives `ok@x.de`
- **form, not meaning:** `<isodate>` finds `2026-02-31`, `<email>` does not know whether a domain exists, `<ip>` does not know whether an address is reachable
- **limits:**
  - `<email>` is a practical form, not every address RFC 5322 allows (no quoted names, no IP addresses as domain)
  - `<url>` needs a scheme (http, https, ftp) and does not include a ')' at the end: `.../Foo_(bar)` gives `.../Foo_(bar`
  - `<ipv6>` skips addresses with a single-character group before '::' like `1::1` (else `x::y` in program code would be found), excludes a zone (`fe80::1%eth0` gives `fe80::1`) and finds the last 8 groups of a longer colon chain
  - `<semver>` finds `v1.2.3` in `abcv1.2.3`

## your own templates and the built-in ones

- a template of the same name that you define is used instead of the built-in one, in a source (`< email = { ... } >`) or with templates.set
- templates.clear(name) and templates.reset() remove your own templates only; then the built-in one is used again
- templates.get(name) gives the source of a built-in template, a good start for your own variant; templates.toJSON with names includes built-in templates, "all" lists your own templates only
- templates.store saves your own templates only

The built-in templates are written in Scripal itself. For example `templates.get("isodate")` gives:
```
all( unless any( letter '.' '/' ) embedded[1000,9999] '-' isNumber[1,12]( repeat[2]( digit ) ) '-' isNumber[1,31]( repeat[2]( digit ) )
  any( eot !any( digit all( any( '-' '.' '/' ) digit ) ) ) )
```
`unless` checks the character before the date, `embedded[1000,9999]` reads the year, `isNumber[1,12]` checks the month, and `any( eot !any( ... ) )` makes sure no further digit or date part follows.

## speed

The templates run in linear time like every Scripal pattern. As a guide, searching a 4.5 MB text takes about 0.6 to 1 second with `<url>`, `<ipv4>`, `<isodate>` or `<time>`, and 2 to 3 seconds with `<email>`, `<ipv6>`, `<ip>` or `<uuid>`, which try more at every position.
