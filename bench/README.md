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

## Results (Intel i5-1335U, Linux, Scripal 1.0.7 with the findNumber quick exit)

In memory, 10 MB, median of 3 runs, time in ms (all engines found identical matches):

| Task | Scripal | PCRE2 JIT | PCRE2 | Boost | std::regex |
|---|---:|---:|---:|---:|---:|
| literal `'timeout'` | 5.4 | 0.4 | 9.7 | 13.4 | 99 |
| words, ignore case `any( ~'error' ~'fatal' ~'panic' )` | 5212 | 16.8 | 55 | 47 | 332 |
| `int[380,1400]` | 1067 | 19.1 | 102 | 498 | – |
| `int[-20,-5]` | 1075 | 2.2 | 7.5 | 314 | – |
| `[0.5,3]` | 1095 | 18.5 | 100 | 513 | – |
| `'ATX-' int[103,206]` | 569 | 1.7 | 6.5 | 10.9 | 100 |
| `int[800,@] ' ms'` | 1076 | 15.1 | 114 | 512 | – |
| IPv4 with `embedded[0,255]` | 1215 | 23.6 | 157 | 512 | – |
| words starting with `ack` | 880 | 1.3 | 19.4 | 499 | – |
| fuzzy `acknowledgement` 0.8 | 4128 | – | – | – | – |

`–`: std::regex has no lookbehind; fuzzy search has no regex equivalent.

Files, 20 MB in 200 files, wall clock including process start, ms:

| Task | Scripal CLI | grep -P |
|---|---:|---:|
| literal | 284 | 13 |
| words, ignore case | 8399 | 49 |
| `int[380,1400]` | 2386 | 76 |
| `int[-20,-5]` | 2178 | 25 |
| `[0.5,3]` | 2315 | 71 |
| `'ATX-' int[103,206]` | 1089 | 19 |
| `int[800,@] ' ms'` | 2170 | 42 |
| IPv4 | 2412 | 61 |
| words starting with `ack` | 2247 | 18 |
| fuzzy word | 6101 | – |

## What the numbers say

- **Correctness:** for every task the regex engines found exactly Scripal's matches, but the regexes needed for that are long and subtle (see `tasks.tsv`). The int range alone needs two nested lookbehinds and two lookaheads to match Scripal's rules.
- **Speed:** Scripal is fast for literals (faster than the PCRE2 interpreter and Boost), but 50 to 100 times slower than PCRE2 JIT and grep for number ranges, and about 300 times slower for case-insensitive word alternatives. It scales linearly (1 MB: 184 ms, 10 MB: 1843 ms for `int[380,1400]` before the quick exit).
- **In practice:** 10 to 20 MB per second is fast enough for the files an AI agent typically searches (a few MB), but not for scanning large repositories.

## Where Scripal spends the time (callgrind, `int[380,1400]`)

Before the quick exit in `findNumber`:

- 42 % `findEOS`: the end-of-sentence check ran for almost every position of a `find()`, before checking whether a number starts there at all. Building strings with `TFAccess::substr` inside it cost another 22 %.
- 24 % `__tls_init`: every access to the `thread_local` global `config` goes through a TLS wrapper function in the shared library.

The quick exit (return early if the character cannot start a number) removed the first point: number tasks became 1.7 times faster with identical results. What is left:

- `isDigit` with Unicode property lookup for every character (11 %), a fast path for ASCII would help
- `thread_local config` access (10 %), e.g. copy the needed values into the object once per match
- position stepping and operand bookkeeping per character (`movePos`, `getNextCP`, `matchLogical`)
- `any( ~'a' ~'b' )` inside `find()`: no quick skip to candidate positions as for a plain text operand

Also found while building the benchmark: `libscripal.so` exports Poco's bundled PCRE2 (`pcre2_*`, built without JIT). A program that loads `libscripal.so` and uses the system PCRE2 can get the wrong one depending on the link order (see `build.sh`).
