// Copyright © 2025 Oliver Flick + Miroslaw Kuziemski  
// License:  BSL 1.0

#include "definitions.hpp"
#include "general.hpp"
#include "text.hpp"
#include <iterator>
#include "TFTemplate.hpp"
#include "extern.hpp"

// define lock mechanisms for thread-safe global templates
#ifdef LINUX 
#define LOCK_TEMPS const std::lock_guard<std::recursive_mutex> lock(templateMutex); 
#define UNLOCK_TEMPS  
#endif 

#ifdef WINDOWS 
#define LOCK_TEMPS CRITICAL_SECTION CriticalSection; InitializeCriticalSection(&CriticalSection); 
#define UNLOCK_TEMPS DeleteCriticalSection(&CriticalSection); 
#endif  

namespace Scripal {

// ****************************************************************************
// built-in templates for common searches (since version 1.0.12), read-only; a template
// of the same name set by the user or defined in a source is used instead
// each template is one operand (all/any), so it works in find, any, repeat ...
// guards: 'unless x' before (x must not match where the value itself starts), 'any( eot !any(..) )' after
// return - name (lower case) -> source
// ****************************************************************************
const std::map<std::string, std::string> &builtinTemplates() {
  static const std::map<std::string, std::string> builtins = []() {
    const std::string hex = "hex digit";
    const std::string d2 = "repeat[2]( digit )";
    const std::string h16 = "repeat[1,4]( " + hex + " )";
    const std::string h2 = "repeat[2]( " + hex + " )";
    const std::string noHexLetter = "all( !( " + hex + " ) letter )";
    const std::string label = "all( any( letter digit ) repeat[0,62]( any( letter digit '-' ) ) )";
    const std::string ipv4Core = "embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] '.' embedded[0,255]";
    const std::string id = "repeat[1,@]( any( letter digit '-' ) )";
    const std::string dateCore = "embedded[1000,9999] '-' isNumber[1,12]( " + d2 + " ) '-' isNumber[1,31]( " + d2 + " )";
    const std::string timeCore = "embedded[0,23] ':' isNumber[0,59]( " + d2 + " ) try all( ':' isNumber[0,60]( " + d2 +
                                 " ) try all( '.' repeat[1,9]( digit ) ) )";
    const std::string pathChar = "any( letter digit '-' '_' '~' '/' '#' '[' ']' '@' '$' '&' '*' '+' '=' '%' \"'\" )";
    const std::string punct = "any( '.' ',' ';' ':' '!' '?' '(' ')' )";
    const std::string semCore = "embedded[0,@] '.' embedded[0,@] '.' embedded[0,@] try all( '-' " + id + " repeat[0,@]( '.' " + id + " ) ) "
                                "try all( '+' " + id + " repeat[0,@]( '.' " + id + " ) ) any( eot !any( letter digit all( '.' digit ) ) )";

    std::map<std::string, std::string> result;
    result["ipv4"] = "all( unless any( letter '.' ) " + ipv4Core + " any( eot !any( all( '.' digit ) letter digit ) ) )";
    const std::string right6 = "any( all( repeat[0,5]( " + h16 + " ':' ) " + ipv4Core + " ) all( " + h16 + " repeat[0,6]( ':' " + h16 + " ) ) )";
    result["ipv6"] = "all( unless any( " + noHexLetter + " '.' all( any( letter digit ) test '::' ) ) "
                     "any( all( repeat[7]( " + h16 + " ':' ) " + h16 + " ) all( repeat[6]( " + h16 + " ':' ) " + ipv4Core + " ) "
                     "all( any( all( repeat[1,7]( " + h16 + " ':' ) ':' ) '::' ) try " + right6 + " ) ) "
                     "any( eot !any( letter digit ':' all( '.' digit ) ) ) )";
    result["ip"] = "any( " + result["ipv4"] + " " + result["ipv6"] + " )";
    result["email"] = "all( repeat[1,64]( any( letter digit '.' '_' '-' '+' '%' ) ) '@' " + label + " repeat[1,10]( '.' " + label + " ) "
                      "any( eot !any( letter digit '_' '@' all( '.' any( letter digit ) ) ) ) )";
    result["url"] = "all( any( ~'https://' ~'http://' ~'ftp://' ) " + label + " repeat[0,10]( '.' " + label + " ) try all( ':' int[1,65535] ) "
                    "repeat[0,@]( any( " + pathChar + " all( " + punct + " test " + pathChar + " ) ) ) )";
    result["mac"] = "all( unless any( " + noHexLetter + " ':' '-' '.' ) any( all( " + h2 + " repeat[5]( ':' " + h2 + " ) ) all( " + h2 +
                    " repeat[5]( '-' " + h2 + " ) ) ) any( eot !any( letter digit ':' '-' ) ) )";
    result["uuid"] = "all( unless any( " + noHexLetter + " '-' ) repeat[8]( " + hex + " ) '-' repeat[4]( " + hex + " ) '-' repeat[4]( " + hex +
                     " ) '-' repeat[4]( " + hex + " ) '-' repeat[12]( " + hex + " ) any( eot !any( letter digit '-' ) ) )";
    result["isodate"] = "all( unless any( letter '.' '/' ) " + dateCore + " any( eot !any( digit all( any( '-' '.' '/' ) digit ) ) ) )";
    result["time"] = "all( unless any( ':' '.' ) " + timeCore + " any( eot !any( digit all( ':' digit ) ) ) )";
    result["isodatetime"] = "all( unless any( letter '.' '/' ) " + dateCore + " any( ~'T' ' ' ) " + timeCore +
                            " try any( ~'Z' all( any( '+' '-' ) " + d2 + " try ':' " + d2 + " ) ) any( eot !any( letter digit all( ':' digit ) ) ) )";
    result["hexcolor"] = "all( '#' any( repeat[8]( " + hex + " ) repeat[6]( " + hex + " ) repeat[4]( " + hex + " ) repeat[3]( " + hex +
                         " ) ) any( eot !any( letter digit ) ) )";
    result["semver"] = "any( all( ~'v' " + semCore + " ) all( unless any( letter '.' ) " + semCore + " ) )";
    return(result);
  }();
  return(builtins);
}

// ****************************************************************************
// get a template by name
// aName - template name
// return source
// ****************************************************************************
std::string TFTemplate::get(const std::string &aName) {
  std::string result = "";
  LOCK_TEMPS
  std::string name = trimText(lowerText(aName));
  auto item = sources.find(name);
  if (item != sources.end()) {
    result = item->second;
  } else {
    // built-in template
    auto builtin = builtinTemplates().find(name);
    if (builtin != builtinTemplates().end())
      result = builtin->second;
  }
  UNLOCK_TEMPS
  return(result);
}

// ****************************************************************************
// add or reset a template 
// aName   - template name
// aSource - template source
// ****************************************************************************
bool TFTemplate::set(const std::string &aName,const std::string &aSource) {
  TFNum num;
  if(textUIntToNum(aName,num))  {
    setError(ERR_NESTED_TEMPLATE + ", '" + aName + "'"); 
    return(false);
  };  
  LOCK_TEMPS

  // a built-in template of the same name is replaced, a user template is not
  if (sources.find(trimText(lowerText(aName))) != sources.end()) {
    setError(ERR_DUPLICATE_TEMPLATE + ", '" + aName + "'");
    UNLOCK_TEMPS
    return(false);
  };   
  sources[trimText(lowerText(aName))] = aSource;
  UNLOCK_TEMPS
  return(true);
}

// ****************************************************************************
// delete a template 
// aName - template name
// ****************************************************************************
bool TFTemplate::clear(const std::string &aName) {
  LOCK_TEMPS
  if (sources.erase(trimText(lowerText(aName))) == 0) {
    UNLOCK_TEMPS
    return(false);
  } else {
    UNLOCK_TEMPS
    return(true);
  }
}

// ****************************************************************************
// delete all templates 
// ****************************************************************************
void TFTemplate::reset() {
  LOCK_TEMPS
  sources.clear();
  UNLOCK_TEMPS
}

// ****************************************************************************
// read template definitions from Scripal source, store under name
//   and erase from source
// syntax:  < name = < template >> 
// aSource - Scripal source code
// ****************************************************************************
void TFTemplate::read(std::string &aSource) {
  std::size_t posPtr = 0;
  LOCK_TEMPS
  
  try {
    while (posPtr < aSource.size()) {
      // next '<' outside texts and comments
      std::size_t beginPtr = findCode(aSource, posPtr, getCP(ctrlTempBegin, 0));
      if (beginPtr == nPos)
        break;
      posPtr = beginPtr + ctrlTempBegin.size();

      // a definition: '<' name '=' '{' on one line, the '{' may follow on the next line
      std::size_t defPos = aSource.find_first_of("=<>{};'\"`\r\n", posPtr);
      if ((defPos == nPos) || (aSource[defPos] != '='))
        continue;
      std::string tempName = trimText(aSource.substr(posPtr, defPos - posPtr));
      std::size_t bodyPtr = aSource.find_first_not_of(" \t\r\n", defPos + 1);
      if ((tempName == "") || (bodyPtr == nPos) || (aSource.compare(bodyPtr, ctrlBlockBegin.size(), ctrlBlockBegin) != 0))
        continue;

      // body up to the matching '}' (any number of lines), then '>'
      std::array<std::size_t, 2> body = getBlock(aSource, bodyPtr, getCP(ctrlBlockBegin, 0), getCP(ctrlBlockEnd, 0), {});
      std::size_t endPtr = (body[1] == nPos) ? nPos : aSource.find_first_not_of(" \t\r\n", body[1] + 1);
      if ((endPtr == nPos) || (aSource.compare(endPtr, ctrlTempEnd.size(), ctrlTempEnd) != 0)) {
        setError(ERR_NO_TEMPLATE_END + ", '" + tempName + "'", beginPtr, aSource);
        break;
      }

      std::string tempSource = aSource.substr(body[0] + ctrlBlockBegin.size(), body[1] - body[0] - ctrlBlockBegin.size());
      set(tempName, cleanBody(tempSource));
   
      aSource.erase(beginPtr, endPtr + ctrlTempEnd.size() - beginPtr);
      posPtr = beginPtr;
    } 
  } catch (std::exception &aC) {
    UNLOCK_TEMPS
    return;
  }
  UNLOCK_TEMPS
  return;
}

// ****************************************************************************
// end of a text in scripal code 
// aSource    - Scripal source code
// aIndex     - position of the opening delimiter
// return     - position after the closing delimiter (or the size of the source)
// ****************************************************************************
std::size_t TFTemplate::skipText(const std::string &aSource, std::size_t aIndex) {
  char32_t delimiter = 0, codePoint = 0;
  std::size_t posPtr = aIndex + getCP(aSource, aIndex, delimiter);
  while (posPtr < aSource.size()) {
    posPtr += getCP(aSource, posPtr, codePoint);
    if (codePoint == escChar) {
      // skip the escaped code point
      if (posPtr < aSource.size())
        posPtr += getCP(aSource, posPtr, codePoint);
    } else if (codePoint == delimiter) {
      break;
    }
  }
  return(posPtr);
}

// ****************************************************************************
// next code point outside texts and comments 
// aSource    - Scripal source code
// aIndex     - start index in source
// aCP        - code point to find
// return     - position of the code point or nPos
// ****************************************************************************
std::size_t TFTemplate::findCode(const std::string &aSource, std::size_t aIndex, char32_t aCP) {
  std::size_t posPtr = aIndex;
  char32_t codePoint = 0;
  while (posPtr < aSource.size()) {
    int len = getCP(aSource, posPtr, codePoint);
    if (codePoint == aCP)
      return(posPtr);
    int index = findIdentifier(SP_GRAMMAR_CTRL, toString(codePoint));
    if ((index != -1) && (identifiers[index].codeID == SP_CTRL_TEXT)) {
      posPtr = skipText(aSource, posPtr);
    } else if (aSource.compare(posPtr, ctrlComment.size(), ctrlComment) == 0) {
      // comment up to the end of the line
      posPtr = aSource.find_first_of("\r\n", posPtr);
    } else {
      posPtr += len;
    }
  }
  return(nPos);
}

// ****************************************************************************
// body of a template definition: without comments and empty lines, lines trimmed,
// so that a body written over several lines works inside an operand
// aBody      - template body between '{' and '}'
// return     - cleaned body
// ****************************************************************************
std::string TFTemplate::cleanBody(const std::string &aBody) {
  // remove comments; a line break inside ( ) or [ ] is a blank, an operand may go over several lines
  std::string code;
  std::size_t posPtr = 0;
  char32_t codePoint = 0;
  int depth = 0;
  while (posPtr < aBody.size()) {
    int len = getCP(aBody, posPtr, codePoint);
    int index = findIdentifier(SP_GRAMMAR_CTRL, toString(codePoint));
    if ((index != -1) && (identifiers[index].codeID == SP_CTRL_TEXT)) {
      std::size_t endPtr = skipText(aBody, posPtr);
      code += aBody.substr(posPtr, endPtr - posPtr);
      posPtr = endPtr;
      continue;
    } 
    if (aBody.compare(posPtr, ctrlComment.size(), ctrlComment) == 0) {
      posPtr = aBody.find_first_of("\r\n", posPtr);
      continue;
    }
    if ((codePoint == '(') || (codePoint == '['))
      ++depth;
    else if (((codePoint == ')') || (codePoint == ']')) && (depth > 0))
      --depth;
    if ((depth > 0) && ((codePoint == '\n') || (codePoint == '\r')))
      code += " ";
    else
      code += aBody.substr(posPtr, len);
    posPtr += len;
  }

  // trim lines, drop empty ones
  std::string result;
  std::size_t lineStart = 0;
  while (lineStart <= code.size()) {
    std::size_t lineEnd = code.find('\n', lineStart);
    if (lineEnd == nPos)
      lineEnd = code.size();
    std::string line = trimText(code.substr(lineStart, lineEnd - lineStart));
    if (line != "") {
      if (result != "")
        result += "\n";
      result += line;
    }
    lineStart = lineEnd + 1;
  }
  return(result);
}

// ****************************************************************************
// find start and end of block enclosed by aStartCP, aEndCP in sripal code 
// skip text block in scripal code unless escaped
// if final code is reached -> break
// aSource    - Scripal source code
// aIndex     - start index in source
// aStartCP   - start marker
// aEndCP     - end marker (must differ from aStartCP!)
// aFinalCP   - quit block, if one of these codepoinst is found -> no result
// return     - start and end of block including ctrl chars or <nPos,nPos>
// ****************************************************************************
std::array<std::size_t, 2> TFTemplate::getBlock(const std::string &aSource, std::size_t aIndex, char32_t aStartCP, char32_t aEndCP, std::vector<char32_t> aFinalCP) {
  std::size_t posPtr = aIndex;
  char32_t codePoint = 0, textPoint = 0;
  int blockLevel = 0;
  bool textOpen = false;
  std::array<std::size_t, 2> result = {nPos, nPos};

  LOCK_TEMPS

  while (posPtr < aSource.size()) {
    int len = getCP(aSource, posPtr, codePoint);

    if (textOpen) {
      if (codePoint == escChar) {
        // an escaped aStartCP/aEndCP in a text is processed, any other escaped code point is skipped
        char32_t nextCP = 0;
        int nextLen = (posPtr + len < aSource.size()) ? getCP(aSource, posPtr + len, nextCP) : 0;
        if ((nextLen == 0) || ((nextCP != aStartCP) && (nextCP != aEndCP))) {
          posPtr += len + nextLen;
          continue;
        }
        posPtr += len;
        codePoint = nextCP;
        len = nextLen;
      } else {
        // only the delimiter that opened the text ends it
        if (codePoint == textPoint)
          textOpen = false;
        posPtr += len;
        continue;
      }
    } else {
      // text starts?
      int index = findIdentifier(SP_GRAMMAR_CTRL, toString(codePoint));
      if ((index != -1) && (identifiers[index].codeID == SP_CTRL_TEXT)) {
        textOpen = true;
        textPoint = codePoint;
        posPtr += len;
        continue;
      }

      // comment: skip up to the end of the line, the line end itself is processed
      if (aSource.compare(posPtr, ctrlComment.size(), ctrlComment) == 0) {
        while ((posPtr < aSource.size()) && (aSource.compare(posPtr, ctrlNL.size(), ctrlNL) != 0) &&
               (aSource.compare(posPtr, ctrlCR.size(), ctrlCR) != 0))
          posPtr += getCP(aSource, posPtr, codePoint);
        continue;
      }

      if ((blockLevel == 0) && (codePoint != aStartCP)) {
        // no block start -> continue
        posPtr += len;
        continue;
      }
    }

    auto it = std::find(aFinalCP.begin(), aFinalCP.end(), codePoint);

    if (it != aFinalCP.end()) {
      result[0] = result[1] = nPos;
      UNLOCK_TEMPS
      return(result);  
    }
    
    // block start symbol?
    if (codePoint == aStartCP) { 
      if (blockLevel == 0)
        result[0] = posPtr;
      ++blockLevel;  
    }

    // block end symbol?
    if (codePoint == aEndCP) {
      --blockLevel;
      if (blockLevel == 0) {
        result[1] = posPtr + len - 1;
        if ((result[0] == nPos) || (result[0] >= result[1]))
          result[0] = result[1] = nPos;
        UNLOCK_TEMPS
        return(result);
      }
    }  
    
    posPtr += len;
  };
 
  if ((result[1] == nPos) || (result[0] >= result[1]))
    result[0] = result[1] = nPos;
  UNLOCK_TEMPS
  return(result);
}

// ****************************************************************************
// replace templates in source
// aSource   - Scripal source code
// result - true if template found  
// ****************************************************************************
bool TFTemplate::apply(std::string &aSource, std::vector<std::string> &aArgs) {
  std::size_t posPtr = 0, endPtr;
  std::string newSource, content;
  int len, count = 0;
  std::array<std::size_t, 2> block, innerBlock;

  LOCK_TEMPS

  newSource = "";
  ++templateLevel;

  // too many recursive calls?
  if (templateLevel > 1000) {
    setError(ERR_NESTED_TEMPLATE, posPtr, aSource); 
    templateLevel = 0;
    UNLOCK_TEMPS
    return(false);
  }

  while (true) {
    // get template call <name <par1><par2>...>
    block = getBlock(aSource, posPtr, getCP(ctrlTempBegin, 0), getCP(ctrlTempEnd, 0), ctrlEndPoints);
    if (block[0] == nPos) {
      newSource += aSource.substr(posPtr, aSource.size() - posPtr);
      break;
    };
 
    // copy source so far
    newSource += aSource.substr(posPtr, block[0] - posPtr);

    // extract pure template call name <par1><par2>..
    std::string tempCall = aSource.substr(block[0] + ctrlTempBegin.size(), block[1] - block[0] - ctrlTempBegin.size());
    if (tempCall.size() == 0) {
      setError(ERR_NO_TEMPLATE, posPtr, aSource); 
      templateLevel = 0;
      UNLOCK_TEMPS
      return(false);
    }
   
    // get arguments in call
    std::vector<std::string> args;
    std::size_t startName = block[0] + ctrlTempBegin.size(), endName = nPos;
    std::size_t curPosPtr = 0;                  // position in tempCall (not in aSource)
    while(true) {
      innerBlock = getBlock(tempCall, curPosPtr, getCP(ctrlBlockBegin, 0),  getCP(ctrlBlockEnd, 0), ctrlEndPoints);
      if (innerBlock[0] == nPos)
        break;
      std::size_t beginArg = innerBlock[0] + ctrlBlockBegin.size();  
      std::size_t lenArg = innerBlock[1] - beginArg;  
      if (args.size() == 0) 
        endName = startName + innerBlock[0] - 1;

      content =  tempCall.substr(beginArg, lenArg);
      apply(content, aArgs);
      args.push_back(content);
      curPosPtr = innerBlock[1] + 1;
      if (curPosPtr >= tempCall.size())
        break;
    }
    
    if (endName == nPos)
      endName = block[1] - ctrlTempEnd.size();

    // get template name or argument
    content =  aSource.substr(startName, endName - startName + 1);

    int argIndex = -1;
 
    TFNum num;
    if(textUIntToNum(content,num)) 
      argIndex = (int)num;
    
    // find template source or argument
    if (argIndex >= 0) {
      // substitute from argument
      if (argIndex > aArgs.size()) {
        setError(ERR_NO_TEMPLATE, posPtr, aSource); 
        templateLevel = 0;
        UNLOCK_TEMPS
        return(false);          
      }
      newSource += aArgs[argIndex - 1];    
    } else {
      // substitute from template 
      std::string orgTempSource = get(content);

      if (orgTempSource == "") {     
        setError(ERR_NO_TEMPLATE, posPtr, aSource); 
        templateLevel = 0;     
        UNLOCK_TEMPS
        return(false);     
      }
      std::string tempSource = orgTempSource;
      apply(tempSource, args);
      newSource += tempSource;    
    };

    ++count;  
    // find next template after template call
    posPtr = block[1] + 1;
  } 

  --templateLevel;
  UNLOCK_TEMPS
  if (count > 0) {
    aSource = newSource;
    return(true);
  } else {
    return(false);
  }    
}

// ****************************************************************************
// store templates in given file
// aFile   - file name
// return  - true on success
// ****************************************************************************
bool TFTemplate::store(const std::string &aFile) {
  LOCK_TEMPS
  std::ofstream file(aFile, std::ios_base::binary);
 
  if (file.is_open()) {
    std::string json = toJSON({"all"});
    file.write(json.c_str(), json.size());
    UNLOCK_TEMPS
    return(true);
  } else {
    setError(ERR_FILE +", cannot open file '" + aFile + "'");
  }
  UNLOCK_TEMPS
  return(false);
}  

// ****************************************************************************
// restore templates from given file, add to current ones
// aFile   - file name
// return  - true on success
// ****************************************************************************
bool TFTemplate::restore(const std::string &aFile) {
  LOCK_TEMPS
  std::ifstream file(aFile, std::ios_base::binary);
  
  if (file.is_open()) {
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string json = buffer.str();
    UNLOCK_TEMPS
    return(fromJSON(json));
  } else {
    setError(ERR_FILE + ", cannot open file '" + aFile + "'");
  };
  UNLOCK_TEMPS
  return(false);
} 

// ****************************************************************************
// convert templates to JSON format
// aVec - specify names to store or {"all"} for entire config
// return - config as JSON
// ****************************************************************************
std::string TFTemplate::toJSON(std::vector<std::string> aVec) {
  Poco::JSON::Object::Ptr cJSON = new Poco::JSON::Object(Poco::JSON_PRESERVE_KEY_ORDER);
  LOCK_TEMPS

  if (std::find(aVec.begin(), aVec.end(), "all") != aVec.end()) {
    for (auto it = sources.begin(); it != sources.end(); it++) {
      cJSON->set(it->first,  it->second);
    };
  } else {
    // named templates, also built-in ones ("all" holds the user's templates only)
    for (auto &it : aVec) {
      std::string source = get(it);
      if (source != "")
        cJSON->set(it, source);
    }
  }

  std::stringstream ss;
  cJSON->stringify(ss, 2, 5);
  UNLOCK_TEMPS
  return(ss.str());
}

// ****************************************************************************
// read templates from JSON format (also only parts)
// aJSON - templates as JSON
// ****************************************************************************
bool TFTemplate::fromJSON(const std::string &aJSON) {
  LOCK_TEMPS
  try {
    Poco::JSON::Parser parser;
    Poco::Dynamic::Var result = parser.parse(aJSON);
    Poco::JSON::Object::Ptr cJSON = result.extract<Poco::JSON::Object::Ptr>();
    Poco::Dynamic::Var value; 
    Poco::JSON::Object::NameList names;

    cJSON->getNames(names);
    for (std::size_t i = 0; i < names.size(); ++i) {
      value = cJSON->get(names[i]);
      set(names[i], value);
    };
 
  } catch (const std::exception &aExp) {
      UNLOCK_TEMPS
      return(false);
  } 
  UNLOCK_TEMPS
  return(true);
}



TFTemplate templates;

}