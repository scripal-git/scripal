// Copyright © 2025 Oliver Flick + Miroslaw Kuziemski  
// License:  BSL 1.0

// Scripal in JavaScript

"use strict";
const koffi = require("koffi");
const path = require("path");
const fs = require('fs');

// C functions of the Scripal library
// strings returned by the library (_Out_ void **) are owned by the library and freed with deletePtr
const SIGNATURES = [
  "void printText(const char *text, int len, int encoding)",
  "void getVersion(_Out_ void **str, _Out_ int *len)",
  "void baseInit()",
  "void baseFinalize()",
  "void libInit(const char *path, int len, int encoding)",
  "void libFinalize()",
  "void logInit(const char *channel, int len)",
  "void getLogBuf(_Out_ void **str, _Out_ int *len)",
  "void clearLogBuf()",
  "void deletePtr(void *ptr)",
  "void getErrMsg(_Out_ void **str, _Out_ int *len)",
  "void getErrExp(_Out_ void **str, _Out_ int *len)",
  "int getErrPos()",
  "void clearErr()",
  "void setEncoding(int encoding)",
  "int newCodeObj(const char *source, int len)",
  "int newNearestObj(const char *source, int len, double dist)",
  "int newBlockObj(const char *source, int len, double dist)",
  "void deleteObj(int id)",
  "bool match(int id, const char *text, int len)",
  "bool matchFile(int id, const char *file, int len, int encoding)",
  "bool replace(int id, const char *text, int len, const char *repl, int replLen)",
  "bool replaceFile(int id, const char *fileIn, int inLen, const char *fileOut, int outLen, const char *repl, int replLen, int encoding)",
  "bool split(int id, const char *text, int len)",
  "bool splitFile(int id, const char *fileIn, int inLen, const char *fileOut, int outLen, int encoding)",
  "bool searchFiles(int id, const char *path, int len, const char *ext, int extLen, bool recursive)",
  "int getResultSize(int id)",
  "bool getResultSpecs(int id, int index, _Out_ int *encoding, _Out_ int *matchType, _Out_ int *positionType)",
  "bool getResultStr(int id, int index, _Out_ void **str, _Out_ int *len)",
  "bool getResultFileName(int id, int index, _Out_ void **str, _Out_ int *len)",
  "bool getResultTag(int id, int index, _Out_ void **str, _Out_ int *len)",
  "bool getResultPos(int id, int index, _Out_ int *posStart, _Out_ int *posEnd)",
  "bool getResultRating(int id, int index, _Out_ double *rating)",
  "bool getResultJSON(int id, _Out_ void **str, _Out_ int *len)",
  "bool getResultCSV(int id, _Out_ void **str, _Out_ int *len)",
  "bool getResultHRF(int id, _Out_ void **str, _Out_ int *len)",
  "bool configSetLocale(const char *loc, int len)",
  "bool configToJSON(_Out_ void **str, _Out_ int *len)",
  "bool configToJSONVal(_Out_ void **str, _Out_ int *len, const char *names, int namesLen)",
  "bool configFromJSON(const char *json, int len)",
  "bool configStore(const char *file, int len)",
  "bool configRestore(const char *file, int len)",
  "bool templateSet(const char *name, int nameLen, const char *source, int sourceLen)",
  "bool templateClear(const char *name, int len)",
  "void templateReset()",
  "bool templateGet(const char *name, int len, _Out_ void **str, _Out_ int *strLen)",
  "bool templateStore(const char *file, int len)",
  "bool templateRestore(const char *file, int len)",
  "bool templatesToJSON(_Out_ void **str, _Out_ int *len)",
  "bool templatesToJSONVal(_Out_ void **str, _Out_ int *len, const char *names, int namesLen)",
  "bool templatesFromJSON(const char *json, int len)",
];

// C functions of newer libraries: a missing one is left out, its wrapper function throws
const OPTIONAL_SIGNATURES = [
  "bool fileConvert(const char *fileIn, int inLen, const char *fileOut, int outLen, int encodingIn, int encodingOut)",
];

function loadLibrary(file) {
  const lib = koffi.load(file);
  const funcs = {};
  for (const sig of SIGNATURES) {
    const fn = lib.func(sig);
    funcs[fn.info.name] = fn;
  }
  for (const sig of OPTIONAL_SIGNATURES) {
    try {
      const fn = lib.func(sig);
      funcs[fn.info.name] = fn;
    } catch (e) {
      // not in this library version
    }
  }
  return funcs;
}

