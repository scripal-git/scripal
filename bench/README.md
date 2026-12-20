# Scripal vs. regex benchmark

Measures how fast Scripal finds the same matches as regular expressions, for typical AI agent searches: literals, words, number ranges, IDs, IP addresses and fuzzy words.

Every regex engine must find **exactly the same matches** as Scripal (same start and end), otherwise the run reports `DIFF`. The regexes in [tasks.tsv](tasks.tsv) therefore reproduce Scripal's number rules, which also shows how much regex it takes to express a Scripal range.

## Files

| File | Purpose |
|---|---|
| [gen_corpus.py](gen_corpus.py) | generates a deterministic test text: log lines, invoices, sensor data, prose with umlauts and misspellings |
| [tasks.tsv](tasks.tsv) | the tasks: Scripal pattern and equivalent regex |
| [bench.cpp](bench.cpp) | in memory: Scripal vs. PCRE2 (JIT and interpreter), Boost.Regex, std::regex |
| [bench_files.py](bench_files.py) | files on disk, end to end: Scripal command line vs. ripgrep and GNU grep |
| [build.sh](build.sh) | builds `bench` against `cmake-build/libscripal.so` |

## Running it

Needs `g++`, `libpcre2-dev`, `libboost-regex-dev`, and optionally `ripgrep` (`sudo apt install ripgrep`).

```bash
cmake --build cmake-build --target so_scripal    # the library the benchmark links against
cmake --build cmake-build --target scripal       # the command line tool for bench_files.py
bench/build.sh

# in memory, 10 MB
bench/gen_corpus.py --size 10 --out /tmp/corpus10.txt
bench/bench /tmp/corpus10.txt --runs 5 --csv mem.csv

# files, 20 MB in 200 files
bench/gen_corpus.py --size 20 --files 200 --out /tmp/corpus20
bench/bench_files.py /tmp/corpus20 --runs 3 --csv files.csv
```

Options: `--only int_range,ipv4` runs selected tasks, `--no-std` skips the slow std::regex, `--csv` writes the results to a file. The exit code is 1 if any engine finds different matches than Scripal.

To add a task, add a line to `tasks.tsv`: name, `match`, Scripal pattern, regex (tab separated).

## Results (Intel i5-1335U, Linux, Scripal 1.0.7 with the optimizations below)

In memory, 10 MB, median of 3 runs, time in ms (all engines found identical matches):

| Task | Scripal | PCRE2 JIT | PCRE2 | Boost | std::regex |
|---|---:|---:|---:|---:|---:|
| literal `'timeout'` | 4.8 | 0.4 | 9.7 | 13.4 | 99 |
| words, ignore case `any( ~'error' ~'fatal' ~'panic' )` | 989 | 16.8 | 55 | 47 | 332 |
| `int[380,1400]` | 645 | 19.1 | 102 | 498 | – |
| `int[-20,-5]` | 648 | 2.2 | 7.5 | 314 | – |
| `[0.5,3]` | 657 | 18.5 | 100 | 513 | – |
| `'ATX-' int[103,206]` | 301 | 1.7 | 6.5 | 10.9 | 100 |
| `int[800,@] ' ms'` | 647 | 15.1 | 114 | 512 | – |
| IPv4 with `embedded[0,255]` | 728 | 23.6 | 157 | 512 | – |
| words starting with `ack` | 520 | 1.3 | 19.4 | 499 | – |
| fuzzy `acknowledgement` 0.8 | 2125 | – | – | – | – |

`–`: std::regex has no lookbehind; fuzzy search has no regex equivalent.

Files, 20 MB in 200 files, wall clock including process start, ms:

| Task | Scripal CLI | grep -P |
|---|---:|---:|
| literal | 259 | 13 |
| words, ignore case | 2144 | 49 |
| `int[380,1400]` | 1558 | 76 |
| `int[-20,-5]` | 1351 | 25 |
| `[0.5,3]` | 1510 | 71 |
| `'ATX-' int[103,206]` | 800 | 19 |
| `int[800,@] ' ms'` | 1353 | 42 |
| IPv4 | 1524 | 61 |
| words starting with `ack` | 1279 | 18 |
| fuzzy word | 3378 | – |

## What the numbers say

- **Correctness:** for every task the regex engines found exactly Scripal's matches, but the regexes needed for that are long and subtle (see `tasks.tsv`). The int range alone needs two nested lookbehinds and two lookaheads to match Scripal's rules.
- **Speed:** Scripal is fast for literals (faster than the PCRE2 interpreter and Boost), but about 30 times slower than PCRE2 JIT and 6 times slower than the PCRE2 interpreter for number ranges, and about 60 times slower than PCRE2 JIT for case-insensitive word alternatives. It scales linearly with the text size.
- **In practice:** 13 to 25 MB per second is fast enough for the files an AI agent typically searches (a few MB), but not for scanning large repositories.

## Optimizations so far (identical results)

Found with callgrind; all test suites give the same output before and after, and every regex engine still finds exactly Scripal's matches.

| Change | Effect |
|---|---|
| `findNumber`: return early if the character cannot start a number (the end-of-sentence check `findEOS` ran for almost every position before) | number ranges 1.7x faster |
| `matchText`: compare the first character before building strings; `upperText`: ASCII fast path (was a full Unicode conversion through Poco for every position) | `~'word'` 5x faster |
| `getCP`, `getCPSize`, `isDigit`, `isLetter`, `isAlphaNum`: ASCII fast paths (were Poco Unicode tables, `std::set` lookups and a new `UTF8Encoding` object per call) | all tasks about 1.3 to 1.5x faster |
| `findNumber`: fetch the `thread_local` config once per call; `clearError`: assign the error strings only if they are not empty (called by every `TFAccess::substr`) | |

Together, `int[380,1400]` on 10 MB went from 1843 ms (1.0.7) to 645 ms, case-insensitive words from 5212 ms to 989 ms.

What is left (each a few percent): operand bookkeeping per position (`matchLogical`, `matchOpd`, `saveState`/`restoreState`), `thread_local` access in other functions, and `any( ~'a' ~'b' )` inside `find()` having no quick skip to candidate positions as a plain text operand has.

Also found while building the benchmark: `libscripal.so` exports Poco's bundled PCRE2 (`pcre2_*`, built without JIT). A program that loads `libscripal.so` and uses the system PCRE2 can get the wrong one depending on the link order (see `build.sh`).
