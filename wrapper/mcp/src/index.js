#!/usr/bin/env node
// Copyright © 2025 Oliver Flick + Miroslaw Kuziemski
// License:  BSL 1.0

// Scripal MCP server: exposes Scripal text matching to AI agents over stdio.

"use strict";

// stdout carries the MCP protocol; route any stray console output to stderr
console.log = console.error;
console.info = console.error;
console.debug = console.error;

const { McpServer } = require("@modelcontextprotocol/sdk/server/mcp.js");
const { StdioServerTransport } = require("@modelcontextprotocol/sdk/server/stdio.js");
const { z } = require("zod");

const engine = require("./engine");
const { SHORT_INSTRUCTIONS, SYNTAX_GUIDE } = require("./syntax");
const pkg = require("../package.json");

const READ_ONLY = { readOnlyHint: true, destructiveHint: false, idempotentHint: true, openWorldHint: false };
// tools that change files: clients ask the user before each call
const WRITES = { readOnlyHint: false, destructiveHint: true, idempotentHint: false, openWorldHint: false };

// ---------------------------------------------------------------------------
// helpers

function ok(data) {
  return { content: [{ type: "text", text: JSON.stringify(data, null, 1) }] };
}

function fail(message) {
  return { isError: true, content: [{ type: "text", text: message }] };
}

function handle(fn) {
  return async (args) => {
    try {
      return ok(fn(args));
    } catch (e) {
      if (e instanceof engine.PatternError) {
        const where = e.position !== undefined ? ` at byte ${e.position}` : "";
        return fail(
          `Pattern error${where}: ${e.message}\n${e.detail}\n` +
          `(->>> marks the error position.) Call scripal_syntax_guide for the syntax, ` +
          `or scripal_check_pattern to test a fix.`
        );
      }
      if (e instanceof engine.InputError) return fail(e.message);
      return fail(`Unexpected error: ${e && e.message ? e.message : String(e)}`);
    }
  };
}

function oneSource({ text, file }) {
  const hasText = typeof text === "string";
  const hasFile = typeof file === "string" && file !== "";
  if (hasText === hasFile) throw new engine.InputError("Provide exactly one of 'text' or 'file'.");
}

const textOrFile = {
  text: z.string().optional().describe("Text to scan. Give either text or file."),
  file: z.string().optional().describe("Path of a file to scan (UTF-8, UTF-16/32 with BOM, or legacy encodings). Give either text or file."),
};

// options of the tools that change files
const writeOptions = {
  out: z.string().optional().describe("Write the result to this file instead of changing the file in place. Its folder must exist."),
  overwrite: z.boolean().optional().describe("With out: replace an existing file (default false)."),
  backup: z.boolean().optional().describe("In place: keep the original as <file>.bak, or .bak1, .bak2 ... if that exists (default true)."),
  dry_run: z.boolean().optional().describe("Only report what would change, write nothing (default false). Use it first on important files."),
};

const maxResults = (def) =>
  z.number().int().min(1).max(10000).optional()
    .describe(`Maximum results to return (default ${def}). 'total' always reports the full count.`);

// ---------------------------------------------------------------------------
// server