// byte length of a string passed to the library as UTF-8
function byteLen(str) {
  return Buffer.byteLength(str, "utf8");
}

// call a function that returns a library-owned string as its last two arguments,
// read the string and free the library buffer
function takeStr(fn, ...args) {
  const strOut = [null];
  const lenOut = [0];
  const result = fn(...args, strOut, lenOut);
  const ptr = strOut[0];
  if (ptr === null) return { result, str: "" };
  const str = lenOut[0] > 0 ? koffi.decode(ptr, "char", lenOut[0]) : "";
  scripalLib.deletePtr(ptr);
  return { result, str };
}

// Global variables
let scripalLib = null;
let initialized = false;
let scripalInit = false;

// encodings
const ENC_DEFAULT  = 1;
const ENC_UTF8     = 2;
const ENC_UTF16L   = 3;
const ENC_UTF16B   = 4;
const ENC_UTF32L   = 5;
const ENC_UTF32B   = 6;
const ENC_ASCII    = 10;  
const ENC_CP932    = 11;  
const ENC_CP936    = 12;  
const ENC_CP949    = 13;  
const ENC_CP950    = 14;  
const ENC_LATIN1   = 30;  
const ENC_LATIN2   = 31;  
const ENC_LATIN9   = 32;  
const ENC_WIN874   = 50;  
const ENC_WIN1250  = 51;  
const ENC_WIN1251  = 52;  
const ENC_WIN1252  = 53;  
const ENC_WIN1253  = 54;  
const ENC_WIN1254  = 55;  
const ENC_WIN1255  = 56;  
const ENC_WIN1256  = 57;  
const ENC_WIN1257  = 58;  
const ENC_WIN1258  = 59;  

// matching algorithms (block and nearest)
const PATTERN_LEVEN_WORD = 1;
const PATTERN_LEVENPLUS_WORD = 2;
const PATTERN_LEVEN = 3;
const PATTERN_JARO = 100;
const PATTERN_JAROWINKLER = 101;
const PATTERN_JAROWINKLER_WORD = 102;

// match models
const MATCH_SOURCE      = 1;
const MATCH_NEAREST     = 2;
const MATCH_BLOCK       = 3;

// result position types
const POS_UTF8          = 1;
const POS_OFFSET        = 2;
const POS_COUNT         = 3;

// constants
const NO_POS = -1;
const NO_VALUE = -2;

function findNodeModulesPath(startPath = __dirname) {
    let currentPath = path.resolve(startPath);

    while (true) {
        const potentialPath = path.join(currentPath, 'node_modules');
        
        if (fs.existsSync(potentialPath) && fs.lstatSync(potentialPath).isDirectory()) {
            return potentialPath;
        }

        const parentPath = path.dirname(currentPath);
        
        if (parentPath === currentPath) {
            break;
        }
        
        currentPath = parentPath;
    }

    return null;
}

function baseInit(libPath = "") {
  // global variables
  // Scripal wrapper for JavaScript
  if (process.platform === "linux") {
    if (libPath === "") {
      libPath = findNodeModulesPath() +"/scripal/libscripal.so";
      if (!fs.existsSync(libPath)) {
        libPath = "/usr/lib/scripal/libscripal.so";
        if (!fs.existsSync(libPath))
          libPath = "/usr/lib64/scripal/libscripal.so";
      }  
    }
    scripalLib = loadLibrary(libPath);
    config = new TFConfig();
  }

  if (process.platform === "win32") {
    if (libPath === "") {
      libPath = "..\\..\\win\\x64\\Release\\dll";  
      if (!fs.existsSync(libPath))       
        libPath = process.cwd();
    }
    // os.add_dll_directory equivalent: modify PATH environment variable
    process.env.PATH = libPath + ";" + process.env.PATH;
    scripalLib = loadLibrary(path.join(libPath, "scripal.dll"));
  }

  scripalLib.baseInit();
  initialized = true;
  return;
}

function getVersion() {
  return takeStr(scripalLib.getVersion).str;
}

function baseFinalize() {
  scripalLib.baseFinalize();
  return;
}

function libInit(configPath, encoding = 1) {
  // global scripalInit, config, templates, initialized
  if (!initialized) {
    baseInit();
  }
  clearErr();
  let configPathC = Buffer.from(configPath, "utf8");
  scripalLib.libInit(configPathC.toString(), configPathC.length, encoding);
  config = new TFConfig(config);
  templates = new TFTemplate();
  if (getErrMsg() !== "") throw new Error(getErrExp());
  if (!scripalInit) {
    scripalInit = true;
    templates = new TFTemplate();
  }
  return;
}

