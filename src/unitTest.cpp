// Copyright © 2025 Oliver Flick + Miroslaw Kuziemski  
// License:  BSL 1.0

#include "TFScripal.hpp"
#include "interface.hpp"
#include "algos.hpp"
#include "unitTest.hpp"
#include "general.hpp"
#include "text.hpp"
#include "scripalLib.hpp"

namespace Scripal {

// ****************************************************************************
// test C++ library functions
// ****************************************************************************
void unitTestLib() {
  output("library test: does type and encoding conversion work?\n\n");
  output("UTF16 match should return 'test16', output debug info \n");
  bool debugRun = config.debugRun;

  config.debugRun = true;
  std::u16string source16 = u"match find ('test16')";
  TFScripal* obj = new TFScripal(conv(source16));

  obj->match(conv(u"look for test16 in this text"));
  if (obj->hasMatched)
    output("UTF16 match: '" +  obj->results.text[0] + "'\n\n");
  else
    output("no UTF16 match\n\n");
 
  config.debugRun = debugRun;
  delete obj;
  
  // *************************************************
  
  std::u32string source32 = U"match find ('test32')";
  output("UTF32 match should return 'test32' \n");

  obj = new TFScripal(conv(source32));

  obj->match(conv(U"look for test32 in this text"));

  if (obj->hasMatched)
    output("UTF32 match: '" + obj->results.text[0] + "'\n\n");
  else
    output("no UTF32 match\n\n");

  delete obj;

  // *************************************************

  std::wstring sourcew = L"match find ('testwäöƔƓ')";
  output("wstring match should return 'testwäöƔƓ' \n");

  obj = new TFScripal(conv(sourcew));

  obj->match(conv(U"look for testwäöƔƓ in this text"));

  if (obj->hasMatched)
    output("wstring match: '" + obj->results.text[0] + "'\n\n");
  else
    output("no wstring match\n\n");

  delete obj;

  output("find word 'test' and output in HRF, CSV, JSON  \n");
  std::string source = "match find ('test'); end; loop;";
  obj = new TFScripal(source);

  obj->match(conv(u"look for test in this test as a test."));
  if (obj->hasMatched) {
    output("\nHRF: \n");
    output(obj->resultsToHRF(ENC_UTF8));
    output("\nCSV: \n");
    output(obj->resultsToCSV(ENC_UTF8));
    output("\nJSON: \n");
    output(obj->resultsToJSON(ENC_UTF8));
  } else {
    output("no match\n\n");
  }
  delete obj;


}

// ****************************************************************************
// test international digits
// ****************************************************************************
void unitTestDigits() {
  output("non arabic digits test: are international digits interpreted correctly?\n\n");
  output("-൧.൨൩൪ should match (equivalent to -1.234) \n");
  std::string source =  "% {\"translateDigits\" : true } % match isNumber(repeat[1,@](char));";
  TFScripal* obj = new TFScripal(source);

  obj->match("-൧.൨൩൪");

  if (obj->hasMatched)
    output("digits match: '"+  obj->results.text[0] + "'\n\n");
  else
    output("no match\n\n");
 
  delete obj;

  config.translateDigits = false;
}

// ****************************************************************************
// test split function string and file 
// ****************************************************************************
void unitTestSplit() {
  output("split functionality test\n\n");
  output("result should show: \ntest1\ntest2\ntest3\n\n");
  std::string source = "match find( blank ); ifMatch end; loop;"; 
  std::string text = "    test1 test2    test3   "; 
  // scratch files in the temp directory (the application data folder may be read-only)
  std::string fileIn = newTmpFile(); 
  std::string fileOut = newTmpFile(); 
  
  std::ofstream iFile(fileIn, std::ios_base::binary);
  iFile << text; 
  iFile.close();
    
  output("string operation\n");
  clearError();
  TFScripal* obj = new TFScripal(source);
  if (errorMsg != ERR_NONE) {
    removeTmpFile(fileIn);
    removeTmpFile(fileOut);
    return;
  }

  obj->split(text);
  for (auto value: obj->results.text) 
    output(value + "\n");

  output("\nfile operation\n");
  int fileEncoding = ENC_UTF8;
  obj->splitFile(fileIn,fileOut, fileEncoding);

  std::string buffer;
  if (readFromFile(fileOut, buffer)) 
    output(buffer + "\n");
  delete obj;
  removeTmpFile(fileIn);
  removeTmpFile(fileOut);
} 

// ****************************************************************************
// test replace function  
// ****************************************************************************
void unitTestReplace() {
  output("replace functionality test\n\n");
  output("result should show:\n    replace1 replace2    replace3   \n\n");
  std::string source = "match find('test'); ifMatch end; loop;"; 
  std::string text = "    test1 test2    test3   "; 
  // scratch files in the temp directory (the application data folder may be read-only)
  std::string fileIn = newTmpFile(); 
  std::string fileOut = newTmpFile(); 
  
  std::ofstream iFile(fileIn, std::ios_base::binary);
  iFile << text;
  iFile.close();
    
  clearError();    
  output("string operation\n");
  TFScripal* obj = new TFScripal(source);
  if (errorMsg != ERR_NONE) {
    removeTmpFile(fileIn);
    removeTmpFile(fileOut);
    return;
  }
    
  obj->replace(text, "replace");
  if (obj->results.size() > 0) 
    output(obj->results.text[0] + "\n");

  output("\nfile operation\n");
  int curEncoding = ENC_DEFAULT;
  obj->replaceFile(fileIn, fileOut,"replace", curEncoding);

  std::string buffer;
  if (readFromFile(fileOut, buffer)) 
    output(buffer + "\n\n");
  delete obj;
  removeTmpFile(fileIn);
  removeTmpFile(fileOut);
} 

// ****************************************************************************
// test nearest match  
// ****************************************************************************
void unitTestNearest() {
  output("nearest match test\n\n");
  output("find best matches dist >= 0.6\n\n");
  std::string text = "find any tests where a test might be testing and tested stuff is the best of the rest";
  std::string source = "Test";
  TFScripal* obj;

  config.patternNearest = PATTERN_LEVENPLUS_WORD;
  obj = new TFScripal(source, 0.6, MATCH_NEAREST);
  obj->match(text);

  output("pattern levensthein plus word\n");
  output("source :'" + source + "'\n");
  output("text   :'" + text + "'\n\n");
  for (size_t i = 0; i < obj->results.positions.size(); ++i) {
    output("rating : " + std::to_string(obj->results.ratings[i]) + " , '" + obj->results.text[i] + "' [" + std::to_string(obj->results.positions[i][0]) + "," + std::to_string(obj->results.positions[i][1]) + "]\n");
  }
  delete obj;
  
  config.patternNearest = PATTERN_LEVEN_WORD;
  obj = new TFScripal(source, 0.7, MATCH_NEAREST);
  obj->match(text);

  output("\npattern levensthein word\n");
  output("source :'" + source + "'\n");
  output("text   :'" + text + "'\n\n");
  for (size_t i = 0; i < obj->results.positions.size(); ++i) {
    output("rating : " + std::to_string(obj->results.ratings[i]) + " , '" + obj->results.text[i] + "' [" + std::to_string(obj->results.positions[i][0]) + "," + std::to_string(obj->results.positions[i][1]) + "]\n");
  }
  delete obj;

  text = "tests where we find occurrences in any tests what might be successful and Tests where tests when and why failtests where";
  source = "tests where";

  config.patternNearest = PATTERN_LEVEN;
  obj = new TFScripal(source, 0.7, MATCH_NEAREST);
  obj->match(text);

  output("\npattern leven (phrase)\n");
  output("source :'" + source + "'\n");
  output("text   :'" + text + "'\n\n");
  for (size_t i = 0; i < obj->results.positions.size(); ++i) {
    output("rating : " + std::to_string(obj->results.ratings[i]) + " , '" + obj->results.text[i] + "' [" + std::to_string(obj->results.positions[i][0]) + "," + std::to_string(obj->results.positions[i][1]) + "]\n");
  }
  delete obj;

  text = "tests where we find occurrences in any tests what might be successful and Tests where tests when and why fail";
  source = "tests where";

  config.patternNearest = PATTERN_JARO;
  obj = new TFScripal(source, 0.7, MATCH_NEAREST);
  obj->match(text);

  output("\npattern Jaro (phrase)\n");
  output("source :'" + source + "'\n");
  output("text   :'" + text + "'\n\n");
  for (size_t i = 0; i < obj->results.positions.size(); ++i) {
    output("rating : " + std::to_string(obj->results.ratings[i]) + " , '" + obj->results.text[i] + "' [" + std::to_string(obj->results.positions[i][0]) + "," + std::to_string(obj->results.positions[i][1]) + "]\n");
  }
  delete obj;

}

// ****************************************************************************
// test nearest match algorithms
// ****************************************************************************
void unitTestNearestAlgo() {
  std::string str1, str2;
  output("nearest algorithms test\n\n");
  output("show distances for two strings: levensthein and levensthein plus\n\n");
  str1 = "test"; str2 = "test";    output("'" + str1 + "' , '" + str2 + "' : " + std::to_string(levenDistance(str1, str2)) + " , " + std::to_string(levenPlusDistance(str1, str2)) + "\n");
  str1 = "test"; str2 = "tests";   output("'" + str1 + "' , '" + str2 + "' : " + std::to_string(levenDistance(str1, str2)) + " , " + std::to_string(levenPlusDistance(str1, str2)) + "\n");
  str1 = "test"; str2 = "TEST";    output("'" + str1 + "' , '" + str2 + "' : " + std::to_string(levenDistance(str1, str2)) + " , " + std::to_string(levenPlusDistance(str1, str2)) + "\n");
  str1 = "test"; str2 = "testing"; output("'" + str1 + "' , '" + str2 + "' : " + std::to_string(levenDistance(str1, str2)) + " , " + std::to_string(levenPlusDistance(str1, str2)) + "\n");
  str1 = "test"; str2 = "besting"; output("'" + str1 + "' , '" + str2 + "' : " + std::to_string(levenDistance(str1, str2)) + " , " + std::to_string(levenPlusDistance(str1, str2)) + "\n");
  str1 = "test"; str2 = "best";    output("'" + str1 + "' , '" + str2 + "' : " + std::to_string(levenDistance(str1, str2)) + " , " + std::to_string(levenPlusDistance(str1, str2)) + "\n");
  str1 = "best"; str2 = "test";    output("'" + str1 + "' , '" + str2 + "' : " + std::to_string(levenDistance(str1, str2)) + " , " + std::to_string(levenPlusDistance(str1, str2)) + "\n");
  str1 = "test"; str2 = "temp";    output("'" + str1 + "' , '" + str2 + "' : " + std::to_string(levenDistance(str1, str2)) + " , " + std::to_string(levenPlusDistance(str1, str2)) + "\n");
  str1 = "testing"; str2 = "testings"; output("'" + str1 + "' , '" + str2 + "' : " + std::to_string(levenDistance(str1, str2)) + " , " + std::to_string(levenPlusDistance(str1, str2)) + "\n");
  output("\n");
}

// ****************************************************************************
// test block match  
// ****************************************************************************
void unitTestBlock() {
  std::string text;
  std::string source = "Match block1";
  TFScripal* obj;

  output("block match, source is '" + source +"'\n\n");
  obj = new TFScripal(source, 0.0, MATCH_BLOCK);
 
  text = "Match block1";
  obj->match(text);
  output("rating for '" + text + "' is " + std::to_string(obj->results.ratings[0]) + "\n");

  text = "Matched block1";
  obj->match(text);
  output("rating for '" + text + "' is " + std::to_string(obj->results.ratings[0]) + "\n");

  text = "Match block2";
  obj->match(text);
  output("rating for '" + text + "' is " + std::to_string(obj->results.ratings[0]) + "\n");

  text = "Matches blocks1";
  obj->match(text);
  output("rating for '" + text + "' is " + std::to_string(obj->results.ratings[0]) + "\n");
 
}

// ****************************************************************************
// test config 
// ****************************************************************************
void unitTestConfig() {
  std::string json;
  output("config test\n\n");
  output("test config to JSON conversion:\n\n");
  json = config.toJSON({"all"});
  output(json + "\n");

  config.logChannel = pathSep + "temp"; 
  config.measureTime = true; 
  config.fromJSON(json);

  output("\nlogChannel must be 'stdout': " + config.logChannel + "\n");
  output("measureTime must be 0: " + std::to_string(config.measureTime) + "\n\n");

  output("config set in code to show code and debug information(should be displayed)\n\n");
  std::string source = " % = { \"showCode\" : true, \"debugRun\" : true } \n match find( all ('bee'))";

  std::string text = "i can see a honey bee";

  TFScripal* obj = new TFScripal(source);

  obj->match(text);
}

// ****************************************************************************
// test templates
// ****************************************************************************
void unitTestTemplate() {
  output("test template\n\n");
  std::string source, text;
  TFScripal* obj = nullptr;
  // templates are global: each case defines its own, so clear them before every case
  auto clearTemplates = []() {
    for (const char *name : {"roadMarker", "findText", "findSub", "findSub1", "findSub2"})
      templates.clear(name);
  };

  output("result should show: \n1007 Mountain Drive, 63527 Gotham City\n1938 Sullivan Lane, 55555 Metropolis\n\n");
  source = "< roadMarker = { any( ~'avenue' ~'ave.' ~'road' ~'street' ~'boulevard'  ~'drive'  ~'lane' ) } >\n"
  "\n"
  "match find( int[1,10000] blank repeat[1,3]( !(<roadMarker>) word ) blank <roadMarker> ) \n"
  "ifMatch { \n"
  "  match ( ',' blank int[1,@] repeat[1,3]( blank word ) at any(',' eol eot ))\n"
  "  ifMatch end \n"
  "} \n"
  "loop ";

  text =   "He lives in 1007 Mountain Drive, 63527 Gotham City, and is a superhero with questionable reputation. His buddy lives in 1938 Sullivan Lane, 55555 Metropolis"; 

  clearError();
  clearTemplates();
  obj = new TFScripal(source);
  if (errorMsg != ERR_NONE)
    return;

  obj->match(text);
  if (obj->results.size() >= 2) {
    output(obj->results.text[0]  + "\n");
    output(obj->results.text[1]  + "\n\n");
  };  

  output("result should show: \ntest\n\n");
  source = "< findText = { match find(<1>) } >\n"
  "<findText {'test'} >";

  text =   "This is a test"; 

  clearError();
  clearTemplates();
  delete(obj);

  obj = new TFScripal(source);
  if (errorMsg != ERR_NONE)
    return;

  obj->match(text);
  if (obj->results.size() == 1) {
    output(obj->results.text[0]  + "\n\n");
  };  

  output("result should show: \ntest1test2test3\n\n");
  source = "< findText = { match find(<1><2>'test3')} >\n"
  "<findText {'test1'}{'test2'} >";

  text =   "This is test1test2test3"; 

  clearError();
  clearTemplates();
  delete(obj);

  obj = new TFScripal(source);
  if (errorMsg != ERR_NONE)
    return;

  obj->match(text);
  if (obj->results.size() == 1) {
    output(obj->results.text[0]  + "\n\n");
  };  

  output("result should show: \nlevel1level2\n\n");
  source = "< findSub = { match find(<1><2>)} >\n"
  "< findText = { <findSub {<1>} {<2>} > } >\n"
  "< findText {'level1'}{'level2'}>";

  text =   "This is level1level2"; 

  clearError();
  clearTemplates();
  delete(obj);

  obj = new TFScripal(source);
  if (errorMsg != ERR_NONE)
    return;

  obj->match(text);
  if (obj->results.size() == 1) {
    output(obj->results.text[0]  + "\n\n");
  };  

  output("result should show: \nlevel1level2level3level4\n\n");
  source = "< findSub2 = { match find(<1><2><3> 'level4')} >\n"
  "< findSub1 = { <findSub2 {<1>} {<2>} {<3>} > } >\n"
  "< findText = { <findSub1 {<1>} {<2>} {<3>}> } >\n"
  "< findText {'level1'}{'level2'}{'level3'}>";

  text =   "This is level1level2level3level4level5"; 

  clearError();
  clearTemplates();
  delete(obj);

  obj = new TFScripal(source);
  if (errorMsg != ERR_NONE)
    return;

  obj->match(text);
  if (obj->results.size() == 1) {
    output(obj->results.text[0]  + "\n\n");
  };  

  delete(obj);
  clearTemplates();
} 


// ****************************************************************************
// test auxiliary interface
// simulate UTF16L interface, output to any console
// ****************************************************************************
#pragma warning(disable:4996)
void unitTestInterface() {
  libInitC("", 0, SCRIPAL_ENC_UTF8);
  const char* logChannel = "buffer";
  logInit(logChannel, strlen(logChannel));

  const char* result = NULL;
  const char* result2 = NULL;
  const char* source = NULL;
  const char* text = NULL;
  int resultLen, resultLen2;
  bool resultBool;
  int intRes, objID, posStart, posEnd;

  //provoke error
  deletePtr((const char*)0x1);

  getErrMsg(&result, &resultLen);
  printf("getErr: %s\n", result);

  getErrExp(&result, &resultLen);
  printf("getErrExp: %s\n", result);

  intRes = getErrPos();
  printf("getErrPos: %d\n\n", intRes);

  // basic methods
  clearErr();
  setEncoding(SCRIPAL_ENC_UTF8);
  getVersion(&result, &resultLen);
  printf("Version: %s\n\n", result);

  // matches
  source = "match find('testwäö,Ɣ,Ɠ,한,글,丰,丱')";
  text = "Find the phrase testwäö,Ɣ,Ɠ,한,글,丰,丱.";
  objID = newCodeObj(source, strlen(source));

  if (match(objID, text, strlen(text))) {
    printf("source match result: true, no. of results: %d\n" , getResultSize(objID));
    for (int i = 0; i < getResultSize(objID); ++i) {
      getResultStr(objID, i, &result, &resultLen);
      getResultPos(objID, i, &posStart, &posEnd);
      printf("'%s', [%d, %d]", result, posStart, posEnd);
    }
  }
  printf("\n\n");
  deleteObj(objID);

  clearLogBuf();
  const char* json = "{ \"debugRun\": \"true\" }";
  configFromJSON(json, strlen(json));
  source = "match find(bow 'a'); ifMatch matchEnd find(eow); loop;";
  text = "Find the words apple, ape and award.";
  objID = newCodeObj(source, strlen(source));
  
  if (match(objID, text, strlen(text))) {
    getLogBuf(&result, &resultLen);
    printf("log buffer:\n%s", result);
  
    printf("source match result: true, no. of results: %d\n" , getResultSize(objID));
    for (int i = 0; i < getResultSize(objID); ++i) {
      getResultStr(objID, i, &result, &resultLen);
      getResultPos(objID, i, &posStart, &posEnd);
      printf("'%s', [%d, %d]\n", result, posStart, posEnd);
    }
  }
  printf("\n");
  getResultCSV(objID, &result, &resultLen);
  printf("results as CSV:\n%s\n", result);
  getResultJSON(objID, &result, &resultLen);
  printf("results as JSON:\n%s\n\n", result);
  getResultHRF(objID, &result, &resultLen);
  printf("results as HRF:\n%s\n", result);
  deleteObj(objID);

  source = "test";
  text = "Find the words like test, tests and TEST.";
  objID = newNearestObj(source, strlen(source), 0.5);
  if (match(objID, text, strlen(text))) {
    printf("nearest match result: true, no. of results: %d\n" , getResultSize(objID));
    for (int i = 0; i < getResultSize(objID); ++i) {
      getResultStr(objID, i, &result, &resultLen);
      printf("'%s'\n", result);
    }
  }
  printf("\n");
  if (matchFile(objID, "test.txt", strlen("test.txt"), SCRIPAL_ENC_UTF8)) {
    printf("match file result: true, no. of results: %d\n" , getResultSize(objID));
    for (int i = 0; i < getResultSize(objID); ++i) {
      getResultStr(objID, i, &result, &resultLen);
      printf("'%s'\n", result);
    }
  }
  printf("\n");
  deleteObj(objID);

  source = "testing";
  objID = newBlockObj(source, strlen(source), 0.5);
  text = "resting";
  double rating;
  resultBool = match(objID, text, strlen(text));
  printf("block match result: %s 'resting'\n", resultBool ? "true":"false");
  getResultRating(objID, 0, &rating);
  printf("%f\n", rating);
  text = "testings";
  resultBool = match(objID, text, strlen(text));
  printf("block match result: %s 'testings'\n", resultBool ? "true":"false");
  getResultRating(objID, 0, &rating);
  printf("%f\n", rating);
  text = "nesting";
  resultBool = match(objID, text, strlen(text));
  printf("block match result: %s 'nesting'\n", resultBool ? "true":"false");
  getResultRating(objID, 0, &rating);
  printf("%f\n", rating);
  printf("\n");
  deleteObj(objID);

  source = "match find(bow 'a'); ifMatch matchEnd find(eow); loop;";
  text = "Find the words apple, ape plus award.";
  objID = newCodeObj(source, strlen(source));
  resultBool = replace(objID, text, strlen(text), "___", strlen("___"));
  getResultStr(objID, 0, &result, &resultLen);
  printf("source replace result: %s '%s'\n\n" , resultBool ? "true":"false", result);
 
  resultBool = replaceFile(objID, "test.txt", strlen("test.txt"), "testout.txt", strlen("testout.txt"),  "___", strlen("___"), SCRIPAL_ENC_UTF8);

  deleteObj(objID);

  source = "match find(any (' ', ',', '.')); ifMatch end; loop;";
  text = "Find the words apple, ape plus award.";
  objID = newCodeObj(source, strlen(source));
  if (split(objID, text, strlen(text))) {
    printf("split result: true, no. of results: %d\n" , getResultSize(objID));
    for (int i = 0; i < getResultSize(objID); ++i) {
      getResultStr(objID, i, &result, &resultLen);
      printf("'%s'\n", result);
    }
  }
  printf("\n");
  if (splitFile(objID, "test.txt", strlen("test.txt"), "testout.txt", strlen("testout.txt"), SCRIPAL_ENC_UTF8)) {
    printf("split file result: \n" );
    FILE *fptr = fopen("testout.txt", "r");  
  
    // Check if the file was opened successfully
    if (fptr != NULL) {  
        // Read and print each character from the file
        char ch;
        while ((ch = fgetc(fptr)) != EOF) {
            putchar(ch);
        }
    
        // Close the file after reading
        fclose(fptr);  
    }
  }

  printf("\n");
  deleteObj(objID);

  source = "test";
  objID = newNearestObj(source, strlen(source), 0.5);
  if (searchFiles(objID, "./", strlen("./"), "*", strlen("*"), false)) {
    printf("file search result: 1, no. of results: %d\n" , getResultSize(objID));
    for (int i = 0; i < getResultSize(objID); ++i) {
      getResultStr(objID, i, &result, &resultLen);
      getResultFileName(objID, i, &result2, &resultLen2);
      getResultPos(objID, i, &posStart, &posEnd);
      double rating; 
      getResultRating(objID, i, &rating);
      printf("'%s', '%s', [%d, %d], %f\n", result2, result, posStart, posEnd, rating);
    }
  }
  printf("\n");
  deleteObj(objID);

  // config
  configToJSON(&result, &resultLen);
  printf("config as JSON:\n%s\n\n", result);
  
  const char* names = "negSign,encoding";
  configToJSONVal(&result, &resultLen, names, strlen(names));
  printf("config settings 'negSign' and 'encoding' as JSON:\n%s\n\n", result);

  json = "{ \"negSign\": \"+\" }";
  configFromJSON(json, strlen(json));
  names = "negSign";
  configToJSONVal(&result, &resultLen, names, strlen(names));
  printf("config settings 'negSign' after changing to '+':\n%s\n\n", result);
 
  names = "conf.c";
  resultBool = configStore(names, strlen(names));
  printf("store config in conf.c, result:%s\n\n", resultBool ? "true":"false");

  resultBool = configRestore(names, strlen(names));
  printf("restore config from conf.c, result: %s\n\n", resultBool ? "true":"false");

  // templates
  templateReset();

  names = "findtest";
  source = "match find('test')";
  templateSet(names, strlen(names), source, strlen(source));

  names = "templates.c";
  resultBool = templateStore(names, strlen(names));
  printf("store templates in templates.c, result: %s\n\n", resultBool ? "true":"false");

  names = "findtest";
  templateGet(names, strlen(names), &result, &resultLen);
  printf("template findtest: %s\n\n", result);

  templateReset();
  names = "templates.c";
  resultBool = templateRestore(names, strlen(names));
  printf("restore templates from templates.c, result: %s\n\n", resultBool ? "true":"false");
 
  resultBool = templatesToJSON(&result, &resultLen);
  printf("templates to JSON: \n%s\n\n", result);

  names = "findtest";
  resultBool = templatesToJSONVal(&result, &resultLen, names, strlen(names));
  printf("template findtest to JSONVal: %s\n\n", result);

  deletePtr(result2);
  deletePtr(result);

  libFinalize();
}

// ****************************************************************************
// test file decocde operation
// ****************************************************************************
void unitTestDecodeFile() {
  std::string filePath;
  std::string appPath = trimText(config.appPath) + pathSep + "test";
  
  #ifdef LINUX
  if (appPath.substr(0,2) == "~/") 
    appPath.replace(0, 1, homeDir());
  #endif

  output("test file decoding, should show 'this is case x, this is table x'\n\n");
  
  filePath = decodeFile(appPath + pathSep + "test1.docx");
  if (filePath == "NULL") return;
  output(appPath + pathSep + "test1.docx: \n\n"); 
  std::string buffer;
  if (readFromFile(filePath, buffer)) 
    output(buffer + "\n");
  removeTmpFile(filePath);

  filePath = decodeFile(appPath + pathSep + "test2.docx");
  if (filePath == "NULL") return;
  output(appPath + pathSep + "test2.docx: \n\n"); 
  if (readFromFile(filePath, buffer)) 
    output(buffer + "\n");
  removeTmpFile(filePath);

  filePath = decodeFile(appPath + pathSep + "test1.pdf");
  if (filePath == "NULL") return;
  output(appPath + pathSep + "test1.pdf: \n\n");   
  if (readFromFile(filePath, buffer)) 
    output(buffer + "\n");
  removeTmpFile(filePath);

  filePath = decodeFile(appPath + pathSep + "test2.pdf");
  if (filePath == "NULL") return;
  output(appPath + pathSep + "test2.pdf: \n\n");   
  if (readFromFile(filePath, buffer)) 
    output(buffer + "\n");
  removeTmpFile(filePath);
}
  
// ****************************************************************************
// test file search operation
// ****************************************************************************
void unitTestFileSearch() {
  std::string source = "match find(' signature' any(' ' '.' )); end; loop;";
  TFScripal* obj;
  std::string appPath = trimText(config.appPath) + pathSep + "test";
  
  #ifdef LINUX
  if (appPath.substr(0,2) == "~/") {
    appPath.replace(0, 1, homeDir());
  }
  #endif

  bool dirRecursive = true;
  std::string dirExtension;

  // source search
  dirExtension = "txt";
  output("source search for word 'signature' in .txt: \n\n");
  obj = new TFScripal(source);
  obj->fileSearch(appPath, dirExtension, dirRecursive);
  output(obj->resultsToJSON(encoding) + "\n");
  delete obj; obj = nullptr;

  // source search
  dirExtension = "*";
  output("\nsource search for 'signature' in .*: \n\n");
  obj = new TFScripal(source);
  obj->fileSearch(appPath, dirExtension, dirRecursive);
  output(obj->resultsToJSON(encoding) + "\n");
  delete obj; obj = nullptr;

  // nearest search
  output("\nnearest search: look for words similar to 'test'\n\n");
  obj = new TFScripal("test", 0.9, MATCH_NEAREST);
  obj->fileSearch(appPath, dirExtension, dirRecursive);
  output(obj->resultsToJSON(encoding) + "\n");
  delete obj; obj = nullptr;

  // block search
  output("\nblock match: block*.txt should match\n\n");
  obj = new TFScripal("test", 0.8, MATCH_BLOCK);
  obj->fileSearch(appPath, dirExtension, dirRecursive);
  output(obj->resultsToJSON(encoding) + "\n");
  delete obj; obj = nullptr;
}
// ****************************************************************************
// test file replace operation
// ****************************************************************************
void unitTestFileReplace() {
  std::string appPath = trimText(config.appPath) + pathSep + "test";

  #ifdef LINUX
  if (appPath.substr(0,2) == "~/") {
    appPath.replace(0, 1, homeDir());
  }
  #endif
  // input from the application data (only read), output to a temp file (the folder may be read-only)
  std::string fileIn = appPath + pathSep + "replace.txt";
  std::string fileOut = newTmpFile();

  std::error_code ec;
  if (!std::filesystem::exists(fileIn, ec)) {
    output("input file '" + fileIn + "' not found\n\n");
    removeTmpFile(fileOut);
    return;
  }

  std::string source = "match find('testSrc'); end; loop;";
  TFScripal* obj = new TFScripal(source);
  int curEncoding = ENC_DEFAULT;
  obj->replaceFile(fileIn, fileOut, "testDst", curEncoding);
  if (obj->hasMatched) {
    output("new file: \n");
    std::string fileContent;
    readFromFile(fileOut, fileContent);
    output(fileContent + "\n\n");
  } else {
    output("no match\n\n");
  }
  delete obj;
  removeTmpFile(fileOut);
};

// ****************************************************************************
// regression tests for the fixes in versions 1.0.6, 1.0.9 and 1.0.10, prints PASS/FAIL per check
// ****************************************************************************
static int fixFailures = 0;

static void checkFix(const std::string &aName, bool aOk, const std::string &aGot = "") {
  output(std::string(aOk ? "PASS " : "FAIL ") + aName + (aOk ? "" : "  (got: " + aGot + ")") + "\n");
  if (!aOk)
    ++fixFailures;
}

static std::string joinPositions(TFScripal *aObj) {
  std::string result;
  for (std::size_t i = 0; i < aObj->results.size(); ++i)
    result += "[" + std::to_string(aObj->results.positions[i][0]) + "," + std::to_string(aObj->results.positions[i][1]) + "]";
  return(result);
}

static std::string joinResults(TFScripal *aObj, bool aWithFiles = false) {
  std::string result;
  for (std::size_t i = 0; i < aObj->results.size(); ++i) {
    if (i > 0)
      result += "|";
    if (aWithFiles)
      result += std::filesystem::path(aObj->results.fileNames[i]).filename().string() + ":";
    result += aObj->results.text[i];
  }
  return(result);
}

void unitTestFixes() {
  fixFailures = 0;
  TFScripal *obj;

  // tag after matchEnd labels the result just stored, tag before labels the next one
  for (const std::string &source : {std::string("matchEnd find( int[1,9] ); tag 'digit'; loop"),
                                    std::string("tag 'digit'; matchEnd find( int[1,9] ); loop")}) {
    clearError();
    obj = new TFScripal(source);
    obj->match("a 4 b 7");
    bool ok = (obj->results.size() == 2) && (obj->results.tags[0] == "digit") && (obj->results.tags[1] == "digit");
    checkFix("tag: " + source, ok, joinResults(obj));
    delete obj;
  }

  // reversed range is a compile error
  clearError();
  obj = new TFScripal("matchEnd find( [10,1] ); loop");
  checkFix("reversed range [10,1] gives an error", errorMsg == ERR_RANGE_ORDER, errorMsg);
  delete obj;
  clearError();

  // file search: first entry, real extension only, empty directory, unreadable directory, no shell
  std::error_code ec;
  std::filesystem::path base = std::filesystem::temp_directory_path(ec) /
    ("scripal-unittest-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  std::filesystem::create_directories(base / "files" / "notes.txt_old", ec);
  std::filesystem::create_directories(base / "empty", ec);
  auto writeFile = [](const std::filesystem::path &aPath, const std::string &aContent) {
    std::ofstream file(aPath);
    file << aContent;
  };
  // create in reverse order so the first directory entry is likely a match candidate
  writeFile(base / "files" / "e.txt", "100");
  writeFile(base / "files" / "a.txt", "200");
  writeFile(base / "files" / "d.txt.bak", "300");
  writeFile(base / "files" / "notes.txt_old" / "c.bin", "400");
  writeFile(base / "files" / "app.log", "500");

  std::string source = "matchEnd find( int[1,5000] ); loop";
  obj = new TFScripal(source);
  obj->fileSearch((base / "files").string(), "txt", true);
  std::string found = joinResults(obj, true);
  checkFix("file search finds every .txt file, nothing else", found == "a.txt:200|e.txt:100", found);
  delete obj;

  obj = new TFScripal(source);
  obj->fileSearch((base / "files").string(), "log", false);
  found = joinResults(obj, true);
  checkFix("file search reads .log files", found == "app.log:500", found);
  delete obj;

  obj = new TFScripal(source);
  bool emptyResult = obj->fileSearch((base / "empty").string(), "*", true);
  checkFix("file search in empty directory", !emptyResult && (obj->results.size() == 0), joinResults(obj));
  delete obj;
  clearError();

  #ifdef LINUX
  // a file name with shell syntax must not run commands
  std::filesystem::path marker = std::filesystem::current_path(ec) / "INJECTED";
  bool markerBefore = std::filesystem::exists(marker, ec);
  writeFile(base / "files" / "x;touch INJECTED;.md", "1");
  writeFile(base / "files" / "-rf.md", "1");
  obj = new TFScripal(source);
  obj->fileSearch((base / "files").string(), "md", false);
  delete obj;
  clearError();
  bool injected = !markerBefore && std::filesystem::exists(marker, ec);
  if (injected)
    std::filesystem::remove(marker, ec);
  checkFix("file names cannot inject shell commands", !injected, "marker file created");
  #endif

  // no temporary files left behind
  std::size_t tmpLeft = 0;
  for (auto &entry : std::filesystem::directory_iterator(std::filesystem::temp_directory_path(ec), ec)) {
    std::string name = entry.path().filename().string();
    if ((name.rfind("scripal-", 0) == 0) && (name.size() > 4) && (name.substr(name.size() - 4) == ".tmp"))
      ++tmpLeft;
  }
  checkFix("no temporary scripal-*.tmp files left", tmpLeft == 0, std::to_string(tmpLeft));

  // ---- fixes in version 1.0.9 ----

  // an attribute without operand, or a number attribute on another operand, is a compile error
  for (auto &test : std::vector<std::pair<std::string, std::string>>{
         {"matchEnd find( int ); loop", ERR_ATTR_NO_OPERAND}, {"matchEnd find( ~ ); loop", ERR_ATTR_NO_OPERAND},
         {"matchEnd find( embedded ); loop", ERR_ATTR_NO_OPERAND}, {"matchEnd find( int 'abc' ); loop", ERR_ATTR_NUMBER},
         {"matchEnd find( int blank ); loop", ERR_ATTR_NUMBER}, {"matchEnd find( int int[1,9] ); loop", ERR_NONE},
         {"matchEnd find( hex digit ); loop", ERR_NONE}, {"match hex isNumber(repeat[1,@](char))", ERR_NONE},
         {"matchEnd find( embedded hex[10,ff] ); loop", ERR_NONE}}) {
    clearError();
    obj = new TFScripal(test.first);
    checkFix("compile '" + test.first + "' -> " + (test.second == ERR_NONE ? "ok" : test.second), errorMsg == test.second, errorMsg);
    delete obj;
  }
  clearError();

  // UTF-32BE is written big-endian, a truncated UTF-32 text is read without overrun
  std::string be32 = utf8ToEnc("G\xc3\xb6", ENC_UTF32B);
  checkFix("UTF-32BE output is big-endian", be32 == std::string("\0\0\0G\0\0\0\xf6", 8), std::to_string(be32.size()));
  checkFix("UTF-32 round trip", encToUtf8(be32, ENC_UTF32B) == "G\xc3\xb6", encToUtf8(be32, ENC_UTF32B));
  checkFix("truncated UTF-32 gives U+FFFD", encToUtf8(std::string("G\0\0\0\x41", 5), ENC_UTF32L) == "G\xef\xbf\xbd",
           encToUtf8(std::string("G\0\0\0\x41", 5), ENC_UTF32L));

  // files with a UTF-16/32 BOM are detected, replaceFile and splitFile work in the file's encoding
  const std::string fileText = "Gr\xc3\xb6\xc3\x9f" "e 500 und 450, Ma\xc3\x9f 999";     // UTF-8: Größe 500 und 450, Maß 999
  const std::string replaced = "Gr\xc3\xb6\xc3\x9f" "e # und #, Ma\xc3\x9f 999";
  struct BomCase { std::string name; int enc; std::string bom; };
  for (auto &bc : std::vector<BomCase>{{"UTF-8", ENC_UTF8, "\xef\xbb\xbf"}, {"UTF-16LE", ENC_UTF16L, "\xff\xfe"},
                                       {"UTF-16BE", ENC_UTF16B, "\xfe\xff"}, {"UTF-32LE", ENC_UTF32L, std::string("\xff\xfe\0\0", 4)},
                                       {"UTF-32BE", ENC_UTF32B, std::string("\0\0\xfe\xff", 4)}}) {
    std::filesystem::path file = base / ("bom-" + bc.name + ".txt");
    std::filesystem::path out = base / ("bom-" + bc.name + ".out");
    { std::ofstream f(file, std::ios_base::binary); f << bc.bom << utf8ToEnc(fileText, bc.enc); }
    clearError();
    obj = new TFScripal("matchEnd find( int[400,600] ); loop");
    obj->matchFile(file.string(), ENC_DEFAULT);
    std::string got = (obj->results.size() > 0) ? encToUtf8(obj->results.text[0], bc.enc) : "";
    checkFix("BOM " + bc.name + " detected", (obj->results.encoding == bc.enc) && (obj->results.size() == 2) && (got == "500"),
             std::to_string(obj->results.encoding) + " " + std::to_string(obj->results.size()) + " " + got);
    obj->replaceFile(file.string(), out.string(), "#", ENC_DEFAULT);
    std::ifstream in(out, std::ios_base::binary);
    std::string written((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::string expected = bc.bom + utf8ToEnc(replaced, bc.enc);
    checkFix("replaceFile " + bc.name, written == expected, encToUtf8(written.substr((std::min)(written.size(), bc.bom.size())), bc.enc));
    delete obj;
  }
  clearError();

  // replaceFile with an explicit legacy encoding (positions were NaN, nothing was replaced)
  {
    std::filesystem::path file = base / "latin1.txt";
    std::filesystem::path out = base / "latin1.out";
    { std::ofstream f(file, std::ios_base::binary); f << utf8ToEnc(fileText, ENC_LATIN1); }
    obj = new TFScripal("matchEnd find( int[400,600] ); loop");
    obj->replaceFile(file.string(), out.string(), "#", ENC_LATIN1);
    std::ifstream in(out, std::ios_base::binary);
    std::string written((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    checkFix("replaceFile Latin-1", written == utf8ToEnc(replaced, ENC_LATIN1), encToUtf8(written, ENC_LATIN1));
    delete obj;

    // splitFile with the same in- and output file must not empty the file
    clearError();
    obj = new TFScripal("match find( ',' ); ifMatch end; loop");
    bool splitResult = obj->splitFile(file.string(), file.string(), ENC_LATIN1);
    std::ifstream in2(file, std::ios_base::binary);
    std::string after((std::istreambuf_iterator<char>(in2)), std::istreambuf_iterator<char>());
    checkFix("splitFile refuses the same in- and output file", !splitResult && (after == utf8ToEnc(fileText, ENC_LATIN1)),
             std::to_string(after.size()) + " bytes left");
    delete obj;
    clearError();
  }

  // replace and split of text in a legacy encoding (were cut with UTF-8 positions)
  {
    std::string latin = utf8ToEnc(fileText, ENC_LATIN1);
    obj = new TFScripal("matchEnd find( int[400,600] ); loop");
    obj->replace(latin, "#", ENC_LATIN1);
    std::string got = (obj->results.size() > 0) ? encToUtf8(obj->results.text[0], ENC_LATIN1) : "";
    checkFix("replace Latin-1 text", got == replaced, got);
    delete obj;
    obj = new TFScripal("match find( any(',' ' und ') ); ifMatch end; loop");
    obj->split(latin, ENC_LATIN1);
    got = "";
    for (std::size_t i = 0; i < obj->results.size(); ++i)
      got += (i > 0 ? "|" : "") + encToUtf8(obj->results.text[i], ENC_LATIN1);
    checkFix("split Latin-1 text", got == "Gr\xc3\xb6\xc3\x9f" "e 500|450| Ma\xc3\x9f 999", got);
    delete obj;
    clearError();
  }

  // ---- version 1.0.12: attribute like ----
  auto joinTags = [](TFScripal *aObj) {
    std::string result;
    for (std::size_t i = 0; i < aObj->results.size(); ++i)
      result += ((i > 0) ? "|" : "") + aObj->results.tags[i];
    return(result);
  };
  const std::string invoices = "Rechnunq Nr. 4711, Rechnung Nr. 12345, Rehcnung Nr 999, Mahnung Nr. 5, RECHNUNGEN";
  for (auto &test : std::vector<std::array<std::string, 4>>{
         // default likeMin 0.8, case insensitive, the similarity in the tag
         {"matchEnd find( like 'Rechnung' ); loop", invoices, "Rechnunq|Rechnung|RECHNUNGEN",
          "similarity=0.88|similarity=1.00|similarity=0.80"},
         {"matchEnd find( like[0.6] 'Rechnung' ); loop", invoices, "Rechnunq|Rechnung|Rehcnung|RECHNUNGEN", ""},
         // range: similar but not identical
         {"matchEnd find( like[0.8,0.99] 'Rechnung' ); loop", invoices, "Rechnunq|RECHNUNGEN", ""},
         {"matchEnd find( like[@,0.99] 'Rechnung' blank 'Nr.' ); loop", invoices, "Rechnunq Nr.|Mahnung Nr.", ""},
         // with numbers: OCR invoice numbers
         {"matchEnd find( like 'Rechnung' blank 'Nr.' blank int[1000,99999] ); loop", invoices, "Rechnunq Nr. 4711|Rechnung Nr. 12345",
          "similarity=0.88|similarity=1.00"},
         // phrases: as many words as the term, any separators between them
         {"matchEnd find( like 'New York' ); loop", "new  york, Newark; NEW YORK. New", "new  york|NEW YORK", ""},
         // separators in the term only divide words, they are not part of the match
         {"matchEnd find( like[0.7] 'Rechnung Nr.' ); loop", invoices, "Rechnunq Nr|Rechnung Nr", "similarity=0.73|similarity=1.00"},
         // whole words only: not inside 'abab', words end at separators
         {"matchEnd find( like[0.5] 'ab' ); loop", "abab ab", "abab|ab", "similarity=0.50|similarity=1.00"},
         {"matchEnd find( like 'Rechnung' ); loop", "XRechnung", "", ""},
         {"matchEnd find( like 'Rechnung' ); loop", "Rechnung: (Rechnunq) Rechnung-Nr", "Rechnung|Rechnunq", ""},
         // the algorithm of patternNearest: Jaro-Winkler
         {"% = { \"patternNearest\": 102 }\nmatchEnd find( like[0.9] 'Rechnung' ); loop", "Rehcnung Rechnunq Mahnung", "Rehcnung|Rechnunq",
          "similarity=0.97|similarity=0.95"},
         // inline likeMin
         {"% = { \"likeMin\": 0.6 }\nmatchEnd find( like 'Rechnung' ); loop", invoices, "Rechnunq|Rechnung|Rehcnung|RECHNUNGEN", ""},
         // combined with any, !, try, skip, test, at, ~
         {"matchEnd find( any( like 'Invoice' like 'Rechnung' ) ); loop", "Invoicr 1, Rechnunq 2", "Invoicr|Rechnunq", ""},
         {"matchEnd find( like 'Rechnung' blank !( like 'Nr' ) word ); loop", "Rechnunq Nr, Rechnung vom", "Rechnung vom", ""},
         {"matchEnd find( try like 'Rechnung' blank int[1,99999] ); loop", "Rechnunq 4711 and 55", "Rechnunq 4711| 55",
          "similarity=0.88|"},
         {"matchEnd find( skip like 'Rechnung' blank int[1,99999] ); loop", "Rechnunq 4711", " 4711", ""},
         {"matchEnd find( test like 'Rechnung' word ); loop", "Rechnunq 4711", "Rechnunq", ""},
         {"matchEnd find( word blank at like 'Rechnung' ); loop", "die Rechnunq", "die ", ""},
         {"matchEnd find( ~ like 'rechnung' ); loop", "RECHNUNQ", "RECHNUNQ", "similarity=0.88"},
         // a failed alternative leaves no similarity behind
         {"matchEnd find( any( all( like 'Rechnung' ' X' ) 'Rechnunq Y' ) ); loop", "Rechnunq Y", "Rechnunq Y", ""},
         // several like operands: the lowest similarity, a tag before or after the match
         {"matchEnd find( like 'Rechnung' blank like[0.5] 'Nummer' ); loop", "Rechnunq Nummmmer", "Rechnunq Nummmmer", "similarity=0.75"},
         {"tag 'invoice'; matchEnd find( like 'Rechnung' ); loop", "Rechnunq", "Rechnunq", "invoice similarity=0.88"},
         {"matchEnd find( like 'Rechnung' ); tag 'invoice'; loop", "Rechnunq", "Rechnunq", "invoice similarity=0.88"},
         // like with a name
         {"match find( 'AA' repeat[3]( digit ) ); name #code#; end; matchEnd find( like #code# ); loop", "AA123 then AA124", "AA124", "similarity=0.80"}}) {
    clearError();
    obj = new TFScripal(test[0]);
    obj->match(test[1]);
    std::string got = joinResults(obj), gotTags = joinTags(obj);
    bool ok = (errorMsg == ERR_NONE);
    // "*": check the tag of the last result only
    if (test[2] != "*")
      ok = ok && (got == test[2]);
    if (test[3] != "")
      ok = ok && (((test[2] == "*") && (obj->results.size() > 0)) ? (obj->results.tags.back() == test[3]) : (gotTags == test[3]));
    checkFix("like: '" + test[1] + "' with " + test[0].substr(test[0].find("find(")), ok, got + " / " + gotTags + " " + errorMsg);
    delete obj;
  }
  {
    // rating of the result, config.likeMin via set/get and JSON, inline config is temporary
    clearError();
    obj = new TFScripal("matchEnd find( like 'Rechnung' ); loop");
    obj->match("Rechnunq");
    checkFix("like: rating is the similarity", (obj->results.size() == 1) && (std::fabs(obj->results.ratings[0] - 0.875) < 1e-9),
             obj->results.size() ? std::to_string(obj->results.ratings[0]) : "");
    delete obj;
    double likeMin = 0;
    bool setOk = config.set("likeMin", 0.6) && config.get("likeMin", likeMin) && (likeMin == 0.6);
    obj = new TFScripal("matchEnd find( like 'Rechnung' ); loop");
    obj->match("Rehcnung");
    std::string got = joinResults(obj);
    checkFix("like: config.set(\"likeMin\", 0.6)", setOk && (got == "Rehcnung"), got);
    delete obj;
    checkFix("like: config.set(\"likeMin\", 1.5) is refused", !config.set("likeMin", 1.5) && (config.likeMin == 0.6));
    bool jsonOk = config.fromJSON("{ \"likeMin\": 0.7 }") && (config.likeMin == 0.7) &&
                  (config.toJSON({"likeMin"}).find("\"likeMin\"") != std::string::npos);
    checkFix("like: likeMin in JSON", jsonOk, config.toJSON({"likeMin"}));
    config.set("likeMin", 0.8);
    obj = new TFScripal("% = { \"likeMin\": 0.6 }\nmatchEnd find( like 'Rechnung' ); loop");
    obj->match("Rehcnung");
    checkFix("like: inline likeMin is temporary", (joinResults(obj) == "Rehcnung") && (config.likeMin == 0.8),
             joinResults(obj) + " " + std::to_string(config.likeMin));
    delete obj;
    clearError();
    checkFix("like: invalid likeMin in JSON is an error", !config.fromJSON("{ \"likeMin\": 2 }") && (config.likeMin == 0.8), errorMsg);
    clearError();

    // template arguments: the similarity as an argument, a call inside find()
    templates.clear("likeFuzzy");
    obj = new TFScripal("< likeFuzzy = { like[<2>] <1> } >\nmatchEnd find( < likeFuzzy {'Rechnung'}{0.7} > ); loop");
    obj->match("Rechnunq Rechnxng Rxchnxng");
    got = joinResults(obj);
    checkFix("like: template < likeFuzzy = { like[<2>] <1> } > with {'Rechnung'}{0.7}",
             (errorMsg == ERR_NONE) && (got == "Rechnunq|Rechnxng") && (joinTags(obj) == "similarity=0.88|similarity=0.70"),
             got + " / " + joinTags(obj) + " " + errorMsg);
    delete obj;
    templates.clear("likeFuzzy");
    clearError();
    templates.clear("likeArgs");
    obj = new TFScripal("< likeArgs = { 'x' <1> } >\nmatchEnd find( <likeArgs {'a'}> ); loop");
    obj->match("xb xa");
    got = joinResults(obj);
    checkFix("template arguments in a call inside find()", (errorMsg == ERR_NONE) && (got == "xa"), got + " " + errorMsg);
    delete obj;
    templates.clear("likeArgs");
    clearError();
  }
  // name stores no result (it did: 'AA123' came twice), nameAdd stores it and names it
  for (auto &test : std::vector<std::array<std::string, 3>>{
         {"match find( 'AA' repeat[3]( digit ) ); name #code#; end; matchEnd find( #code# ); loop", "AA123 then AA123 and AA124", "[11,15]"},
         {"match find( 'AA' repeat[3]( digit ) ); nameAdd #code#; end; matchEnd find( #code# ); loop", "AA123 then AA124 and AA123", "[0,4][21,25]"},
         {"match find( 'AA' repeat[3]( digit ) ); name #code#; end; match find( #code# ); end", "AA123 AA123", "[6,10]"},
         // a name set again in a loop holds the latest value (was the first: AA124 was not found)
         {"match find( 'AA' repeat[3]( digit ) ); name #code#; end; matchEnd find( #code# ); loop", "AA123 AA123 AA124 AA124 AA125", "[6,10][18,22]"}}) {
    clearError();
    obj = new TFScripal(test[0]);
    obj->match(test[1]);
    std::string got = joinPositions(obj);
    checkFix("name/nameAdd: " + test[0].substr(test[0].find(");") + 3, 18) + " on '" + test[1] + "'", (errorMsg == ERR_NONE) && (got == test[2]), got);
    delete obj;
  }
  clearError();

  // '%' in a text or a comment is no inline config (a text '%' crashed with std::out_of_range)
  for (auto &test : std::vector<std::array<std::string, 3>>{
         {"matchEnd find( '%' ); loop", "50% off, 20%", "%|%"},
         {"matchEnd find( int[0,100] \"%\" ); loop", "50% and 7 %", "50%"},
         {"matchEnd find( '%' ) ; matchEnd find( '}' ); loop", "50% } ", "%|}"},
         {"matchEnd find( `%{` ); loop // 100% sure", "a %{ b", "%{"},
         {"% = { \"decimalPoint\": \",\", \"thousandsSep\": \".\" }\nmatchEnd find( [1,10] '%' ); loop", "7,5% 20%", "7,5%"},
         {"%{\"decimalPoint\": \",\", \"thousandsSep\": \".\"}\nmatchEnd find( [1,10] ); loop", "7,5", "7,5"}}) {
    clearError();
    obj = new TFScripal(test[0]);
    obj->match(test[1]);
    std::string got = joinResults(obj);
    checkFix("'%': " + test[0].substr(0, test[0].find(";")) + " on '" + test[1] + "'", (errorMsg == ERR_NONE) && (got == test[2]), got + " " + errorMsg);
    delete obj;
  }
  clearError();

  // built-in templates: valid values found, invalid ones and parts of longer tokens not
  for (auto &test : std::vector<std::array<std::string, 3>>{
         {"ipv4", "1.2.3.4, 10.0.0.255; no 1.2.3.4.5 25.1.2.3.4 999.1.1.1 10.0.0.256 1.2.3 a1.2.3.4 1.2.3.4b x.1.2.3.4 end 192.168.0.1.",
          "1.2.3.4|10.0.0.255|192.168.0.1"},
         {"ipv6", "a 2001:0db8:85a3:0000:0000:8a2e:0370:7334 b 2001:db8::1 c ::1 d fe80::1%eth0 e std::vector f std::abc h 12:30 "
                  "i ::ffff:192.0.2.1 j :: k ff02::1:2 l Class::def n 64:ff9b::192.0.2.33",
          "2001:0db8:85a3:0000:0000:8a2e:0370:7334|2001:db8::1|::1|fe80::1|::ffff:192.0.2.1|::|ff02::1:2|64:ff9b::192.0.2.33"},
         {"ip", "a 10.0.0.1 b fe80::1 c 1.2.3.4.5 d 2001:db8::1:2", "10.0.0.1|fe80::1|2001:db8::1:2"},
         {"email", "mail john.doe+x@mail.example.com, bad@ or a@b, ok@x.de. \xc3\x9c" "mlaut@b\xc3\xbc" "cher.de x@y-z.co.uk@",
          "john.doe+x@mail.example.com|ok@x.de|\xc3\x9c" "mlaut@b\xc3\xbc" "cher.de"},
         {"url", "see https://example.com/a/b?x=1&y=2#top. Or (http://localhost:8080/path), ftp://files.x.org/f.txt, HTTPS://A.B; x",
          "https://example.com/a/b?x=1&y=2#top|http://localhost:8080/path|ftp://files.x.org/f.txt|HTTPS://A.B"},
         {"mac", "a 00:1A:2b:3C:4d:5E b 00-1a-2b-3c-4d-5e c 00:1a:2b:3c:4d d 00:1a:2b:3c:4d:5e:6f e 00:1a-2b:3c:4d:5e f g0:1a:2b:3c:4d:5e",
          "00:1A:2b:3C:4d:5E|00-1a-2b-3c-4d-5e"},
         {"uuid", "a 123e4567-e89b-12d3-a456-426614174000 b {550E8400-E29B-41D4-A716-446655440000} c 123e4567-e89b-12d3-a456-42661417400 "
                  "d 123e4567-e89b-12d3-a456-4266141740001", "123e4567-e89b-12d3-a456-426614174000|550E8400-E29B-41D4-A716-446655440000"},
         {"isodate", "a 2026-01-15 b 2026-13-01 c 2026-1-5 e 12026-01-15 f 2026-01-15-3 g 1999-12-31. i 0999-01-01", "2026-01-15|1999-12-31"},
         {"time", "a 10:30 b 23:59:59 c 24:00 d 10:30:00.123 e 7:05 f 10:60 h 1:2:3 i 12:30:45:11 j 123:45",
          "10:30|23:59:59|10:30:00.123|7:05"},
         {"isodatetime", "a 2026-01-15T10:30:00Z b 2026-01-15 10:30 c 2026-01-15T10:30:00.5+01:00 d 2026-01-15T25:00 f 2026-01-15",
          "2026-01-15T10:30:00Z|2026-01-15 10:30|2026-01-15T10:30:00.5+01:00"},
         {"hexcolor", "a #fff b #FFAA00 c #12345678 d #abcd e #abcde f #ggg g #1234567", "#fff|#FFAA00|#12345678|#abcd"},
         {"semver", "a 1.2.3 b v2.0.0-rc.1+build.5 c 1.2 d 1.2.3.4 e 10.20.30-alpha f x1.2.3", "1.2.3|v2.0.0-rc.1+build.5|10.20.30-alpha"}}) {
    clearError();
    obj = new TFScripal("matchEnd find( <" + test[0] + "> ); loop");
    obj->match(test[1]);
    std::string got = joinResults(obj);
    checkFix("template <" + test[0] + ">", (errorMsg == ERR_NONE) && (got == test[2]), got + " " + errorMsg);
    delete obj;
  }
  for (auto &test : std::vector<std::array<std::string, 3>>{
         // in sequences, alternatives, with tags and like, the name case insensitive
         {"matchEnd find( 'IP: ' <ipv4> ); loop", "IP: 10.0.0.1, IP: 1.2.3.4.5", "IP: 10.0.0.1"},
         {"matchEnd find( <ipv4> ':' int[1,65535] ); loop", "10.0.0.1:8080 10.0.0.2:99999", "10.0.0.1:8080"},
         {"matchEnd find( any( <email> <url> ) ); loop", "mail a@b.de or see https://x.org/p.", "a@b.de|https://x.org/p"},
         {"matchEnd find( < IPv4 > ); loop", "host 8.8.8.8", "8.8.8.8"},
         {"matchEnd find( like 'Rechnung' blank 'vom' blank <isodate> ); loop", "Rechnunq vom 2026-01-15", "Rechnunq vom 2026-01-15"},
         // unless operands of several alternatives at the same position (only the last one counted)
         {"matchEnd find( any( all( unless 'x' 'a' ) all( unless 'x' 'b' ) ) ); loop", "xa a xb b", "a|b"}}) {
    clearError();
    obj = new TFScripal(test[0]);
    obj->match(test[1]);
    std::string got = joinResults(obj);
    checkFix("templates: " + test[0], (errorMsg == ERR_NONE) && (got == test[2]), got + " " + errorMsg);
    delete obj;
  }
  for (auto &test : std::vector<std::array<std::string, 3>>{
         // find with an optional first text (try, unless) does not jump to that text
         {"matchEnd find( unless 'honey ' 'bee' ); loop", "bee, honey bee, bumble bee", "bee|bee"},
         {"matchEnd find( try 'v' int[0,9] ); loop", "x 1 v2 3", "1|v2|3"},
         // unless: the text it matches may be the start of the next operand (look-behind only)
         {"matchEnd find( unless letter 'v' digit ); loop", "ver v1 xv2", "v1"},
         {"matchEnd find( unless digit int[0,99] ); loop", "a1 23 x45", "23"},
         {"matchEnd find( unless blank word ); loop", "hello world  foo", "hello"},
         {"matchEnd find( unless 'x' repeat[1,@]( digit ) ); loop", "12x34 5", "12|4|5"},
         {"matchEnd find( all (unless('unit ') 'test' letter)); reset; loop", "testa, main testb, unit tests", "testa|testb"},
         // a blocked operand after unless keeps no match of an earlier position (a failed try, wrong region begin)
         {"matchEnd find( unless letter try 'v' digit ); loop", "f x1 3 v4 xv5", "3|v4"},
         {"matchEnd find( unless letter try 'v' embedded[0,@] '.' embedded[0,@] ); loop", "f x1.2 v1.3 2.5", "v1.3|2.5"},
         {"matchEnd find( unless 'a' try 'b' 'c' ); loop", "abc bc ac c", "c|bc|c"},
         // each: unless is no match of its own
         {"matchEnd find( each( unless 'x' 'y' 'z' ) ); loop", "xyz yz ayz", "yz|yz"},
         // escapes in texts: \' \" \` and \\, other backslashes stay
         {"matchEnd find( 'isn\\'t' ); loop", "Pretty dull, isn't it?", "isn't"},
         {"matchEnd find( 'a\\'\\'b' ); loop", "a''b", "a''b"},
         {"matchEnd find( \"say \\\"hi\\\"\" ); loop", "say \"hi\"", "say \"hi\""},
         {"matchEnd find( 'x\\\\\\'y' ); loop", "x\\'y", "x\\'y"},
         {"matchEnd find( 'C:\\temp\\\\' ); loop", "C:\\temp\\", "C:\\temp\\"}}) {
    clearError();
    obj = new TFScripal(test[0]);
    obj->match(test[1]);
    std::string got = joinResults(obj);
    checkFix("unless/try/escape: " + test[0], (errorMsg == ERR_NONE) && (got == test[2]), got + " " + errorMsg);
    delete obj;
  }
  templates.clear("cmtx");
  templates.clear("cmty");
  for (auto &test : std::vector<std::array<std::string, 3>>{
         // a comment ends at the line end, the line end still ends the operator
         {"match find( 'a' ) // c\nmatchEnd find( 'b' ); loop", "a b", "a b"},
         {"matchEnd find( 'a' ); loop // c\nmatchEnd find( 'b' ); loop", "a a", "a|a"},
         {"match find( 'a' ) // c\r\nmatchEnd find( 'b' ); loop", "a b", "a b"},
         {"matchEnd find( 'a' ); loop //", "a", "a"},
         {"matchEnd find( 'a' ); loop // \xc3\xbc", "a", "a"},
         // no template calls or definitions in comments
         {"matchEnd find( 'a' ); loop // <cmtx>", "a", "a"},
         {"// < cmty = { 'q' } >\nmatchEnd find( 'a' ); loop // <cmty>", "a", "a"},
         {"< cmtx = { 'b' } > // <nothing>\nmatchEnd find( 'http://x' <cmtx> ); loop // url", "see http://xb", "http://xb"},
         // texts around template calls: only the opening delimiter ends a text, an escaped backslash does not escape it
         {"< cmtx = { 'b' } >\nmatchEnd find( 'it\"s' <cmtx> ); loop", "it\"sb", "it\"sb"},
         {"< cmtx = { 'b' } >\nmatchEnd find( '\\\\' <cmtx> ); loop", "a\\b", "\\b"},
         {"< cmtx = { 'b' } >\nmatchEnd find( '<cmtx> //' <cmtx> ); loop", "<cmtx> //b", "<cmtx> //b"}}) {
    clearError();
    templates.clear("cmtx");
    templates.clear("cmty");
    obj = new TFScripal(test[0]);
    obj->match(test[1]);
    std::string got = joinResults(obj);
    checkFix("comments: " + test[0], (errorMsg == ERR_NONE) && (got == test[2]), got + " " + errorMsg);
    delete obj;
  }
  checkFix("comments: no template defined in a comment", templates.get("cmty") == "", templates.get("cmty"));

  // template definitions over several lines: comments and empty lines removed, a line break inside ( ) or [ ] is a blank
  for (auto &test : std::vector<std::array<std::string, 3>>{
         {"< mlroad = {\n  // road types\n  any( ~'street' ~'avenue'   // more later\n       ~'road' )\n} >\n"
          "matchEnd find( int[1,99999] blank word blank <mlroad> ); loop", "at 12 Baker Street and 7 Elm Road", "12 Baker Street|7 Elm Road"},
         {"< mlend =\r\n{\r\n  <ipv4> ':' int[1,\r\n 65535]\r\n} >\r\nmatchEnd find( <mlend> ); loop", "10.0.0.1:80 1.2.3.4.5:80", "10.0.0.1:80"},
         {"< mlab = {\n  match find( 'a' )\n  ifMatch {\n    matchEnd find( 'b' )\n  }\n} >\n<mlab>", "x a y b", "a y b"},
         {"< mltxt = {\n  '}> // no comment'\n} >\nmatchEnd find( <mltxt> ); loop", "a }> // no comment", "}> // no comment"},
         {"< mlfz = {\n  like[<2>] <1>\n} >\nmatchEnd find( < mlfz {'Rechnung'}{0.7} > ); loop", "Rechnunq", "Rechnunq"},
         {"< mlx = { 'b' } >\n< mly = {\n  'c' <mlx>\n} >\nmatchEnd find( <mly> ); loop", "cb c", "cb"},
         {"matchEnd find( '< mlq = { 1 } >' ); loop", "< mlq = { 1 } >", "< mlq = { 1 } >"}}) {
    clearError();
    for (auto name : {"mlroad", "mlend", "mlab", "mltxt", "mlfz", "mlx", "mly", "mlq"})
      templates.clear(name);
    obj = new TFScripal(test[0]);
    obj->match(test[1]);
    std::string got = joinResults(obj);
    checkFix("multi-line template: " + test[0], (errorMsg == ERR_NONE) && (got == test[2]), got + " " + errorMsg);
    delete obj;
  }
  templates.clear("mlbody");
  obj = new TFScripal("< mlbody = {\n  // road types\n\n  any( ~'street' ~'avenue'   // more later\n       ~'road' )\n  'x'\n} >\n");
  delete obj;
  checkFix("multi-line template: body cleaned", templates.get("mlbody") == "any( ~'street' ~'avenue'           ~'road' )\n'x'", templates.get("mlbody"));
  templates.clear("mlbody");
  checkFix("multi-line template: no definition in a text", templates.get("mlq") == "", templates.get("mlq"));
  for (auto name : {"mlroad", "mlend", "mlab", "mltxt", "mlfz", "mlx", "mly", "mlq"})
    templates.clear(name);
  // a definition without '}' or '>': one error, nothing compiled; a duplicate name is only logged
  for (auto &test : std::vector<std::pair<std::string, std::string>>{
         {"< mlbad = {\n  'a'\nmatchEnd find( 'a' ); loop", ERR_NO_TEMPLATE_END + ", 'mlbad'"},
         {"< mlbad = { 'a' }\nmatchEnd find( 'a' ); loop", ERR_NO_TEMPLATE_END + ", 'mlbad'"},
         {"matchEnd find( <mlnone> ); loop", ERR_NO_TEMPLATE}}) {
    clearError();
    obj = new TFScripal(test.first);
    checkFix("multi-line template error: " + test.first, (errorMsg == test.second), errorMsg);
    delete obj;
  }
  {
    clearError();
    templates.clear("mldup");
    obj = new TFScripal("< mldup = { 'b' } >\nmatchEnd find( <mldup> ); loop");
    delete obj;
    obj = new TFScripal("< mldup = { 'b' } >\nmatchEnd find( <mldup> ); loop");
    obj->match("a b");
    std::string got = joinResults(obj);
    checkFix("template: a source compiled again still works (duplicate name only logged)", (errorMsg == ERR_NONE) && (got == "b"), got + " " + errorMsg);
    delete obj;
    templates.clear("mldup");
    clearError();
  }
  templates.clear("cmtx");
  clearError();
  {
    // a source or the user replaces a built-in template, clear and reset keep the built-ins
    clearError();
    templates.clear("email");
    obj = new TFScripal("< email = { 'MAIL' } >\nmatchEnd find( <email> ); loop");
    obj->match("a@b.de MAIL");
    std::string got = joinResults(obj);
    checkFix("templates: a source replaces the built-in <email>", (errorMsg == ERR_NONE) && (got == "MAIL"), got + " " + errorMsg);
    delete obj;
    templates.clear("email");
    obj = new TFScripal("matchEnd find( <email> ); loop");
    obj->match("a@b.de MAIL");
    got = joinResults(obj);
    checkFix("templates: clear brings the built-in <email> back", got == "a@b.de", got);
    delete obj;
    checkFix("templates: toJSON of a built-in name, not in \"all\"",
             (templates.toJSON({"ipv4"}).find("embedded[0,255]") != std::string::npos) &&
             (templates.toJSON({"all"}).find("\"ipv4\"") == std::string::npos), templates.toJSON({"ipv4"}));
    clearError();
  }

  // compile errors
  for (auto &test : std::vector<std::pair<std::string, std::string>>{
         {"% = { \"likeMin\": 0.6 \nmatchEnd find( [1,10] ); loop", ERR_NO_CONFIG_END},
         {"matchEnd find( [1,10] ); % loop", ERR_INVALID_CONFIG + ", expected % = { ... }"},
         {"matchEnd find( like int[1,9] ); loop", ERR_ATTR_LIKE}, {"matchEnd find( like blank ); loop", ERR_ATTR_LIKE},
         {"matchEnd find( like '...' ); loop", ERR_ATTR_LIKE}, {"matchEnd find( like ); loop", ERR_ATTR_NO_OPERAND},
         {"matchEnd find( like[1.5] 'x' ); loop", ERR_LIKE_RANGE}, {"matchEnd find( like[0.9,0.8] 'x' ); loop", ERR_RANGE_ORDER},
         {"matchEnd find( like[abc] 'x' ); loop", ERR_BROKEN_RANGE}, {"matchEnd find( like[0.7 'x' ); loop", ERR_NO_RANGE_END},
         {"matchEnd find( like [0.7] 'x' ); loop", ERR_NONE}, {"matchEnd find( like #n# ); loop", ERR_NONE}}) {
    clearError();
    obj = new TFScripal(test.first);
    checkFix("compile '" + test.first + "' -> " + (test.second == ERR_NONE ? "ok" : test.second), errorMsg == test.second, errorMsg);
    delete obj;
  }
  clearError();

  // ---- fixes in version 1.0.11 ----
  for (auto &test : std::vector<std::array<std::string, 3>>{
         // a decimal point without a digit after it is not part of the number
         {"matchEnd find( [@,@] ); loop", "Price is 5. Next 7.5 .5 1,234. end", "5|7.5|.5|1,234"},
         // versions and IP addresses are no numbers, embedded finds the parts
         {"matchEnd find( [@,@] ); loop", "1.2.3 192.168.0.1 version 1.2. Next", "1.2"},
         {"matchEnd find( [150,200] ); loop", "IP 192.168.0.1", ""},
         {"matchEnd find( embedded[@,@] ); loop", "192.168.0.1", "192|168|0|1"},
         // prefixes
         {"matchEnd find( [0,10] ); loop", "0x1F 0b101 0o17 0", "0"},
         {"matchEnd find( hex[1F,1F] ); loop", "0x1F 1F 0x20", "0x1F|1F"},
         {"matchEnd find( hex[0x10,0x20] ); loop", "0x1F 0x30", "0x1F"},
         {"matchEnd find( bin[101,101] ); loop", "0b101 101 0x11", "0b101|101"},
         {"matchEnd find( oct[17,17] ); loop", "0o17 17", "0o17|17"},
         {"matchEnd find( embedded hex[@,@] ); loop", "0x1F", "1F"},
         // scientific notation
         {"matchEnd find( [@,@] ); loop", "1e5 2E-3 1.5e+10 5em 7E+ -4e2", "1e5|2E-3|1.5e+10|5|7|-4e2"},
         {"matchEnd find( [100000,100000] ); loop", "1e5 100000 1", "1e5|100000"},
         {"matchEnd find( int[@,@] ); loop", "1e5 12 5em", "12|5"},
         {"matchEnd find( [1e2,2e2] ); loop", "150 99 1.5e2", "150|1.5e2"},
         {"% = { \"decimalPoint\": \",\", \"thousandsSep\": \".\" }\nmatchEnd find( [@,@] ); loop", "1.234,5 1,5e3 5, 31.12.2026", "1.234,5|1,5e3|5"},
         // lists: ',' more than once joins numbers of a list, '.' more than once is a version, IP address or date
         {"matchEnd find( int[-500,500] ); loop", "3.6.-900, 675, 0,100,55", "0|100|55"},
         {"matchEnd find( [@,@] ); loop", "3.6.-900, 675, 0,100,55", "3.6|-900|675|0|100|55"},
         {"matchEnd find( [@,@] ); loop", "1,2,3 0,500 10,200,300 01,234", "1|2|3|0|500|10,200,300|01|234"},
         {"% = { \"decimalPoint\": \",\", \"thousandsSep\": \".\" }\nmatchEnd find( int[-500,500] ); loop", "3.6.-900, 675, 0,100,55", "3|6|0|100|55"},
         {"% = { \"decimalPoint\": \",\", \"thousandsSep\": \".\" }\nmatchEnd find( [@,@] ); loop", "1,2,3 1,25, 3 12.345.678 0.500", "1|2|3|1,25|3|12.345.678|0|500"},
         {"% = { \"decimalPoint\": \",\", \"thousandsSep\": \".\" }\nmatchEnd find( [@,@] ); loop", "1.2.3 31.12.2026 192.168.0.1", ""},
         {"% = { \"decimalPoint\": \",\", \"thousandsSep\": \".\" }\nmatchEnd find( embedded[1900,2099] ); loop", "31.12.2026", "2026"},
         {"matchEnd find( [@,@] ); loop", "5.-3 3.6.-900", "5|-3|3.6|-900"},
         // a run is one number only if it is a valid thousands grouping as a whole, else a list
         {"matchEnd find( [-500,500] ); loop", "3.6,-900,20,40,675,0,100,55,501", "3.6|20|40|0|100|55"},
         {"matchEnd find( [@,@] ); loop", "3.6,-900,20,40,675,0,100,55,501", "3.6|-900|20|40|675|0|100|55|501"},
         {"matchEnd find( [@,@] ); loop", "1,234,567 10,200,300 1,234,5 40,675 1,234,567.5", "1,234,567|10,200,300|1|234|5|40,675|1,234,567.5"},
         {"matchEnd find( [0,1000] ); loop", "1,234,567 20,40,675", "20|40|675"},
         {"% = { \"decimalPoint\": \",\", \"thousandsSep\": \".\" }\nmatchEnd find( [@,@] ); loop", "3.6,-900,20,40,675,0,100,55,501", "3|6|-900|20|40|675|0|100|55|501"}}) {
    clearError();
    obj = new TFScripal(test[0]);
    obj->match(test[1]);
    std::string got = joinResults(obj);
    checkFix("numbers: '" + test[1] + "' with " + test[0].substr(test[0].rfind("find(")), got == test[2], got);
    delete obj;
  }
  // setLocale: built-in table, spellings, unknown locales, non-ASCII thousands separators
  for (auto &test : std::vector<std::array<std::string, 3>>{
         {"de", "1.234,5 1,5", "1.234,5"}, {"de-DE", "1.234,5 1,5", "1.234,5"}, {"de_DE.UTF-8", "1.234,5 1,5", "1.234,5"},
         {"es_ES", "1.234,5", "1.234,5"}, {"es-MX", "1,234.5", "1,234.5"}, {"en_US", "1,234.5 1.234,5", "1,234.5"},
         {"C", "1,234.5", "1,234.5"}, {"de_CH", "1\xe2\x80\x99" "234.5 1.5", "1\xe2\x80\x99" "234.5"},
         {"fr_FR", "1\xe2\x80\xaf" "234,5 1,5", "1\xe2\x80\xaf" "234,5"}, {"ru", "1\xc2\xa0" "234,5 1,5", "1\xc2\xa0" "234,5"}}) {
    clearError();
    bool known = config.setLocale(test[0]);
    obj = new TFScripal("matchEnd find( [1000,2000] ); loop");
    obj->match(test[1]);
    std::string got = joinResults(obj);
    checkFix("setLocale '" + test[0] + "'", known && (got == test[2]), got);
    delete obj;
  }
  {
    clearError();
    config.setLocale("de");
    bool known = config.setLocale("xx_YY");
    checkFix("setLocale unknown locale: false, error, format unchanged",
             !known && (errorMsg != ERR_NONE) && (config.decimalPoint == ',') && (config.thousandsSep == '.'), errorMsg);
    clearError();
    config.setLocale("en");
    obj = new TFScripal("% = { \"locale\": \"de\" }\nmatchEnd find( [@,@] ); loop");
    obj->match("1.234,5 0,100,55");
    std::string got = joinResults(obj);
    checkFix("inline locale", (got == "1.234,5|0|100|55") && (config.decimalPoint == '.'), got);
    delete obj;
    obj = new TFScripal("% = { \"locale\": \"de\", \"thousandsSep\": \" \" }\nmatchEnd find( [@,@] ); loop");
    obj->match("1 234,5");
    got = joinResults(obj);
    checkFix("inline locale, explicit thousandsSep wins", got == "1 234,5", got);
    delete obj;
    clearError();
    obj = new TFScripal("% = { \"locale\": \"xx\" }\nmatchEnd find( [@,@] ); loop");
    obj->match("1");
    checkFix("inline unknown locale is an error", errorMsg != ERR_NONE, errorMsg);
    delete obj;
    #ifdef WINDOWS
    // not in the built-in table: from the Windows locales
    clearError();
    known = config.setLocale("ca-ES");
    checkFix("setLocale 'ca-ES' from the Windows locales", known && (config.decimalPoint == ',') && (config.thousandsSep == '.'),
             std::to_string((unsigned)config.decimalPoint) + " " + std::to_string((unsigned)config.thousandsSep) + " " + errorMsg);
    #endif
    clearError();
    config.setLocale("en");
  }

  // replace keeps the period after a number
  clearError();
  obj = new TFScripal("matchEnd find( [@,@] ); loop");
  obj->replace("Price is 5. Next is 7.", "X");
  checkFix("replace keeps the period after a number", (obj->results.size() == 1) && (obj->results.text[0] == "Price is X. Next is X."),
           obj->results.size() ? obj->results.text[0] : "");
  delete obj;

  // ---- fixes in version 1.0.10 ----

  // C interface config functions: exported, index checked, list values converted to UTF-8
  {
    int oldEncoding = encoding;
    std::vector<std::string> saved;
    const char* val = NULL;
    int valLen = 0;
    for (int i = 0; configGetPart("abbreviations", 13, i, &val, &valLen); ++i)
      saved.push_back(std::string(val, valLen));
    checkFix("configGetPart out of range", !configGetPart("abbreviations", 13, (int)saved.size(), &val, &valLen)
      && !configGetPart("abbreviations", 13, -1, &val, &valLen));
    checkFix("configClear unknown key", !configClear("noSuchKey", 9));
    setEncoding(ENC_LATIN1);
    configClear("abbreviations", 13);
    configAddPart("abbreviations", 13, "Stra\xdf" "e", 6);
    setEncoding(ENC_UTF8);
    std::string got;
    if (configGetPart("abbreviations", 13, 0, &val, &valLen))
      got = std::string(val, valLen);
    checkFix("configAddPart Latin-1 value", got == "Stra\xc3\x9f" "e", got);
    configClear("abbreviations", 13);
    for (auto &part : saved)
      configAddPart("abbreviations", 13, part.c_str(), (int)part.size());
    deletePtr(val);
    encoding = oldEncoding;
  }

  // each() matches the operands in order as long as they match, also a partial sequence
  for (auto &test : std::vector<std::pair<std::string, std::string>>{
         {"my cat is hungry", "my cat is hungry"}, {"my cat", "my cat"}, {"my dog", "my "}, {"my", "my"}, {"your cat", ""}}) {
    clearError();
    obj = new TFScripal("match each('my' blank 'cat' blank 'is' blank 'hungry')");
    obj->match(test.first);
    std::string got = (obj->results.size() > 0) ? obj->results.text[0] : "";
    checkFix("each(...) on '" + test.first + "'", got == test.second, got);
    delete obj;
  }

  // a sign belongs to the number, also at the start of the text: '-5' is not found by [0,10] (only embedded may skip it)
  for (auto &test : std::vector<std::array<std::string, 3>>{
         {"matchEnd find( [0,10] ); loop", "-5", ""}, {"matchEnd find( [0,10] ); loop", "-5.5 x", ""},
         {"matchEnd find( int[0,10] ); loop", "-5", ""}, {"matchEnd find( [-10,10] ); loop", "-5", "-5"},
         {"matchEnd find( embedded[0,10] ); loop", "-5", "5"}, {"matchEnd find( [0,10] ); loop", "3-5", "3|5"}}) {
    clearError();
    obj = new TFScripal(test[0]);
    obj->match(test[1]);
    std::string got = joinResults(obj);
    checkFix("sign before number: " + test[0] + " on '" + test[1] + "'", got == test[2], got);
    delete obj;
  }

  // strict thousands grouping: groups of exactly three digits, otherwise the number ends before the separator
  for (auto &test : std::vector<std::array<std::string, 3>>{
         {"matchEnd find( [@,@] ); loop", "1,5 1,50 150,5", "1|5|1|50|150|5"},
         {"matchEnd find( [@,@] ); loop", "1,500 1,234,567 -1,234.5", "1,500|1,234,567|-1,234.5"},
         {"matchEnd find( [@,@] ); loop", "1,2,3 1234,567", "1|2|3|1234|567"},
         {"matchEnd find( [0,100000] ); loop", "1,234,567", ""},
         {"matchEnd find( embedded[0,1000] ); loop", "1,234,567", "1|234|567"},
         {"% = { \"decimalPoint\": \",\", \"thousandsSep\": \".\" }\nmatchEnd find( [@,@] ); loop", "1.234,5 12.345.678 1.5", "1.234,5|12.345.678|1|5"}}) {
    clearError();
    obj = new TFScripal(test[0]);
    obj->match(test[1]);
    std::string got = joinResults(obj);
    checkFix("thousands grouping on '" + test[1] + "'", got == test[2], got);
    delete obj;
  }

  // split without a separator in the text: the whole text is one part
  for (auto &test : std::vector<std::array<std::string, 3>>{
         {"match find( ',' ); ifMatch end; loop", "abc", "abc"},
         {"match find( ',' ); ifMatch end; loop", "a,b", "a|b"},
         {"match find( ',' ); ifMatch end; loop", "", ""}}) {
    clearError();
    obj = new TFScripal(test[0]);
    bool splitResult = obj->split(test[1]);
    std::string got = joinResults(obj);
    checkFix("split '" + test[1] + "'", (got == test[2]) && (splitResult == !test[2].empty()), got);
    delete obj;
  }
  {
    std::error_code ec;
    std::filesystem::path file = std::filesystem::temp_directory_path(ec) / "scripal-split-nosep.txt";
    std::filesystem::path out = std::filesystem::temp_directory_path(ec) / "scripal-split-nosep.out";
    { std::ofstream f(file, std::ios_base::binary); f << "abc def"; }
    clearError();
    obj = new TFScripal("match find( ',' ); ifMatch end; loop");
    bool splitResult = obj->splitFile(file.string(), out.string(), ENC_DEFAULT);
    std::string written;
    { std::ifstream in(out, std::ios_base::binary);
      written.assign((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()); }
    checkFix("splitFile without a separator writes the whole file", splitResult && (written == "abc def"), written);
    delete obj;
    std::filesystem::remove(file, ec);
    std::filesystem::remove(out, ec);
  }

  // '@' as the start of a number range has no lower limit, in counts it is 0
  for (auto &test : std::vector<std::pair<std::string, std::string>>{
         {"matchEnd find( [@,10] ); loop", "-5|3|-1000|0.5"}, {"matchEnd find( int[@,-1] ); loop", "-5|-1000"},
         {"matchEnd find( int[@,@] ); loop", "-5|3|12|-1000"}, {"match repeat[@,3]( letter )", ""}}) {
    clearError();
    obj = new TFScripal(test.first);
    obj->match(test.second.empty() ? "abcdef" : "-5 3 12 -1000 0.5");
    std::string got = joinResults(obj);
    checkFix("range start @: " + test.first, (errorMsg == ERR_NONE) && (got == (test.second.empty() ? "abc" : test.second)), errorMsg + " " + got);
    delete obj;
  }
  clearError();

  // case insensitive text whose upper case form has another byte length: U+00DF 'ß' -> U+1E9E
  for (auto &test : std::vector<std::pair<std::string, std::string>>{
         {"\xc3\x9f" "x", "[0,1]"}, {"Gr\xc3\xb6\xc3\x9f" "e 500", "[0,6]"}}) {
    clearError();
    obj = new TFScripal(test.first[0] == 'G' ? "match find( ~'gr\xc3\xb6\xc3\x9f" "e' )" : "match find( ~'\xc3\x9f' )");
    obj->match(test.first);
    std::string got = joinPositions(obj);
    checkFix("case insensitive '" + test.first + "'", got == test.second, got);
    delete obj;
  }

  // positions as character counts (POS_COUNT) also for UTF-8 text and files, a BOM is not counted
  {
    int oldPosType = config.positionType;
    int oldEncoding = encoding;
    encoding = ENC_UTF8;
    config.positionType = POS_COUNT;
    const std::string u8 = "Gr\xc3\xb6\xc3\x9f" "e 500 und 70";        // Größe 500 und 70
    writeFile(base / "count-u8.txt", "\xef\xbb\xbf" + u8);
    obj = new TFScripal("matchEnd find( int[1,1000] ); loop");
    obj->match(u8);
    std::string got = joinPositions(obj);
    checkFix("POS_COUNT UTF-8 text", got == "[6,8][14,15]", got);
    obj->matchFile((base / "count-u8.txt").string(), ENC_DEFAULT);
    got = joinPositions(obj);
    checkFix("POS_COUNT UTF-8 file with BOM", got == "[6,8][14,15]", got);
    obj->match(utf8ToEnc(u8, ENC_LATIN1), ENC_LATIN1);
    got = joinPositions(obj);
    checkFix("POS_COUNT Latin-1 text", got == "[6,8][14,15]", got);
    delete obj;
    config.positionType = oldPosType;

    // a file without BOM that is not valid UTF-8 is read as Windows-1252 (Latin-1)
    writeFile(base / "latin1.txt", utf8ToEnc(u8, ENC_LATIN1));
    obj = new TFScripal("matchEnd find( 'Gr' ~'\xc3\xb6\xc3\x9f' ); tag 'w\xc3\xb6rt'; loop");
    obj->matchFile((base / "latin1.txt").string(), ENC_DEFAULT);
    got = (obj->results.size() > 0) ? encToUtf8(obj->results.text[0], obj->results.encoding) : "";
    checkFix("Latin-1 file without BOM", (obj->results.encoding == ENC_WIN1252) && (got == "Gr\xc3\xb6\xc3\x9f"),
             std::to_string(obj->results.encoding) + " " + got);
    got = (obj->results.size() > 0) ? encToUtf8(obj->results.tags[0], obj->results.encoding) : "";
    checkFix("tags are in the results' encoding", got == "w\xc3\xb6rt", got);
    delete obj;

    // the C interface returns a file's results in the interface encoding (UTF-8 here)
    const char* val = NULL;
    int valLen = 0;
    std::string source = "matchEnd find( 'Gr' ~'\xc3\xb6\xc3\x9f' ); tag 'w\xc3\xb6rt'; loop";
    std::string file = (base / "latin1.txt").string();
    int id = newCodeObj(source.c_str(), (int)source.size());
    matchFile(id, file.c_str(), (int)file.size(), ENC_DEFAULT);
    got = getResultStr(id, 0, &val, &valLen) ? std::string(val, valLen) : "";
    std::string tag = getResultTag(id, 0, &val, &valLen) ? std::string(val, valLen) : "";
    checkFix("getResultStr/getResultTag of a Latin-1 file", (got == "Gr\xc3\xb6\xc3\x9f") && (tag == "w\xc3\xb6rt"), got + " " + tag);
    deleteObj(id);
    deletePtr(val);

    // fileSearch over files with different encodings: all results UTF-8
    std::filesystem::create_directories(base / "mixed", ec);
    writeFile(base / "mixed" / "a.txt", u8);
    writeFile(base / "mixed" / "b.txt", utf8ToEnc(u8, ENC_LATIN1));
    writeFile(base / "mixed" / "c.txt", "\xff\xfe" + utf8ToEnc(u8, ENC_UTF16L));
    obj = new TFScripal("matchEnd find( 'Gr' ~'\xc3\xb6\xc3\x9f' ); loop");
    obj->fileSearch((base / "mixed").string(), "txt", false);
    got = joinResults(obj);
    checkFix("fileSearch with mixed encodings", (obj->results.encoding == ENC_UTF8) &&
             (got == "Gr\xc3\xb6\xc3\x9f|Gr\xc3\xb6\xc3\x9f|Gr\xc3\xb6\xc3\x9f"), got);
    delete obj;
    encoding = oldEncoding;
    clearError();
  }

  #ifdef LINUX
  // the home directory comes from HOME (spaces allowed), the config folder is created without a shell
  {
    const char* oldHome = std::getenv("HOME");
    std::string savedHome = oldHome ? oldHome : "";
    std::filesystem::path home = base / "home with space";
    setenv("HOME", home.string().c_str(), 1);
    bool homeOk = (homeDir() == home.string());
    TFConfig savedConfig = config;
    initConfig("", ENC_UTF8);
    config = savedConfig;
    if (oldHome) setenv("HOME", savedHome.c_str(), 1); else unsetenv("HOME");
    checkFix("home directory with spaces", homeOk && std::filesystem::exists(home / ".config" / "scripal" / "scripal.cnf"));
    clearError();
  }
  #endif

  std::filesystem::remove_all(base, ec);
  output(fixFailures == 0 ? "\nall fix checks passed\n" : "\n" + std::to_string(fixFailures) + " fix check(s) FAILED\n");
}

} // end of namespace