function createServer() {
  const server = new McpServer(
    { name: "scripal", title: "Scripal text matcher", version: pkg.version },
    { instructions: SHORT_INSTRUCTIONS }
  );

  server.registerTool("scripal_find_numbers", {
    title: "Find numbers in a range",
    description:
      "Find every number in a text or file, optionally limited to a range, exactly and deterministically " +
      "(no regex, no guessing). Handles integers, decimals, negatives, hex/octal/binary, and numbers embedded " +
      "after a prefix like 'A17', '#45' or '0x1F' (set embedded=true). Returns each number with line, column and the " +
      "Scripal pattern used, so you can refine it with scripal_match.",
    inputSchema: {
      ...textOrFile,
      min: z.union([z.number(), z.string()]).optional().describe("Lower bound, inclusive. Omit for no lower bound. Use a string for hex/oct/bin, e.g. 'ff'."),
      max: z.union([z.number(), z.string()]).optional().describe("Upper bound, inclusive. Omit for no upper bound."),
      kind: z.enum(["any", "int", "hex", "oct", "bin"]).optional()
        .describe("'any' = integers and decimals (default), 'int' = integers only, or a number base."),
      embedded: z.boolean().optional()
        .describe("Also find numbers right after letters/symbols (17 in 'A17', 45 in '#45'). Default false: numbers not preceded by a letter (units after them are fine: 45 in '45kg')."),
      locale: z.string().optional()
        .describe("Number format of the text, as a language: 'de', 'es', 'it', 'nl' (1.234,5), 'fr', 'ru', 'pl', 'sv' (1 234,5), 'de-CH' (1’234.5). " +
          "Default: English format (1,234.5). min and max are always written with '.' as the decimal point."),
      max_results: maxResults(100),
    },
    annotations: { title: "Find numbers in a range", ...READ_ONLY },
  }, handle((a) => {
    oneSource(a);
    const pattern = engine.numberPattern({ min: a.min, max: a.max, kind: a.kind, embedded: a.embedded, locale: a.locale });
    const res = engine.match({ pattern, text: a.text, file: a.file, maxResults: a.max_results ?? 100 });
    return { pattern, ...res };
  }));

  server.registerTool("scripal_match", {
    title: "Match a Scripal pattern",
    description:
      "Run a Scripal pattern over a text or file and return every match with line, column, byte range and tag. " +
      "Scripal is a readable regex alternative that understands numbers and ranges. Typical pattern: " +
      "matchEnd find( OPERANDS ); loop. Examples: matchEnd find( int[380,1400] ); loop | " +
      "matchEnd find( 'ATX-' int[103,206] ); loop | " +
      "matchEnd find( embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] ); loop (IPv4) | " +
      "matchEnd find( any( ~'city' ~'town' ) ); loop. Call scripal_syntax_guide for the full syntax. " +
      "Set debug=true to get an execution trace.",
    inputSchema: {
      pattern: z.string().min(1).describe("Scripal source, e.g. \"matchEnd find( int[100,200] ); loop\""),
      ...textOrFile,
      max_results: maxResults(100),
      debug: z.boolean().optional().describe("Return a step-by-step execution trace (debug_trace)."),
    },
    annotations: { title: "Match a Scripal pattern", ...READ_ONLY },
  }, handle((a) => {
    oneSource(a);
    return engine.match({ pattern: a.pattern, text: a.text, file: a.file, maxResults: a.max_results ?? 100, debug: a.debug });
  }));

  server.registerTool("scripal_find_similar", {
    title: "Find similar words",
    description:
      "Fuzzy search: find words or phrases in a text or file that are similar to a query (edit distance), " +
      "e.g. misspellings, variants, OCR errors. Each result has a similarity from 0 to 1 (1 = identical); best first.",
    inputSchema: {
      query: z.string().min(1).describe("The word or phrase to look for."),
      ...textOrFile,
      min_similarity: z.number().min(0).max(1).optional().describe("Only return results at least this similar (default 0.7)."),
      max_results: maxResults(50),
    },
    annotations: { title: "Find similar words", ...READ_ONLY },
  }, handle((a) => {
    oneSource(a);
    return engine.findSimilar({
      query: a.query, text: a.text, file: a.file,
      minSimilarity: a.min_similarity ?? 0.7, maxResults: a.max_results ?? 50,
    });
  }));

  server.registerTool("scripal_compare", {
    title: "Compare two texts",
    description:
      "Measure how similar two texts or files are (Jaro distance over the whole block). " +
      "Returns similarity from 0 (unrelated) to 1 (identical). Useful to detect near-duplicates or check how much a text changed.",
    inputSchema: {
      a: z.string().optional().describe("First text."),
      b: z.string().optional().describe("Second text."),
      a_file: z.string().optional().describe("Path of the first file (instead of a)."),
      b_file: z.string().optional().describe("Path of the second file (instead of b)."),
    },
    annotations: { title: "Compare two texts", ...READ_ONLY },
  }, handle((args) => {
    const fs = require("fs");
    const side = (t, f, name) => {
      if ((typeof t === "string") === (typeof f === "string" && f !== "")) {
        throw new engine.InputError(`Provide exactly one of '${name}' or '${name}_file'.`);
      }
      if (typeof t === "string") return t;
      const { abs, size } = engine.checkPath(f, "file");
      if (size > 50 * 1024 * 1024) throw new engine.InputError(`'${abs}' is too large to compare`);
      return fs.readFileSync(abs, "utf8");
    };
    const a = side(args.a, args.a_file, "a");
    const b = side(args.b, args.b_file, "b");
    if (a === "" || b === "") return { similarity: a === b ? 1 : 0 };
    return engine.compare({ a, b });
  }));

  server.registerTool("scripal_replace", {
    title: "Replace matches",
    description:
      "Replace every match of a Scripal pattern in a text with a replacement string and return the new text. " +
      "Example: pattern \"matchEnd find( int[1000,9999] ); loop\" with replacement \"####\" masks all 4-digit numbers 1000-9999. " +
      "Does not write files: use scripal_replace_file or scripal_replace_files for that.",
    inputSchema: {
      pattern: z.string().min(1).describe("Scripal source that selects what to replace."),
      text: z.string().describe("The text to change."),
      replacement: z.string().describe("Replacement for every match."),
    },
    annotations: { title: "Replace matches", ...READ_ONLY },
  }, handle((a) => engine.replace({ pattern: a.pattern, text: a.text, replacement: a.replacement })));

  server.registerTool("scripal_split", {
    title: "Split text",
    description:
      "Split a text at every match of a Scripal pattern and return the parts. " +
      "Example: \"match find( any(' ' ',' '.') ); ifMatch end; loop\" splits on spaces, commas and dots.",
    inputSchema: {
      pattern: z.string().min(1).describe("Scripal source that matches the separators."),
      text: z.string().describe("The text to split."),
      max_results: maxResults(1000),
    },
    annotations: { title: "Split text", ...READ_ONLY },
  }, handle((a) => engine.split({ pattern: a.pattern, text: a.text, maxResults: a.max_results ?? 1000 })));

  server.registerTool("scripal_search_files", {
    title: "Search files",
    description:
      "Search all text files in a directory (recursively by default) with a Scripal pattern, or for words similar " +
      "to a query. Returns matching files and each match with file, line, column and the line's text. " +
      "Skips binary files, .git and node_modules. Example: find all invoice amounts 1000-5000 in *.txt files: " +
      "pattern \"matchEnd find( [1000,5000] ); loop\", extensions \"txt\".",
    inputSchema: {
      directory: z.string().min(1).describe("Directory to search."),
      pattern: z.string().optional().describe("Scripal source to match. Give either pattern or similar_to."),
      similar_to: z.string().optional().describe("Fuzzy search for words similar to this instead of a pattern."),
      min_similarity: z.number().min(0).max(1).optional().describe("For similar_to: minimum similarity (default 0.7)."),
      extensions: z.string().optional().describe("Comma-separated file extensions to include, e.g. \"txt,md,csv\". Default: all files."),
      recursive: z.boolean().optional().describe("Search subdirectories (default true)."),
      max_files: z.number().int().min(1).max(100000).optional().describe("Stop after scanning this many files (default 2000)."),
      max_results: maxResults(200),
    },
    annotations: { title: "Search files", ...READ_ONLY },
  }, handle((a) => {
    const hasPattern = typeof a.pattern === "string" && a.pattern !== "";
    const hasSimilar = typeof a.similar_to === "string" && a.similar_to !== "";
    if (hasPattern === hasSimilar) throw new engine.InputError("Provide exactly one of 'pattern' or 'similar_to'.");
    return engine.searchFiles({
      pattern: hasPattern ? a.pattern : undefined,
      similarTo: hasSimilar ? a.similar_to : undefined,
      minSimilarity: a.min_similarity ?? 0.7,
      directory: a.directory,
      extensions: a.extensions,
      recursive: a.recursive ?? true,
      maxFiles: a.max_files ?? 2000,
      maxResults: a.max_results ?? 200,
    });
  }));

  server.registerTool("scripal_replace_file", {
    title: "Replace matches in a file",
    description:
      "Replace every match of a Scripal pattern in a file and write the file. The file keeps its encoding " +
      "(UTF-8, UTF-16/32 with BOM, Windows-1252) and everything outside the matches byte for byte. " +
      "By default the file is changed in place and the original kept as <file>.bak; with out the result goes to " +
      "a new file. Returns the number of replacements and the first changes with line and column. " +
      "Set dry_run=true to see the changes without writing. Example: pattern \"matchEnd find( 'ATX-' int[100,199] ); loop\", " +
      "replacement \"ATX-OLD\".",
    inputSchema: {
      pattern: z.string().min(1).describe("Scripal source that selects what to replace."),
      file: z.string().min(1).describe("Path of the file to change."),
      replacement: z.string().describe("Replacement for every match."),
      ...writeOptions,
      max_results: maxResults(20),
    },
    annotations: { title: "Replace matches in a file", ...WRITES },
  }, handle((a) => engine.replaceFile({
    pattern: a.pattern, file: a.file, replacement: a.replacement, out: a.out, overwrite: a.overwrite ?? false,
    backup: a.backup ?? true, dryRun: a.dry_run ?? false, maxResults: a.max_results ?? 20,
  })));

  server.registerTool("scripal_replace_files", {
    title: "Replace matches in many files",
    description:
      "Replace every match of a Scripal pattern in all text files of a directory (recursively by default) and " +
      "write the changed files in place, each original kept as <file>.bak. Skips binary files, .git, node_modules " +
      "and backups of earlier runs. Returns each changed file with its number of replacements and the first changes. " +
      "Run it with dry_run=true first to see which files would change.",
    inputSchema: {
      pattern: z.string().min(1).describe("Scripal source that selects what to replace."),
      replacement: z.string().describe("Replacement for every match."),
      directory: z.string().min(1).describe("Directory to change files in."),
      extensions: z.string().optional().describe("Comma-separated file extensions to include, e.g. \"txt,md,csv\". Default: all files."),
      recursive: z.boolean().optional().describe("Include subdirectories (default true)."),
      backup: writeOptions.backup,
      dry_run: writeOptions.dry_run,
      max_files: z.number().int().min(1).max(100000).optional().describe("Stop after scanning this many files (default 2000)."),
      max_results: maxResults(50),
    },
    annotations: { title: "Replace matches in many files", ...WRITES },
  }, handle((a) => engine.replaceFiles({
    pattern: a.pattern, replacement: a.replacement, directory: a.directory, extensions: a.extensions,
    recursive: a.recursive ?? true, backup: a.backup ?? true, dryRun: a.dry_run ?? false,
    maxFiles: a.max_files ?? 2000, maxResults: a.max_results ?? 50,
  })));

  server.registerTool("scripal_split_file", {
    title: "Split a file",
    description:
      "Split a file at every match of a Scripal pattern and write the parts one per line; the separators are " +
      "removed. In place by default (original kept as <file>.bak), or to out. The file keeps its encoding. " +
      "Returns the number of separators and parts and the first parts. Example: pattern " +
      "\"match find( any( ',' ';' ) ); ifMatch end; loop\" puts every comma- or semicolon-separated value on its own line.",
    inputSchema: {
      pattern: z.string().min(1).describe("Scripal source that matches the separators."),
      file: z.string().min(1).describe("Path of the file to split."),
      ...writeOptions,
      max_results: maxResults(20),
    },
    annotations: { title: "Split a file", ...WRITES },
  }, handle((a) => engine.splitFile({
    pattern: a.pattern, file: a.file, out: a.out, overwrite: a.overwrite ?? false,
    backup: a.backup ?? true, dryRun: a.dry_run ?? false, maxResults: a.max_results ?? 20,
  })));

  server.registerTool("scripal_convert_file", {
    title: "Convert a file's encoding",
    description:
      "Convert a file to another character encoding, e.g. Windows-1252 or Shift_JIS to UTF-8. The source encoding is " +
      "detected (BOM, else UTF-8 if valid, else Windows-1252) unless from_encoding is given. Checks that no character " +
      "is lost and refuses a lossy conversion unless allow_loss=true; dry_run=true only reports it. In place by default " +
      "(original kept as <file>.bak), or to out. UTF-16/32 files get a BOM unless bom=false.",
    inputSchema: {
      file: z.string().min(1).describe("Path of the file to convert."),
      to_encoding: z.string().min(1).describe("Target encoding: utf-8, utf-16le, utf-16be, utf-32le, utf-32be, windows-1250 ... windows-1258, " +
        "iso-8859-1, iso-8859-2, iso-8859-15, shift_jis, gbk, euc-kr, big5, ascii."),
      from_encoding: z.string().optional().describe("Encoding of the file, if detection is not enough (e.g. iso-8859-2 or shift_jis)."),
      bom: z.boolean().optional().describe("Write a byte order mark (default: yes for UTF-16/32, no for UTF-8 and the others)."),
      allow_loss: z.boolean().optional().describe("Convert even if characters can't be represented in the target encoding (default false)."),
      ...writeOptions,
    },
    annotations: { title: "Convert a file's encoding", ...WRITES },
  }, handle((a) => engine.convertFile({
    file: a.file, toEncoding: a.to_encoding, fromEncoding: a.from_encoding, bom: a.bom, allowLoss: a.allow_loss ?? false,
    out: a.out, overwrite: a.overwrite ?? false, backup: a.backup ?? true, dryRun: a.dry_run ?? false,
  })));

  server.registerTool("scripal_check_pattern", {
    title: "Check a pattern",
    description:
      "Compile a Scripal pattern and report whether it is valid, with the error and its position if not. " +
      "If sample_text is given, also run it and return the matches plus a step-by-step execution trace. " +
      "Use this to debug a pattern before running it on large inputs.",
    inputSchema: {
      pattern: z.string().min(1).describe("Scripal source to check."),
      sample_text: z.string().optional().describe("Optional text to run the pattern on, with a debug trace."),
    },
    annotations: { title: "Check a pattern", ...READ_ONLY },
  }, handle((a) => {
    const check = engine.checkPattern(a.pattern);
    if (!check.valid || typeof a.sample_text !== "string") return check;
    const run = engine.match({ pattern: a.pattern, text: a.sample_text, maxResults: 50, debug: true });
    return { valid: true, ...run };
  }));

  server.registerTool("scripal_syntax_guide", {
    title: "Scripal syntax guide",
    description: "Return the Scripal pattern syntax cheat sheet with verified examples. Read this before writing non-trivial patterns.",
    inputSchema: {},
    annotations: { title: "Scripal syntax guide", ...READ_ONLY },
  }, async () => ({ content: [{ type: "text", text: SYNTAX_GUIDE }] }));

  server.registerResource("scripal-syntax", "scripal://syntax", {
    title: "Scripal syntax guide",
    description: "Cheat sheet for writing Scripal patterns.",
    mimeType: "text/markdown",
  }, async (uri) => ({ contents: [{ uri: uri.href, mimeType: "text/markdown", text: SYNTAX_GUIDE }] }));

  return server;
}