function libFinalize() {
  scripalLib.libFinalize();
  return;
}

function logInit(logChannel) {
  clearErr();
  let logChannelC = Buffer.from(logChannel, "utf8");
  scripalLib.logInit(logChannelC.toString(), logChannelC.length);
  if (getErrMsg() !== "") throw new Error(getErrExp());
  return;
}

function getLogBuf() {
  return takeStr(scripalLib.getLogBuf).str;
}

function clearLogBuf() {
  scripalLib.clearLogBuf();
  return;
}

function getErrMsg() {
  return takeStr(scripalLib.getErrMsg).str;
}

function getErrExp() {
  return takeStr(scripalLib.getErrExp).str;
}

function getErrPos() {
  return parseInt(scripalLib.getErrPos());
}

function clearErr() {
  scripalLib.clearErr();
  return;
}

function setEncoding(encoding) {
  clearErr();
  scripalLib.setEncoding(encoding);
  if (getErrMsg() !== "") throw new Error(getErrExp());
  return;
}

// does the loaded library have fileConvert (C interface since 1.0.12)?
function hasFileConvert() {
  return typeof scripalLib.fileConvert === "function";
}

// convert a file to another encoding (encodingIn ENC_DEFAULT: from its BOM or the config's encoding),
// no BOM is written; needs a Scripal library with fileConvert (1.0.12 or newer)
function fileConvert(fileIn, fileOut, encodingIn, encodingOut) {
  if (!hasFileConvert())
    throw new Error("this Scripal library (" + getVersion() + ") has no fileConvert, it needs 1.0.12 or newer");
  clearErr();
  const result = scripalLib.fileConvert(fileIn, byteLen(fileIn), fileOut, byteLen(fileOut), encodingIn, encodingOut) ? true : false;
  if (getErrMsg() !== "") throw new Error(getErrExp());
  return result;
}

function testError() {
  // Attempt to delete an invalid pointer
  scripalLib.deletePtr(Buffer.alloc(4));
  return;
}

class TFResults {
  constructor() {
    this.id = -1; // c_int(-1)
    this.encoding = ENC_UTF8;
    this.matchType = MATCH_SOURCE;
    this.positionType = POS_UTF8;
    this.fileNames = [];
    this.text = [];
    this.positions = [];
    this.ratings = [];
    this.tags = [];
  }
  size() {
    return scripalLib.getResultSize(this.id);
  }
}

class TFScripal {
  constructor(matchtype, source, dist = 0, encoding = ENC_UTF8) {
    clearErr();
    let sourceC = Buffer.from(source, "utf8");
    this.results = new TFResults();
    // Initialize id based on matchtype
    if (matchtype.toLowerCase() === "source") {
      this.id = scripalLib.newCodeObj(sourceC.toString(), sourceC.length);
    } else if (matchtype.toLowerCase() === "nearest") {
      this.id = scripalLib.newNearestObj(sourceC.toString(), sourceC.length, dist);
    } else if (matchtype.toLowerCase() === "block") {
      this.id = scripalLib.newBlockObj(sourceC.toString(), sourceC.length, dist);
    }
    if (getErrMsg() !== "") throw new Error(getErrExp());
  }
  
  __del__() {
    // id -1 afterwards: a second call must not delete another object that got the same id
    if (this.id !== -1) {
      scripalLib.deleteObj(this.id);
      this.id = -1;
    }
    return;
  }
  
  fillResults() {
    clearErr();
    const encoding = [0], matchType = [0], positionType = [0];
    const posStart = [0], posEnd = [0], rating = [0];

    this.results.id = this.id;
    this.results.fileNames = [];
    this.results.text = [];
    this.results.positions = [];
    this.results.ratings = [];
    this.results.tags = [];

    // errors stay set until clearErr, so one check after the loop catches any failed call
    const size = this.getResultSize();
    for (let index = 0; index < size; index++) {
      scripalLib.getResultSpecs(this.id, index, encoding, matchType, positionType);
      this.results.encoding = encoding[0];
      this.results.matchType = matchType[0];
      this.results.positionType = positionType[0];

      this.results.fileNames.push(takeStr(scripalLib.getResultFileName, this.id, index).str);
      this.results.text.push(takeStr(scripalLib.getResultStr, this.id, index).str);

      scripalLib.getResultPos(this.id, index, posStart, posEnd);
      this.results.positions.push([posStart[0], posEnd[0]]);

      scripalLib.getResultRating(this.id, index, rating);
      this.results.ratings.push(rating[0]);

      this.results.tags.push(takeStr(scripalLib.getResultTag, this.id, index).str);
    }
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return;
  }
  
