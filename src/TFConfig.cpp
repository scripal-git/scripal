// Copyright © 2025 Oliver Flick + Miroslaw Kuziemski  
// License:  BSL 1.0

#include <locale>
#include "definitions.hpp"
#include "general.hpp"
#include "text.hpp"
#include "TFConfig.hpp"
#include "extern.hpp"
#ifdef WINDOWS
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
#endif

namespace Scripal {

// ****************************************************************************
// set string array from Array::Ptr 
// aArray  - Array::Ptr array
// aVector - string vector
// ****************************************************************************
bool setVector(const Poco::JSON::Array::Ptr &aArray ,std::vector<std::string> &aVector) {
  aVector.clear();
  for (Poco::JSON::Array::ConstIterator it= aArray->begin(); it != aArray->end(); ++it) {
     std::string valStr = it->convert<std::string>();
     aVector.push_back(it->convert<std::string>()); 
  }
  return(true);
}

// C++ getters/setters for different values
bool TFConfig::set(const std::string &aKey, bool aValue) {
  if (lowerText(aKey) == "debugcompile") { debugCompile = aValue; return(true); };
  if (lowerText(aKey) == "debugrun") { debugRun = aValue; return(true); };
  if (lowerText(aKey) == "showcode") { showCode = aValue; return(true); };
  if (lowerText(aKey) == "measuretime") { measureTime = aValue; return(true); };
  if (lowerText(aKey) == "useempty") { useEmpty = aValue; return(true); };
  if (lowerText(aKey) == "translatedigits") { translateDigits = aValue; return(true); };
  if (lowerText(aKey) == "verboseresult") { verboseResult = aValue; return(true); };
  return(false);
}
  
bool TFConfig::get(const std::string &aKey, bool &aValue) {
  if (lowerText(aKey) == "debugcompile") { aValue = debugCompile; return(true); };
  if (lowerText(aKey) == "debugrun") { aValue = debugRun; return(true); };
  if (lowerText(aKey) == "showcode") { aValue = showCode; return(true); };
  if (lowerText(aKey) == "measuretime") { aValue = measureTime; return(true); };
  if (lowerText(aKey) == "useempty") { aValue = useEmpty; return(true); };
  if (lowerText(aKey) == "translatedigits") { aValue = translateDigits; return(true); };
  if (lowerText(aKey) == "verboseresult") { aValue = verboseResult; return(true); };
  return(false);
}
 
bool TFConfig::set(const std::string &aKey, char32_t aValue) {
  if (lowerText(aKey) == "decimalpoint") { decimalPoint = aValue; return(true); };
  if (lowerText(aKey) == "thousandssep") { thousandsSep = aValue; return(true); };
  if (lowerText(aKey) == "possign") { posSign = aValue; return(true); };
  if (lowerText(aKey) == "negsign") { negSign = aValue; return(true); };
  return(false);
}

bool TFConfig::get(const std::string &aKey, char32_t &aValue) {
  if (lowerText(aKey) == "decimalpoint") { aValue = decimalPoint; return(true); };
  if (lowerText(aKey) == "thousandssep") { aValue = thousandsSep; return(true); };
  if (lowerText(aKey) == "possign") { aValue = posSign; return(true); };
  if (lowerText(aKey) == "negsign") { aValue = negSign; return(true); };
  return(false);
}

bool TFConfig::set(const std::string &aKey, int aValue) {
  if (lowerText(aKey) == "encoding") { 
    if ((aValue >= ENC_DEFAULT) && (aValue <= ENC_WIN1258)) { encoding = aValue; return(true); }
    else { return(false); }};
  if (lowerText(aKey) == "logencoding") { 
    if ((aValue >= ENC_DEFAULT) && (aValue <= ENC_WIN1258)) { logEncoding = aValue; return(true); }
    else { return(false); }};
  if (lowerText(aKey) == "maxfilesize") { maxFileSize = aValue; return(true); };
  if (lowerText(aKey) == "patternnearest") { 
    if ((aValue >= PATTERN_LEVEN_WORD) && (aValue <= PATTERN_JAROWINKLER_WORD)) { patternNearest = aValue; return(true); }
    else { return(false); }};
  if (lowerText(aKey) == "patternblock") { 
    if ((aValue >= PATTERN_LEVEN_WORD) && (aValue <= PATTERN_JAROWINKLER_WORD)) { patternBlock = aValue; return(true); }
    else { return(false); }};
  if (lowerText(aKey) == "positiontype") {
    if ((aValue >= POS_UTF8) && (aValue <= POS_COUNT)) { positionType = aValue; return(true); }
    else { return(false); }};

  return(false);
}

bool TFConfig::get(const std::string &aKey, int &aValue) {
  if (lowerText(aKey) == "encoding") { aValue = encoding; return(true); };
  if (lowerText(aKey) == "logencoding") { aValue = logEncoding; return(true); };
  if (lowerText(aKey) == "maxfilesize") { aValue = maxFileSize; return(true); };
  if (lowerText(aKey) == "patternnearest") { aValue = patternNearest; return(true); };
  if (lowerText(aKey) == "patternblock") { aValue = patternBlock; return(true); };
  if (lowerText(aKey) == "positiontype") { aValue = positionType; return(true); };
  return(false);
}

bool TFConfig::set(const std::string &aKey, double aValue) {
  if (lowerText(aKey) == "likemin") {
    if ((aValue >= 0) && (aValue <= 1)) { likeMin = aValue; return(true); }
    else { return(false); }};
  return(false);
}

bool TFConfig::get(const std::string &aKey, double &aValue) {
  if (lowerText(aKey) == "likemin") { aValue = likeMin; return(true); };
  return(false);
}

bool TFConfig::set(const std::string &aKey, const std::string &aValue) {
  if (lowerText(aKey) == "logchannel") { logChannel = aValue; return(true); };
  if (lowerText(aKey) == "pdfreader")  { pdfReader = aValue; return(true); };
  if (lowerText(aKey) == "frmreader") { frmReader = aValue; return(true); };
  if (lowerText(aKey) == "apppath") { appPath = aValue; return(true); };
  return(false);
}

bool TFConfig::get(const std::string &aKey, std::string &aValue) {
  if (lowerText(aKey) == "logchannel") { aValue = logChannel; return(true); };
  if (lowerText(aKey) == "pdfreader")  { aValue = pdfReader; return(true); };
  if (lowerText(aKey) == "frmreader") { aValue = frmReader; return(true); };
  if (lowerText(aKey) == "apppath") { aValue = appPath; return(true); };
  return(false);
}

bool TFConfig::set(const std::string &aKey, const std::vector<std::string> &aValue) {
  if (lowerText(aKey) == "sentenceend") { sentenceEnd = aValue; return(true); }; 
  if (lowerText(aKey) == "separators") { separators = aValue; return(true); }; 
  if (lowerText(aKey) == "abbreviations") { abbreviations = aValue; return(true); }; 
  return(false);
}

bool TFConfig::get(const std::string &aKey, std::vector<std::string> &aValue) {
  if (lowerText(aKey) == "sentenceend") { aValue = sentenceEnd; return(true); }; 
  if (lowerText(aKey) == "separators") { aValue = separators; return(true); }; 
  if (lowerText(aKey) == "abbreviations") { aValue = abbreviations; return(true); }; 
  return(false);
}

bool TFConfig::get(const std::string &aKey, int aIndex, std::string &aValue) {
  std::vector<std::string>* vec = nullptr;
  if (lowerText(aKey) == "sentenceend") vec = &sentenceEnd; 
  if (lowerText(aKey) == "separators") vec = &separators; 
  if (lowerText(aKey) == "abbreviations") vec = &abbreviations; 
  // unknown key or index out of range
  if (!vec || aIndex < 0 || aIndex >= (int)vec->size()) return(false);
  aValue = (*vec)[aIndex];
  return(true);
}

bool TFConfig::clear(const std::string &aKey) {
  if (lowerText(aKey) == "sentenceend") { sentenceEnd.clear(); return(true); }; 
  if (lowerText(aKey) == "separators") { separators.clear(); return(true); }; 
  if (lowerText(aKey) == "abbreviations") { abbreviations.clear(); return(true); }; 
  return(false); 
}

bool TFConfig::add(const std::string &aKey, const std::string &aValue) {
  if (lowerText(aKey) == "sentenceend") { sentenceEnd.push_back(aValue); return(true); }; 
  if (lowerText(aKey) == "separators") { separators.push_back(aValue); return(true); }; 
  if (lowerText(aKey) == "abbreviations") { abbreviations.push_back(aValue); return(true); }; 
  return(false);
}

// ****************************************************************************
// convert config to JSON format
// aVec - specify names to store or {"all"} for entire config
// return - config as JSON
// ****************************************************************************
std::string TFConfig::toJSON(std::vector<std::string> aVec) {
  Poco::JSON::Object::Ptr cJSON = new Poco::JSON::Object(Poco::JSON_PRESERVE_KEY_ORDER);
  bool all = false;
  
  if (std::find(aVec.begin(), aVec.end(), "all") != aVec.end()) 
    all = true;

  if ((std::find(aVec.begin(), aVec.end(), "debugCompile") != aVec.end()) || all)
    cJSON->set("debugCompile",  debugCompile);

  if ((std::find(aVec.begin(), aVec.end(), "debugRun") != aVec.end()) || all)
    cJSON->set("debugRun",  debugRun);

  if ((std::find(aVec.begin(), aVec.end(), "showCode") != aVec.end()) || all)
    cJSON->set("showCode",  showCode);

  if ((std::find(aVec.begin(), aVec.end(), "measureTime") != aVec.end()) || all)
    cJSON->set("measureTime",  measureTime);

  if ((std::find(aVec.begin(), aVec.end(), "useEmpty") != aVec.end()) || all)
    cJSON->set("useEmpty",  useEmpty);

  if ((std::find(aVec.begin(), aVec.end(), "translateDigits") != aVec.end()) || all)
    cJSON->set("translateDigits",  translateDigits);

  if ((std::find(aVec.begin(), aVec.end(), "verboseResult") != aVec.end()) || all)
    cJSON->set("verboseResult",  verboseResult);

  if ((std::find(aVec.begin(), aVec.end(), "decimalPoint") != aVec.end()) || all)
    cJSON->set("decimalPoint",  toString(decimalPoint));
 
  if ((std::find(aVec.begin(), aVec.end(), "thousandsSep") != aVec.end()) || all)
    cJSON->set("thousandsSep",  toString(thousandsSep));

  if ((std::find(aVec.begin(), aVec.end(), "posSign") != aVec.end()) || all)
    cJSON->set("posSign",  toString(posSign));

  if ((std::find(aVec.begin(), aVec.end(), "negSign") != aVec.end()) || all)
    cJSON->set("negSign",  toString(negSign));

  if ((std::find(aVec.begin(), aVec.end(), "encoding") != aVec.end()) || all)
    cJSON->set("encoding",  encoding);

  if ((std::find(aVec.begin(), aVec.end(), "logEncoding") != aVec.end()) || all)
    cJSON->set("logEncoding",  logEncoding);

  if ((std::find(aVec.begin(), aVec.end(), "maxFileSize") != aVec.end()) || all)
    cJSON->set("maxFileSize",  maxFileSize);

  if ((std::find(aVec.begin(), aVec.end(), "patternNearest") != aVec.end()) || all)
    cJSON->set("patternNearest",  patternNearest);

  if ((std::find(aVec.begin(), aVec.end(), "patternBlock") != aVec.end()) || all)
    cJSON->set("patternBlock",  patternBlock);

  if ((std::find(aVec.begin(), aVec.end(), "positionType") != aVec.end()) || all)
    cJSON->set("positionType",  positionType);

  if ((std::find(aVec.begin(), aVec.end(), "likeMin") != aVec.end()) || all)
    cJSON->set("likeMin",  likeMin);

  if ((std::find(aVec.begin(), aVec.end(), "logChannel") != aVec.end()) || all)
    cJSON->set("logChannel",  logChannel);

  if ((std::find(aVec.begin(), aVec.end(), "pdfReader") != aVec.end()) || all)
    cJSON->set("pdfReader",  pdfReader);

  if ((std::find(aVec.begin(), aVec.end(), "frmReader") != aVec.end()) || all)
    cJSON->set("frmReader",  frmReader);

  if ((std::find(aVec.begin(), aVec.end(), "appPath") != aVec.end()) || all)
    cJSON->set("appPath",  appPath);

  if ((std::find(aVec.begin(), aVec.end(), "sentenceEnd") != aVec.end()) || all)
    cJSON->set("sentenceEnd",  sentenceEnd);

  if ((std::find(aVec.begin(), aVec.end(), "separators") != aVec.end()) || all)
    cJSON->set("separators",  separators);

  if ((std::find(aVec.begin(), aVec.end(), "abbreviations") != aVec.end()) || all)
    cJSON->set("abbreviations",  abbreviations);

  std::stringstream ss;
  cJSON->stringify(ss, 2, 5);
  return(ss.str());
}

// ****************************************************************************
// read config from JSON format (also only parts)
// aJSON - config as JSON
// return - true if valid JSON 
// ****************************************************************************
// ****************************************************************************
// number format of a language: decimal point and thousands separator
// the built-in table (common usage, as in the Unicode CLDR) gives the same result on every
// computer; other locales are looked up in the system's locales
// aLocale - language ('de'), language and region ('de_CH', 'de-CH'), also with an encoding
//           ('de_DE.UTF-8'); 'C', 'POSIX' are the default ('.' and ','), '' is the environment's locale
// return  - true if the locale is known, else false and an error (the format is not changed)
// ****************************************************************************
bool TFConfig::setLocale(const std::string &aLocale) {
  struct NumberFormat { const char *name; char32_t decimalPoint; char32_t thousandsSep; };
  // region first, then language; U+2019 right single quotation mark, U+00A0 no-break space,
  // U+202F narrow no-break space
  static const NumberFormat formats[] = {
    {"de_ch", '.', U'\u2019'}, {"de_li", '.', U'\u2019'}, {"it_ch", '.', U'\u2019'},
    {"es_mx", '.', ','}, {"es_us", '.', ','}, {"fr_ca", ',', U'\u00A0'},
    {"c", '.', ','}, {"posix", '.', ','},
    {"en", '.', ','}, {"ja", '.', ','}, {"zh", '.', ','}, {"ko", '.', ','}, {"he", '.', ','}, {"th", '.', ','},
    {"de", ',', '.'}, {"nl", ',', '.'}, {"es", ',', '.'}, {"it", ',', '.'}, {"pt", ',', '.'}, {"da", ',', '.'},
    {"el", ',', '.'}, {"tr", ',', '.'}, {"id", ',', '.'}, {"ro", ',', '.'}, {"hr", ',', '.'}, {"sl", ',', '.'},
    {"sr", ',', '.'},
    {"fr", ',', U'\u202F'},
    {"ru", ',', U'\u00A0'}, {"uk", ',', U'\u00A0'}, {"pl", ',', U'\u00A0'}, {"cs", ',', U'\u00A0'},
    {"sk", ',', U'\u00A0'}, {"sv", ',', U'\u00A0'}, {"fi", ',', U'\u00A0'}, {"nb", ',', U'\u00A0'},
    {"no", ',', U'\u00A0'}, {"hu", ',', U'\u00A0'}, {"bg", ',', U'\u00A0'},
  };

  std::string name = trimText(aLocale);
  #ifdef WINDOWS
  if (name.empty()) {
    // the user's locale in the Windows settings ('de-DE')
    wchar_t userName[LOCALE_NAME_MAX_LENGTH];
    if (GetUserDefaultLocaleName(userName, LOCALE_NAME_MAX_LENGTH) == 0) {
      setError(ERR_INVALID_CONFIG + ", the environment's locale is unknown");
      return(false);
    }
    for (const wchar_t *ch = userName; *ch != 0; ++ch)
      name += (*ch < 128) ? (char)*ch : '?';
  }
  #else
  std::locale sysLocale;
  bool fromSystem = false;
  if (name.empty()) {
    // the environment's locale (LANG, LC_ALL ...)
    try {
      sysLocale = std::locale("");
      name = sysLocale.name();
      fromSystem = true;
    } catch (const std::exception &) {
      setError(ERR_INVALID_CONFIG + ", the environment's locale is unknown");
      return(false);
    }
  }
  #endif

  // 'de-CH.UTF-8@euro' -> 'de_ch'
  std::string key = lowerText(name);
  key = key.substr(0, key.find_first_of(".@"));
  for (auto &ch : key)
    if (ch == '-') ch = '_';
  std::string language = key.substr(0, key.find('_'));

  for (const std::string &candidate : {key, language}) {
    for (const auto &format : formats) {
      if (candidate == format.name) {
        decimalPoint = format.decimalPoint;
        thousandsSep = format.thousandsSep;
        return(true);
      }
    }
  }

  // not in the table: the system's locales
  #ifdef WINDOWS
  // Windows locale names like 'de-CH'; names Windows does not know resolve to a custom
  // locale (LOCALE_CUSTOM_UNSPECIFIED) with the user's format and are refused
  std::wstring localeName;
  for (char ch : key)
    localeName += (ch == '_') ? L'-' : (wchar_t)(unsigned char)ch;
  LCID lcid = localeName.empty() ? 0 : LocaleNameToLCID(localeName.c_str(), 0);
  wchar_t decimal[8], group[8];
  if (!localeName.empty() && IsValidLocaleName(localeName.c_str()) && (lcid != 0) && (lcid != LOCALE_CUSTOM_UNSPECIFIED) &&
      (GetLocaleInfoEx(localeName.c_str(), LOCALE_SDECIMAL, decimal, 8) > 0) &&
      (GetLocaleInfoEx(localeName.c_str(), LOCALE_STHOUSAND, group, 8) > 0)) {
    decimalPoint = (char32_t)decimal[0];
    thousandsSep = (group[0] != 0) ? (char32_t)group[0] : (char32_t)',';
    return(true);
  }
  #else
  std::vector<std::string> names;
  if (!fromSystem) {
    names = {name, name + ".UTF-8", name + ".utf8"};
    std::string dashed = name;
    for (auto &ch : dashed)
      if (ch == '_') ch = '-';
    if (dashed != name)
      names.push_back(dashed);
  }
  for (std::size_t i = 0; fromSystem || (i < names.size()); ++i) {
    try {
      std::locale loc = fromSystem ? sysLocale : std::locale(names[i]);
      const auto &punct = std::use_facet<std::numpunct<wchar_t>>(loc);
      decimalPoint = (char32_t)punct.decimal_point();
      thousandsSep = (punct.thousands_sep() != 0) ? (char32_t)punct.thousands_sep() : (char32_t)',';
      return(true);
    } catch (const std::exception &) {
      // try the next spelling
    }
    if (fromSystem)
      break;
  }
  #endif

  setError(ERR_INVALID_CONFIG + ", unknown locale '" + aLocale + "'");
  return(false);
}

bool TFConfig::fromJSON(const std::string &aJSON) {
  std::string keyName = "";

  try {
    Poco::JSON::Parser parser;
    Poco::Dynamic::Var result = parser.parse(aJSON);
    Poco::JSON::Object::Ptr cJSON = result.extract<Poco::JSON::Object::Ptr>();
    Poco::Dynamic::Var value; 
    Poco::JSON::Array::Ptr arrValue; 

    std::array keysBool{ "debugCompile" , "debugRun", "showCode", "measureTime", "useEmpty", "translateDigits", "verboseResult"};
    for(int i = 0; i < keysBool.size(); ++i) {
      keyName = keysBool[i];
      value = cJSON->get(keyName);
      if (!value.isEmpty())
        if (!set(keyName, value.convert<bool>()))
          throw std::exception(); 
    };

    // a locale sets decimalPoint and thousandsSep, explicit values below win
    keyName = "locale";
    value = cJSON->get(keyName);
    if (!value.isEmpty())
      if (!setLocale(value.convert<std::string>()))
        return(false);

    std::array keysChar32{ "decimalPoint", "thousandsSep", "posSign", "negSign"};
    for(int i = 0; i < keysChar32.size(); ++i) {
      keyName = keysChar32[i];
      value = cJSON->get(keyName);
      if (!value.isEmpty())
        if (!set(keyName,  getCP(value.toString(), 0)))
          throw std::exception(); 
    };

    std::array keysInt{ "encoding", "logEncoding", "maxFileSize", "patternNearest", "patternBlock", "positionType"};
    for(int i = 0; i < keysInt.size(); ++i) {
      keyName = keysInt[i];
      value = cJSON->get(keyName);
      if (!value.isEmpty())
        if (!set(keyName, value.convert<int>()))
          throw std::exception(); 
    };

    std::array keysNum{ "likeMin"};
    for(int i = 0; i < keysNum.size(); ++i) {
      keyName = keysNum[i];
      value = cJSON->get(keyName);
      if (!value.isEmpty())
        if (!set(keyName, value.convert<double>()))
          throw std::exception(); 
    };

    std::array keysString{ "logChannel", "pdfReader", "frmReader", "appPath"};
    for(int i = 0; i < keysString.size(); ++i) {
      keyName = keysString[i];
      value = cJSON->get(keyName);
      if (!value.isEmpty())
        if (!set(keyName, value.convert<std::string>()))
          throw std::exception(); 
    };

    keyName = "sentenceEnd";
    arrValue = cJSON->getArray(keyName);
    if (!arrValue.isNull())
      setVector(arrValue, sentenceEnd);

    keyName = "separators";
    arrValue = cJSON->getArray(keyName);
    if (!arrValue.isNull())
      setVector(arrValue, separators);

    keyName = "abbreviations";
    arrValue = cJSON->getArray(keyName);
    if (!arrValue.isNull())
      setVector(arrValue, abbreviations); 
  } catch (const std::exception &aExp) {
    if (std::string(aExp.what()).find("std::") == std::string::npos)
      setError(ERR_INVALID_CONFIG + " at " + keyName + ", check JSON format: " + aExp.what());
    else  
      setError(ERR_INVALID_CONFIG + ", wrong value for " + keyName);
    return(false);
  } 
  return(true);
}

// ****************************************************************************
// store config in given file 
// aFile   - file name
// return  - true on success
// ****************************************************************************
bool TFConfig::store(const std::string &aFile) {
  std::ofstream file(aFile);
 
  if (file.is_open()) {
    std::string json = toJSON({"all"});
    file.write(json.c_str(), json.size());
    return(true);
  } else {
    setError(ERR_FILE +", cannot open file '" + aFile + "'");
  }
  return(false);
}  

// ****************************************************************************
// restore config from given file
// aFile   - file name
// return  - true on success
// ****************************************************************************
bool TFConfig::restore(const std::string &aFile) {
  
  std::ifstream file(aFile, std::ios_base::binary);
  
  if (file.is_open()) {
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string json = buffer.str();
    return(fromJSON(json));
  } else {
    setError(ERR_FILE + ", cannot open file '" + aFile + "'");
  };
  return(false);
} 

// ****************************************************************************
// set temporary config   
// aTemp - temporary JSON values
// return - true if successful
// ****************************************************************************
bool TFConfig::setTemp(const std::string &aJSON) {
  copyJSON = toJSON({"all"});

  return(fromJSON(aJSON));
}

// ****************************************************************************
// set config to original  
// ****************************************************************************
bool TFConfig::resetTemp() {
  if (copyJSON != "")
    return(fromJSON(copyJSON));
  else 
    return(false);  
}
  
// ****************************************************************************
// read config values from Scripal source
// syntax:    % = { "showCode" : true, "posSign" : "+" }   ('=' optional)
// a '%' in a text ('50%') or in a comment is no config
// aSource   - Scripal source code, will be shortened by config section 
// return    - temporary config as JSON, "" if none or on error (errorMsg set)
// ****************************************************************************
std::string TFConfig::read(std::string &aSource) {
  std::size_t posPtr = 0;
  TFAccess media;
  media.assignString(&aSource);  

  auto isTextDelim = [](char aChar) { return((aChar == '\'') || (aChar == '"') || (aChar == '`')); };
  auto skipBlanks = [&](std::size_t aPos) { while ((aPos < aSource.size()) && (aSource[aPos] == ' ')) ++aPos; return(aPos); };

  while (posPtr < aSource.size()) {
    char curChar = aSource[posPtr];

    if (isTextDelim(curChar)) {
      // text: skip to its end delimiter (escaped characters included), an open text is reported by the compiler
      std::size_t endPtr = posPtr + 1;
      while ((endPtr < aSource.size()) && (aSource[endPtr] != curChar))
        endPtr += (aSource[endPtr] == escChar) ? 2 : 1;
      if (endPtr >= aSource.size())
        break;
      posPtr = endPtr + 1;
      continue;
    }

    if (aSource.compare(posPtr, 2, "//") == 0) {
      // comment up to the end of the line
      posPtr = aSource.find_first_of("\r\n", posPtr);
      if (posPtr == nPos)
        break;
      continue;
    }

    if (aSource.compare(posPtr, ctrlConfig.size(), ctrlConfig) == 0) {
      // % [=] { ... }
      std::size_t startPtr = posPtr;
      std::size_t blockPtr = skipBlanks(posPtr + ctrlConfig.size());
      if ((blockPtr < aSource.size()) && (aSource[blockPtr] == '='))
        blockPtr = skipBlanks(blockPtr + 1);
      if (aSource.compare(blockPtr, ctrlBlockBegin.size(), ctrlBlockBegin) != 0) {
        setError(ERR_INVALID_CONFIG + ", expected % = { ... }", startPtr, aSource);
        return("");
      }

      std::size_t endPtr = nPos;
      try {
        endPtr = findMarkedBlock(media, blockPtr, ctrlBlockBegin, ctrlBlockEnd, {}, {"\""});
      } catch (std::exception &aExc) {
        endPtr = nPos;
      }
      if (endPtr == nPos) {
        setError(ERR_NO_CONFIG_END, startPtr, aSource);
        return("");
      }

      // take out config from source
      std::string result = aSource.substr(blockPtr, endPtr - blockPtr + 1); 
      aSource.erase(startPtr, endPtr - startPtr + 1);
      return(result);
    }

    int len = getCPSize(aSource, posPtr);
    posPtr += (len > 0) ? len : 1;
  } 

  return("");
}



}