async function main() {
  if (process.argv.includes("--version")) {
    process.stderr.write(`scripal-mcp ${pkg.version}\n`);
    return;
  }
  try {
    engine.init();
  } catch (e) {
    process.stderr.write(
      `scripal-mcp: could not load the Scripal native library: ${e && e.message ? e.message : e}\n` +
      `Set SCRIPAL_LIB to the path of libscripal.so (Linux) or the folder containing scripal.dll (Windows).\n`
    );
    process.exit(1);
  }
  const server = createServer();
  // the SDK closes the connection on any message above its default limit of 10 MB;
  // allow inline text up to engine.MAX_TEXT_BYTES, plus room for JSON escaping
  const transport = new StdioServerTransport(process.stdin, process.stdout,
                                             { maxBufferSize: 2 * engine.MAX_TEXT_BYTES + 1024 * 1024 });
  transport.onerror = (e) => process.stderr.write(`scripal-mcp: ${e && e.message ? e.message : e}\n`);
  await server.connect(transport);
  process.stderr.write(`scripal-mcp ${pkg.version} ready (Scripal ${engine.version()})\n`);
}

if (require.main === module) {
  main().catch((e) => {
    process.stderr.write(`scripal-mcp: ${e && e.stack ? e.stack : e}\n`);
    process.exit(1);
  });
}

module.exports = { createServer };