  match(text) {
    clearErr();
    let textC = Buffer.from(text, "utf8");
    let result = scripalLib.match(this.id, textC.toString(), textC.length) ? true : false;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    this.fillResults();
    return result;
  }
  
  matchFile(file, fileEncoding = ENC_DEFAULT) {
    clearErr();
    let fileC = Buffer.from(file, "utf8");
    let result = scripalLib.matchFile(this.id, fileC.toString(), fileC.length, fileEncoding) ? true : false;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    this.fillResults();
    return result;
  }
  
  replace(text, replaceStr) {
    clearErr();
    let textC = Buffer.from(text, "utf8");
    let replaceC = Buffer.from(replaceStr, "utf8");
    let result = scripalLib.replace(this.id, textC.toString(), textC.length, replaceC.toString(), replaceC.length) ? true : false;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    this.fillResults();
    return result;
  }
  
  replaceFile(fileIn, fileOut, replaceStr, fileEncoding = ENC_DEFAULT) {
    clearErr();
    let fileInC = Buffer.from(fileIn, "utf8");
    let fileOutC = Buffer.from(fileOut, "utf8");
    let replaceC = Buffer.from(replaceStr, "utf8");
    let result = scripalLib.replaceFile(this.id, fileInC.toString(), fileInC.length, fileOutC.toString(), fileOutC.length, 
                                        replaceC.toString(), replaceC.length, fileEncoding) ? true : false;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    this.fillResults();
    return result;
  }
  
  split(text) {
    clearErr();
    let textC = Buffer.from(text, "utf8");
    let result = scripalLib.split(this.id, textC.toString(), textC.length) ? true : false;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    this.fillResults();
    return result;
  }
  
  splitFile(fileIn, fileOut, fileEncoding = ENC_DEFAULT) {
    clearErr();
    let fileInC = Buffer.from(fileIn, "utf8");
    let fileOutC = Buffer.from(fileOut, "utf8");
    let result = scripalLib.splitFile(this.id, fileInC.toString(), fileInC.length, fileOutC.toString(), fileOutC.length, fileEncoding) ? true : false;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    this.fillResults();
    return result;
  }
  
  searchFiles(pathStr, dirExtension, recursive = false) {
    clearErr();
    let pathC = Buffer.from(pathStr, "utf8");
    let dirExtensionC = Buffer.from(dirExtension, "utf8");
    let result = scripalLib.searchFiles(this.id, pathC.toString(), pathC.length, dirExtensionC.toString(), dirExtensionC.length, recursive) ? true : false;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    this.fillResults();
    return result;
  }
  
  getResultSize() {
    return scripalLib.getResultSize(this.id);
  }
  
  getResultJSON() {
    clearErr();
    const jsonStr = takeStr(scripalLib.getResultJSON, this.id).str;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return jsonStr;
  }
  
  getResultCSV() {
    clearErr();
    const csvStr = takeStr(scripalLib.getResultCSV, this.id).str;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return csvStr;
  }
  
  getResultHRF() {
    clearErr();
    const hrfStr = takeStr(scripalLib.getResultHRF, this.id).str;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return hrfStr;
  }
}

class TFConfig {
  constructor(config) {
    return;
  }
  
  setLocale(locale) {
    clearErr();
    let localeC = Buffer.from(locale, "utf8");
    let result = scripalLib.configSetLocale(localeC.toString(), localeC.length);
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return result;
  }
  
  toJSON() {
    clearErr();
    const jsonStr = takeStr(scripalLib.configToJSON).str;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return jsonStr;
  }
  
  toJSONVal(names) {
    clearErr();
    // the library expects the output pointers first
    const strOut = [null], lenOut = [0];
    scripalLib.configToJSONVal(strOut, lenOut, names, byteLen(names));
    const jsonStr = strOut[0] === null ? "" : koffi.decode(strOut[0], "char", lenOut[0]);
    if (strOut[0] !== null) scripalLib.deletePtr(strOut[0]);
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return jsonStr;
  }
  
  fromJSON(textJSON) {
    clearErr();
    let textJSONC = Buffer.from(textJSON, "utf8");
    let result = scripalLib.configFromJSON(textJSONC.toString(), textJSONC.length) ? true : false;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return result;
  }
  
  store(file) {
    clearErr();
    let fileC = Buffer.from(file, "utf8");
    let result = scripalLib.configStore(fileC.toString(), fileC.length) ? true : false;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return result;
  }
  
  restore(file) {
    clearErr();
    let fileC = Buffer.from(file, "utf8");
    let result = scripalLib.configRestore(fileC.toString(), fileC.length) ? true : false;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return result;
  }
}

class TFTemplate {
  set(name, source) {
    clearErr();
    let nameC = Buffer.from(name, "utf8");
    let sourceC = Buffer.from(source, "utf8");
    let result = scripalLib.templateSet(nameC.toString(), nameC.length, sourceC.toString(), sourceC.length) ? true : false;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return result;
  }
  
  clear(name) {
    clearErr();
    let nameC = Buffer.from(name, "utf8");
    let result = scripalLib.templateClear(nameC.toString(), nameC.length) ? true : false;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return result;
  }
  
  reset() {
    scripalLib.templateReset();
    return;
  }
  
  get(name) {
    clearErr();
    const resultStr = takeStr(scripalLib.templateGet, name, byteLen(name)).str;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return resultStr;
  }

  toJSON() {
    clearErr();
    const resultStr = takeStr(scripalLib.templatesToJSON).str;
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return resultStr;
  }
  
  toJSONVal(names) {
    clearErr();
    // the library expects the output pointers first
    const strOut = [null], lenOut = [0];
    scripalLib.templatesToJSONVal(strOut, lenOut, names, byteLen(names));
    const resultStr = strOut[0] === null ? "" : koffi.decode(strOut[0], "char", lenOut[0]);
    if (strOut[0] !== null) scripalLib.deletePtr(strOut[0]);
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return resultStr;
  }
  
  fromJSON(textJSON) {
    clearErr();
    let textJSONC = Buffer.from(textJSON, 'utf8');
    let result = Boolean(scripalLib.templatesFromJSON(textJSONC.toString(), textJSONC.length));
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return result;
  }
  
  store(file) {
    clearErr();
    let fileC = Buffer.from(file, 'utf8');
    let result = Boolean(scripalLib.templateStore(fileC.toString(), fileC.length));
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return result;
  }
  
  restore(file) {
    clearErr();
    let fileC = Buffer.from(file, 'utf8');
    let result = Boolean(scripalLib.templateRestore(fileC.toString(), fileC.length));
    if (getErrMsg() !== "") throw new Error(getErrExp());
    return result;
  }
}
let config = new TFConfig(); 
let templates = new TFTemplate();

module.exports = {
  config,
  templates,
  baseInit,
  getVersion,
  baseFinalize,
  libInit,
  libFinalize,
  logInit,
  getLogBuf,
  clearLogBuf,
  getErrMsg,
  getErrExp,
  getErrPos,
  clearErr,
  setEncoding,
  fileConvert,
  hasFileConvert,
  testError,
  TFResults,
  TFScripal,
  TFTemplate,
  TFConfig,
  // Also exporting constants
  ENC_DEFAULT,
  ENC_UTF8,
  ENC_UTF16L,
  ENC_UTF16B,
  ENC_UTF32L,
  ENC_UTF32B,
  ENC_ASCII,
  ENC_CP932,
  ENC_CP936,
  ENC_CP949,
  ENC_CP950,
  ENC_LATIN1,
  ENC_LATIN2,
  ENC_LATIN9,
  ENC_WIN874,
  ENC_WIN1250,
  ENC_WIN1251,
  ENC_WIN1252,
  ENC_WIN1253,
  ENC_WIN1254,
  ENC_WIN1255,
  ENC_WIN1256,
  ENC_WIN1257,
  ENC_WIN1258,
  PATTERN_LEVEN_WORD,
  PATTERN_LEVENPLUS_WORD,
  PATTERN_LEVEN,
  PATTERN_JARO,
  PATTERN_JAROWINKLER,
  PATTERN_JAROWINKLER_WORD,
  MATCH_SOURCE,
  MATCH_NEAREST,
  MATCH_BLOCK,
  POS_UTF8,
  POS_OFFSET,
  POS_COUNT,
  NO_POS,
  NO_VALUE
};