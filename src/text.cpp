// Copyright © 2025 Oliver Flick + Miroslaw Kuziemski  
// License:  BSL 1.0

#include "algos.hpp"
#include "text.hpp"
#include "extern.hpp"

namespace Scripal {

// ****************************************************************************
// is code point a letter? 
// aCodePoint - code point
// return true if letter
// ****************************************************************************
bool isLetter(char32_t aCodePoint) {
  // ASCII fast path, same result as Poco::Unicode::isAlpha
  if (aCodePoint < 128)
    return(((aCodePoint | 0x20) >= 'a') && ((aCodePoint | 0x20) <= 'z'));
  return(Poco::Unicode::isAlpha(aCodePoint));
}

// ****************************************************************************
// is code point white space (space, tab, line feed, no-break space ...)?
// aCodePoint - code point
// return true if white space
// ****************************************************************************
bool isWhiteSpace(char32_t aCodePoint) {
  return((aCodePoint == ' ') || (aCodePoint == '\t') || (aCodePoint == '\n') || (aCodePoint == '\r') || \
         Poco::Unicode::isSpace(aCodePoint));
}

// ****************************************************************************
// is code point alphanumerical? 
// aCodePoint - code point
// return true if alphanumerical
// ****************************************************************************
bool isAlphaNum(char32_t aCodePoint) {
  // ASCII fast path, same result as Poco::Unicode::isAlpha/isDigit
  if (aCodePoint < 128)
    return((((aCodePoint | 0x20) >= 'a') && ((aCodePoint | 0x20) <= 'z')) || ((aCodePoint >= '0') && (aCodePoint <= '9')));
  return(Poco::Unicode::isAlpha(aCodePoint) || Poco::Unicode::isDigit(aCodePoint));
}

// ****************************************************************************
// is code point a digit? 
// aCodePoint - code point
// aAttrs     - attributes controlling if hex or decimal digit ist involved
// return true if digit
// ****************************************************************************
bool isDigit(char32_t aCodePoint, bool aAttrs[_SP_ATTR_END]) {
  static std::set<char32_t> hexChars {'a','A','b','B','c','C','d','D','e','E','f','F','0','1','2','3','4','5','6','7','8','9' };
  static std::set<char32_t> octChars {'0','1','2','3','4','5','6','7'};
  static std::set<char32_t> binChars {'0','1'};

  // ASCII fast path: same result as the sets and Poco::Unicode::isDigit,
  // translateDigits maps ASCII digits to themselves
  if (aCodePoint < 128) {
    if (aAttrs[SP_ATTR_HEX]) 
      return(((aCodePoint >= '0') && (aCodePoint <= '9')) || (((aCodePoint | 0x20) >= 'a') && ((aCodePoint | 0x20) <= 'f')));
    if (aAttrs[SP_ATTR_OCT]) 
      return((aCodePoint >= '0') && (aCodePoint <= '7'));
    if (aAttrs[SP_ATTR_BIN]) 
      return((aCodePoint == '0') || (aCodePoint == '1'));
    return((aCodePoint >= '0') && (aCodePoint <= '9'));
  }

  if (config.translateDigits) convertDigit(aCodePoint);
  
  if (aAttrs[SP_ATTR_HEX]) { 
    if (hexChars.find(aCodePoint) != hexChars.end()) return(true);
     return(false);  
  } else if (aAttrs[SP_ATTR_OCT]) { 
    if (octChars.find(aCodePoint) != octChars.end()) return(true);
     return(false);  
  } else if (aAttrs[SP_ATTR_BIN]) { 
    if (binChars.find(aCodePoint) != binChars.end()) return(true);
     return(false);  
  } else {
    // decimal numbers
    return(Poco::Unicode::isDigit(aCodePoint));
  };
  
  return(false);  
}

// ****************************************************************************
// convert decimal number in string to TFNum type
// aString       - string holding number
// aNum          - converted float
// aDecimalPoint - decimal point
// aThousandsSep - thousands separator
// return true if successfull
// ****************************************************************************
// Poco takes the separators as char: a number with other separators (U+00A0, U+2019 ...) is
// rewritten with '.' as decimal point and without thousands separators
static std::string asciiSeparators(const std::string &aString, char32_t aDecimalPoint, char32_t aThousandsSep) {
  std::string buffer;
  for (std::size_t pos = 0; pos < aString.size(); ) {
    char32_t codePoint;
    int len = getCP(aString, pos, codePoint);
    if (len <= 0)
      len = 1;
    if (codePoint == aDecimalPoint)
      buffer += '.';
    else if (codePoint != aThousandsSep)
      buffer.append(aString, pos, len);
    pos += len;
  }
  return(buffer);
}

bool textTFNumToNum(const std::string &aString, TFNum &aNum, char32_t aDecimalPoint, char32_t aThousandsSep) {
  try {
    std::string buffer;
    const std::string *source = &aString;
    if ((aDecimalPoint > 127) || (aThousandsSep > 127)) {
      buffer = asciiSeparators(aString, aDecimalPoint, aThousandsSep);
      source = &buffer;
      aDecimalPoint = '.';
      aThousandsSep = ',';
    }
    if (config.translateDigits) {
      std::string digits = *source;
      convertStrDigits(digits);
      aNum = Poco::NumberParser::parseFloat(digits, (char)aDecimalPoint, (char)aThousandsSep);
    } else {
      aNum = Poco::NumberParser::parseFloat(*source, (char)aDecimalPoint, (char)aThousandsSep);
    }
  } catch (std::exception &aExp) {
    aNum = NAN;
    return(false);
  }  
  return(true);
}

// ****************************************************************************
// convert true unsigned integer number in string to TFNum type
// aString - string holding number
// aNum    - converted integer
// return true if successfull
// ****************************************************************************
bool textUIntToNum(const std::string &aString, TFNum &aNum) {
  try {
    char32_t thousandsSep = config.thousandsSep;
    std::string buffer = (thousandsSep > 127) ? asciiSeparators(aString, (char32_t)0xFFFFFFFF, thousandsSep) : aString;
    if (thousandsSep > 127)
      thousandsSep = ',';
    if (config.translateDigits)
      convertStrDigits(buffer);
    aNum = Poco::NumberParser::parseUnsigned64(buffer, (char)thousandsSep);
  } catch (std::exception &aExp) {
    aNum = NAN;
    return(false);
  }  
  return(true);
}

// ****************************************************************************
// convert binary number in string to TFNum type
// aString - string holding number
// aNum    - converted binary
// return true if successfull
// ****************************************************************************
bool textBinToNum(const std::string &aString, TFNum &aNum) {
  std::size_t pos;
  try {
    if (config.translateDigits) {
      std::string buffer = aString;
      convertStrDigits(buffer);
      aNum = stoi(buffer, &pos, 2);
    } else {
      aNum = stoi(aString, &pos, 2);
    }  
    if (pos != aString.size()) {
      aNum = NAN;
      return(false);
    }
  } catch (std::exception &aExp) {
    aNum = NAN;
    return(false);
  }
  return(true);
}

// ****************************************************************************
// convert octal number in string to TFNum type
// aString - string holding number
// aNum    - converted octal
// return true if successfull
// ****************************************************************************
bool textOctToNum(const std::string &aString, TFNum &aNum) {
  try {
    if (config.translateDigits) {
      std::string buffer = aString;
      convertStrDigits(buffer);
      aNum = Poco::NumberParser::parseOct64(buffer);
    } else {
      aNum = Poco::NumberParser::parseOct64(aString);
    }  
  } catch (std::exception &aExp) {
    aNum = NAN;
    return(false);
  }  
  return(true);
}

// ****************************************************************************
// convert hexadecimal number in string to TFNum type
// aString - string holding number
// aNum    - converted hex
// return true if successfull
// ****************************************************************************
bool textHexToNum(const std::string &aString, TFNum &aNum) {
  try {
    if (config.translateDigits) {
      std::string buffer = aString;
      convertStrDigits(buffer);
      aNum = Poco::NumberParser::parseHex64(buffer);
    } else {
      aNum = Poco::NumberParser::parseHex64(aString);
    }  
  } catch (std::exception &aExp) {
    aNum = NAN;
    return(false);
  }  
  return(true);
}

// ****************************************************************************
// convert std::size_t number to string with fixed length, zero padded
// aNum   - number 
// aLen   - string length
// return - string
// ****************************************************************************
std::string intToFixText(std::size_t aNum, std::size_t aLen) {
  std::ostringstream ostr;

  ostr << std::setfill('0') << std::setw(aLen) << aNum ;
  return (ostr.str());
}

// ****************************************************************************
// convert number to string in binary representation
// aNum    - number
// aString - string holding number
// return true if successfull
// ****************************************************************************
bool numBinToText(TFNum &aNum, std::string &aString) {
  try {
    aString = std::bitset<128>(abs((int64_t)aNum)).to_string(); 
    while (aString[0] == '0')
      aString.erase(0, 1);
    if (aString == "")
      aString = "0";  
    if (aNum < 0) 
      aString.insert(0, "-");
  } catch (std::exception &aExp) {
    return(false);
  }  
  return(true);
}

// ****************************************************************************
// convert number to string in octal representation
// aNum    - number
// aString - string holding number
// return true if successfull
// ****************************************************************************
bool numOctToText(TFNum &aNum, std::string &aString) {
  try {
    Poco::intToStr<int64_t>((int64_t)aNum, 8, aString, false, -1, ' ', 0);
    if (aNum < 0) 
      aString.insert(0, "-");
  } catch (std::exception &aExp) {
    return(false);
  }  
  return(true);
}

// ****************************************************************************
// convert number to string in hex representation
// aNum    - number
// aString - string holding number
// return true if successfull
// ****************************************************************************
bool numHexToText(TFNum &aNum, std::string &aString) {
  try {
    Poco::intToStr<int64_t>((int64_t)aNum, 16, aString, false, -1, ' ', 0);
    if (aNum < 0) 
      aString.insert(0, "-");
  } catch (std::exception &aExp) {
    return(false);
  }  
  return(true);
}

// ****************************************************************************
// convert number to string in float representation
// aNum    - number
// aString - string holding number
// return true if successfull
// ****************************************************************************
bool numFloatToText(TFNum &aNum, std::string &aString) {
  try {
    aString = "";
    Poco::NumberFormatter::append(aString, aNum);
    if (config.decimalPoint != '.') {
      replacePart(aString, ".", toString(config.decimalPoint));
    } 
  } catch (std::exception &aExp) {
    return(false);
  }  
  return(true);
}

// ****************************************************************************
// convert number to string in float representation
// aNum       - number
// aString    - string holding number
// aPrecision - round to x decimals
// return true if successfull
// ****************************************************************************
bool numFloatToText(TFNum &aNum, std::string &aString, std::size_t aPrecision) {
  try {
    aString = "";
    Poco::NumberFormatter::append(aString, aNum, aPrecision);
    if (config.decimalPoint != '.') {
      replacePart(aString, ".", toString(config.decimalPoint));
    } 
  } catch (std::exception &aExp) {
    return(false);
  }  
  return(true);
}

// ****************************************************************************
// convert number to string in float representation with decimal precision
// aNum       - number
// aString    - string holding number
// aPrecision - precision
// return true if successfull
// ****************************************************************************
bool numFloatToText(TFNum &aNum, std::string &aString, int aPrecision) {
  try {
    aString = "";
    Poco::NumberFormatter::append(aString, aNum, aPrecision);
    if (config.decimalPoint != '.') {
      replacePart(aString, ".", toString(config.decimalPoint));
    } 
  } catch (std::exception &aExp) {
    return(false);
  }  
  return(true);
}

// ****************************************************************************
// convert any number (controlled by attributes) in string to TFNum type
// aString - string holding number
// aNum    - converted number
// aAttrs  - attributes controlling if hex,oct etc. digits are involved
// aDecimalPoint - decimal point
// aThousandsSep - thousands separator
// return true if successfull
// ****************************************************************************
bool textToNum(const std::string &aString, TFNum &aNum, bool aAttrs[_SP_ATTR_END], char32_t aDecimalPoint, char32_t aThousandsSep) {
  // the prefixes 0x (hex), 0o (oct) and 0b (bin) are not part of the digits
  auto digits = [&aString](char aPrefix) {
    if ((aString.size() > 2) && (aString[0] == '0') && ((aString[1] | 0x20) == aPrefix))
      return(aString.substr(2));
    return(aString);
  };
  if (aAttrs[SP_ATTR_HEX]) {
    return(textHexToNum(digits('x'), aNum));
  } else if (aAttrs[SP_ATTR_OCT]) {
    return(textOctToNum(digits('o'), aNum));
  } else if (aAttrs[SP_ATTR_BIN]) {
    return(textBinToNum(digits('b'), aNum));
  } else {
    return(textTFNumToNum(aString, aNum, aDecimalPoint, aThousandsSep));
  }
  return(false);  
}

// ****************************************************************************
// convert any TFNum number (controlled by attributes) to string
// aNum    - number
// aAttrs  - attributes controlling if hex,oct etc. digits are involved
// return number as string
// ****************************************************************************
bool numToText(TFNum &aNum, std::string &aString, bool aAttrs[_SP_ATTR_END]) {
  if (aAttrs[SP_ATTR_HEX]) {
    return(numHexToText(aNum, aString));
  } else if (aAttrs[SP_ATTR_OCT]) {
    return(numOctToText(aNum, aString));
  } else if (aAttrs[SP_ATTR_BIN]) {
    return(numBinToText(aNum, aString));
  } else {
    return(numFloatToText(aNum, aString));
  }
  return(false);  
}

// ***************************************************************************
// replace all parts of string 
// aText    - string
// aSearch  - substring to find
// aReplace - string to substitute with
// ***************************************************************************
void replacePart(std::string &aText, const std::string &aSearch, const std::string &aReplace) {
  if (aSearch.size() == 0)
    return;
    
  size_t pos = aText.find(aSearch);
  while (pos != nPos) {
    aText.replace(pos, aSearch.size(), aReplace);
    pos = aText.find(aSearch, pos + aReplace.size());
  }
}

// ***************************************************************************
// unescape text 
// aText - string
// ***************************************************************************
void unescape(std::string &aText) {
  // one pass from the left: '\\' is one backslash, \' \" and \` the delimiter itself; any other backslash stays
  std::string result;
  result.reserve(aText.size());
  for (std::size_t pos = 0; pos < aText.size(); ++pos) {
    if ((aText[pos] == '\\') && (pos + 1 < aText.size()) &&
        ((aText[pos + 1] == '\\') || (aText[pos + 1] == '\'') || (aText[pos + 1] == '"') || (aText[pos + 1] == '`'))) 
      ++pos;
    result += aText[pos];
  }
  aText = result;
}

// ***************************************************************************
// show control characters in printable format 
// aText - string
// ***************************************************************************
void printCtrl(std::string &aText) {
 replacePart(aText, "\x00", "\\x00");  
 replacePart(aText, "\x01", "\\x01");  
 replacePart(aText, "\x02", "\\x02");  
 replacePart(aText, "\x03", "\\x03");  
 replacePart(aText, "\x04", "\\x04");  
 replacePart(aText, "\x05", "\\x05");  
 replacePart(aText, "\x06", "\\x06");  
 replacePart(aText, "\a", "\\a");  
 replacePart(aText, "\b", "\\b");  
 replacePart(aText, "\t", "\\t");  
 replacePart(aText, "\n", "\\n");  
 replacePart(aText, "\v", "\\v");  
 replacePart(aText, "\f", "\\f");  
 replacePart(aText, "\r", "\\r");  
 replacePart(aText, "\x0e", "\\x0e");  
 replacePart(aText, "\x0f", "\\x0f");  
 replacePart(aText, "\x10", "\\x10");  
 replacePart(aText, "\x11", "\\x11");  
 replacePart(aText, "\x12", "\\x12");  
 replacePart(aText, "\x13", "\\x13");  
 replacePart(aText, "\x14", "\\x14");  
 replacePart(aText, "\x15", "\\x15");  
 replacePart(aText, "\x16", "\\x16");  
 replacePart(aText, "\x17", "\\x17");  
 replacePart(aText, "\x18", "\\x18");  
 replacePart(aText, "\x19", "\\x19");  
 replacePart(aText, "\x1A", "\\x1A");  
 replacePart(aText, "\x1B", "\\x1B");  
 replacePart(aText, "\x1C", "\\x1C");  
 replacePart(aText, "\x1D", "\\x1D");  
 replacePart(aText, "\x1E", "\\x1E");  
 replacePart(aText, "\x1F", "\\x1F");  
}

// ***************************************************************************
// trim string
// aText  - string
// return - converted text
// ***************************************************************************
std::string trimText(const std::string &aText) {
  return(Poco::trim(aText));
}

// ***************************************************************************
// trim argument from enclosing "
// aText  - string
// return - converted text
// ***************************************************************************
std::string trimArg(const std::string &aText) {
  std::string result = aText;
  if (result[0] == '"')
    result.erase(0,1);
  if (result.back() == '"')
    result.pop_back();
  return(result);  
}

// ***************************************************************************
// convert string to lower case characters
// aText  - string
// return - converted text
// ***************************************************************************
std::string lowerText(const std::string &aText) {
  return(Poco::UTF8::toLower(aText));
}

// ***************************************************************************
// convert  convert string to upper case characters
// aText  - string
// return - converted text
// ***************************************************************************
std::string upperText(const std::string &aText) {
  // ASCII fast path, same result as Poco::UTF8::toUpper
  bool ascii = true;
  for (unsigned char c : aText)
    if (c >= 128) { ascii = false; break; }
  if (ascii) {
    std::string result(aText);
    for (char &c : result)
      if ((c >= 'a') && (c <= 'z')) c -= 0x20;
    return(result);
  }
  return(Poco::UTF8::toUpper(aText));
}

// ***************************************************************************
// test if string is all lower case
// aText - string
// return - true if all lower
// ***************************************************************************
bool isLowerText(const std::string &aText) {
  return(Poco::UTF8::toLower(aText) == aText);
}

// ***************************************************************************
// test if string is all upper case
// aText - string
// return - true if all upper
// ***************************************************************************
bool isUpperText(const std::string &aText) {
  return(Poco::UTF8::toUpper(aText) == aText);
}

// ***************************************************************************
// compare two strings by given method case sensitive, longer string is bigger
// aText1   - first string
// aText2   - second string
// return   - COMPARE_EQUAL, COMPARE_LESS, COMPARE_GREATER
// ***************************************************************************
uint8_t compareText(const std::string &aText1, const std::string &aText2) {
  int cmp = aText1.compare(aText2);
  if (cmp == 0)
    return(CMP_EQU);
  else if(cmp < 0)   
    return(CMP_LSS);
  else   
    return(CMP_GTR);
}
 
// ***************************************************************************
// compare two strings by given method case insensitive
// aText1   - first string
// aText2   - second string
// return   - COMPARE_EQUAL, COMPARE_LESS, COMPARE_GREATER
// ***************************************************************************
uint8_t compareTextICase(const std::string &aText1, const std::string &aText2) {
  int cmp = Poco::UTF8::icompare(aText1, aText2);
  if (cmp == 0)
    return(CMP_EQU);
  else if(cmp < 0)   
    return(CMP_LSS);
  else   
    return(CMP_GTR);
  
  return(CMP_GTR);
}
 
// ***************************************************************************
// compare two collation keys
// aCollation1 - first string
// aCollation2 - second string
// return      - COMPARE_EQUAL, COMPARE_LESS, COMPARE_GREATER
// ***************************************************************************
uint8_t compareCollation(const std::string& aCollation1, const std::string& aCollation2) {
  int cp = aCollation1.compare(aCollation2);
  if (cp < 0)
    return(CMP_LSS);
  else if (cp == 0)  
    return(CMP_EQU);
  else   
    return(CMP_GTR);
}

// ***************************************************************************
// find a string in a string vector
// aVec     - vector holding string
// aString  - input string
// return   -  nPos if not found, else index
// ***************************************************************************
std::size_t findText(std::vector<std::string> &aVec, const std::string &aString) {
  for(std::vector<std::string>::iterator it = aVec.begin(); it < aVec.end(); it++) {
    if (compareText(*it, aString) == CMP_EQU)
      return it - aVec.begin();
  }
  return (nPos);
}

// ***************************************************************************
// get a UTF-8 code point size in string
// aText  - string
// aIndex - byte index 0..
// return - size in bytes needed for storage or 0 for no or invalid character
// ***************************************************************************
int getCPSize(const std::string &aText, const std::size_t aIndex) {
  // ASCII fast path, same result as Poco::UTF8Encoding::sequenceLength
  if (static_cast<unsigned char>(aText.c_str()[aIndex]) < 128)
    return(1);
  Poco::UTF8Encoding utf8;
  int nBytes = utf8.sequenceLength((const unsigned char*)&aText[aIndex], 4);
  if (nBytes <= 0) 
    return(0);
  else  
    return(nBytes);
}

// ***************************************************************************
// get a UTF-8 code point size in media
// aText  - text media
// aIndex - byte index 0..
// return - size in bytes needed for storage or 0 for no or invalid character
// ***************************************************************************
int getCPSize(TFAccess &aText, const std::size_t aIndex) {
  if (aText.accessType == M_STRING) {
    return(getCPSize(*aText.mString, aIndex));
  } else {
    return(getCPSize(aText.substr(aIndex, 4), 0));
  }
}

// ***************************************************************************
// return UTF-8 codepoint at given byte index
// aText   - input string
// aIndex  - byte index 0..
// return  - codepoint
// ***************************************************************************
char32_t getCP(const std::string &aText, const std::size_t aIndex) {
  // ASCII fast path, same result as Poco::UTF8Encoding::convert
  unsigned char c = static_cast<unsigned char>(aText.c_str()[aIndex]);
  if (c < 128)
    return(c);
  Poco::UTF8Encoding utf8;
  char32_t result = utf8.convert((const unsigned char*)aText.c_str() + aIndex);
  return(result); 
}

// ***************************************************************************
// return UTF-8 codepoint at given byte index in media
// aText   - text media
// aIndex  - byte index 0..
// return  - codepoint
// ***************************************************************************
char32_t getCP(TFAccess &aText, const std::size_t aIndex) {
  if (aText.accessType == M_STRING) {
    return(getCP(*aText.mString, aIndex));
  } else {
    return(getCP(aText.substr(aIndex, 4), 0));
  }  
} 
  
// ***************************************************************************
// get a UTF-8 codepoint at given byte index
// aText      - input string
// aIndex     - byte index 0.. 
// aCodePoint - code point to read
// return - number of bytes in character , 0 if error
// ***************************************************************************
int getCP(const std::string &aText, const std::size_t aIndex, char32_t &aCodePoint) {
  int nBytes;

  nBytes = getCPSize(aText, aIndex);
  if (nBytes != 0) {
    aCodePoint = getCP(aText, aIndex);
	} 
  return(nBytes);
}

// ***************************************************************************
// get a UTF-8 codepoint at given byte index in media
// aText      - text media
// aIndex     - byte index 0.. 
// aCodePoint - code point to read
// return     - number of bytes in character , 0 if error
// ***************************************************************************
int getCP(TFAccess &aText, const std::size_t aIndex, char32_t &aCodePoint) {
  switch (aText.accessType) {
    case M_STRING:
      return(getCP(*aText.mString, aIndex, aCodePoint));
    case M_FILE:
      return(getCP(aText.substr(aIndex, 4), 0, aCodePoint));
  }    
  return(' ');
}

// ***************************************************************************
// find first code point unequal aCodePoint
// aText      - input string
// aIndex     - index in string
// aCodePoint - skip this codepoint
// return     - index of first different codepoint or nPos 
// ***************************************************************************
std::size_t skipCP(const std::string &aText, std::size_t aIndex, char32_t aCodePoint) {
  std::size_t index = aIndex;
  char32_t codePoint = 0;
 
  while (index < aText.size())  {
    int len = getCP(aText, index, codePoint);
    if (codePoint == aCodePoint) 
      index += len;
    else
      return(index);  
  }  

  return(nPos);  
}

// ***************************************************************************
// get no. of codepoints in string
// aString  - string  
// return   - no. of codepoints 
// **************************************************************************
std::size_t getCPLen(const std::string &aString) {
  std::size_t index = 0, len, result = 0;
  char32_t codePoint;
  while (index < aString.size()) {
    len = getCP(aString, index, codePoint);
    index += len;
    ++result;
  }
  return(result);  
}

// ****************************************************************************
// convert code point to UTF-8 string 
// aCodePoint - code point
// return     - strîng
// ****************************************************************************
std::string toString(char32_t aCodePoint) {
  Poco::UTF8Encoding utf8;
  std::string result((size_t)4, 0);

  int len = utf8.convert(aCodePoint, (unsigned char*)result.c_str(), 4);
  result.resize(len);
  return(result);
}

// ****************************************************************************
// convert UTF-8 string to code point  (only first codepoint in string)
// aCodePoint - code point
// return     - strîng
// ****************************************************************************
char32_t fromString(const std::string &aString) {
  return(getCP(aString, 0));
}

// ***************************************************************************
// get the index of next UTF-8 code point after given byte index
// aText    - input string
// aIndex   - byte index 0..
// return   - index of next char (nPos if no more found)
// ***************************************************************************
std::size_t getNextCP(const std::string &aText, std::size_t aIndex) {
  std::size_t result = aIndex; 
  char32_t cp;
 
  std::size_t len = getCP(aText, aIndex, cp);
  result += len;
  if (result >= aText.size())
    result = nPos;
  return(result);
}

// ***************************************************************************
// get the index of next aCount UTF-8 code points after given byte index
// aText    - input string
// aIndex   - byte index 0..
// aCount   - no. of code points to skip
// return   - index of char (nPos if no more found)
// ***************************************************************************
std::size_t getNextCP(TFAccess &aText, std::size_t aIndex, std::size_t aCount) {
  std::size_t result = aIndex; 
  char32_t cp;
 
  std::size_t len;
  for (std::size_t index = 0; index < aCount; ++index) {
    len = getCP(aText, aIndex, cp);
    if (len == nPos)
      return(nPos);
    result += len;
    if (result >= aText.size())
      return(nPos);
  };
  return(result);
}

// ***************************************************************************
// get the index of next UTF-8 code point after given byte index in media
// aText    - text  media
// aIndex   - byte index 0..
// return   - index of next char (nPos if no more found)
// ***************************************************************************
std::size_t getNextCP(TFAccess &aText, std::size_t aIndex) {
  switch (aText.accessType) {
    case M_STRING:
      return(getNextCP(*aText.mString, aIndex));
      break;
    case M_FILE:
      std::size_t pos = getNextCP(aText.substr(aIndex, 4 * 2), 0);
      if (pos == nPos) 
        return(nPos);
       else 
        return(aIndex + pos);       
      break;
  }
  return(0);
}

// ***************************************************************************
// get the index of previous UTF-8 code point before given byte index
// aText    - input string
// aIndex   - byte index 0.., must be at beginning of code point
// return   - index (nPos if no more found)
// ***************************************************************************
std::size_t getPrevCP(const std::string &aText, std::size_t aIndex) {
  Poco::UTF8Encoding utf8;
  if (aIndex == 0)
    return(nPos);
  
  if (aIndex == nPos) {
    aIndex = aText.size() - 1;
  } else {
    --aIndex;
  };
  
  // find beginning of previous code point
  while (!utf8.isLegal((const unsigned char*)&aText[aIndex],1)) {
    if (aIndex == 0)
      return(nPos);
    --aIndex;
  }  

  return(aIndex);
}

// ***************************************************************************
// get the index of previous UTF-8 code point before given byte index in media
// aText    - text media
// aIndex   - byte index 0..
// return   - index (nPos if no more found)
// ***************************************************************************
std::size_t getPrevCP(TFAccess &aText, std::size_t aIndex) {
  if (aText.accessType == M_STRING) {
    return(getPrevCP(*aText.mString, aIndex));
  } else {
    if (aIndex == 0)
      return(nPos);
    std::size_t curIndex, newIndex;
    if (aIndex <= 3)
      curIndex = 0;
    else 
      curIndex = aIndex - 4; // maximum size UTF-8
    newIndex = getPrevCP(aText.substr(curIndex, 8), aIndex - curIndex);
    if (newIndex == nPos)
      return(nPos);
    else   
      return(curIndex + newIndex); 
  };
}

// ***************************************************************************
// test for begin of line (first character in line) in media
// aText    - text media 
// aIndex   - byte index 0..
// return   - index (nPos if not BOL)
// ***************************************************************************
std::size_t testBOL(TFAccess &aText, std::size_t aIndex) {
  if (aIndex == 0)
    return(aIndex);

  if ( (aText.get(aIndex - 1) == '\r') || (aText.get(aIndex - 1) == '\n')) 
    return(aIndex);

  return(nPos);
}

// ***************************************************************************
// find end of line  (last end-of-line control character) in media
// aText    - text media
// aIndex   - byte index 0..
// return   - index (nPos if not EOL)
// ***************************************************************************
std::size_t findEOL(TFAccess &aText, std::size_t aIndex) {
  if (aIndex == aText.size() - 1) 
    return(aIndex);
    
  if ((aText.get(aIndex) == '\r') && (aText.get(aIndex + 1) == '\n')) 
      return(aIndex + 1);

  if ((aText.get(aIndex) == '\r') || (aText.get(aIndex) == '\n'))  
    return(aIndex);

  return(nPos);
}

// ***************************************************************************
// test for begin of word  (first character in word) in media
// aText    - text media
// aIndex   - byte index 0..
// return   - index (nPos if not BOL)
// ***************************************************************************
std::size_t testBOW(TFAccess &aText, std::size_t aIndex) {
  char32_t codePoint = 0;

  codePoint = getCP(aText, aIndex);
  if (isLetter(codePoint)) {
    std::size_t prevPos = getPrevCP(aText, aIndex);
    if (prevPos == nPos) 
      return(aIndex);  
    codePoint = getCP(aText, prevPos);
    if (!isLetter(codePoint))
      return(aIndex);  
  };

  return(nPos);
}

// ***************************************************************************
// find end of word (first character after word), may be end of previous
// character in media
// aText    - text media
// aIndex   - byte index 0..
// return - index (nPos if not BOL)
// ***************************************************************************
std::size_t findEOW(TFAccess &aText, std::size_t aIndex) {
  char32_t codePoint = 0;

  codePoint = getCP(aText, aIndex);
  if (!isLetter(codePoint)) {
    std::size_t prevPos = getPrevCP(aText, aIndex);
    if (prevPos == nPos) 
      return(nPos);  
    codePoint = getCP(aText, prevPos);
    if (isLetter(codePoint))
      return(aIndex - 1);  
  } 

  return(nPos);
}

// ***************************************************************************
// test for sentence begin (first character in sentence) in media
// aText    - text media
// aIndex   - byte index 0..
// return   - index (nPos if not BOS)
// ***************************************************************************
std::size_t testBOS(TFAccess &aText, std::size_t aIndex) {
  char32_t codePoint = 0;
  bool blankCtrl = false, endMarker = false;
  std::size_t index = aIndex;
  codePoint = getCP(aText, index);
  
  // sentence must start with non-space
  if (codePoint == ' ')
    return(nPos);
 
  // no other chars before alphanum -> BOS detected
  if (index == 0)
    return(aIndex);
    
  // skip space and controls
  while (index != 0) {
    --index;
    codePoint = getCP(aText, index);
    if (codePoint > ' ') {
      break;
    } else {
     blankCtrl = true;
     if (index == 0)
       return(aIndex);
    }  
  }
 
  // end of sentence marker found?
  for (std::size_t i = 0; i < config.sentenceEnd.size(); ++i) {
    std::size_t len = config.sentenceEnd[i].size();
    if (index >= len)  
      if (aText.substr(index, len) == config.sentenceEnd[i]) {   
        endMarker = true;
        break;
      }
  };

  if (!endMarker) 
    return(nPos);
 
  // at least one space and marker
  if (blankCtrl) 
    return(aIndex);

  return(nPos);
}

// ***************************************************************************
// test for end of sentence (first character after end-of-sentence punctuation)
// in media
// aText    - text media
// aIndex   - byte index 0..
// return   - index (nPos if not EOS)
// ***************************************************************************
std::size_t findEOS(TFAccess &aText, std::size_t aIndex) {
  bool eosSign = false;
  std::size_t index = aIndex, len;
  
  if (index < 2)
    return(nPos);
  
  for (std::size_t i = 0; i < config.sentenceEnd.size(); ++i) {
    len = config.sentenceEnd[i].size();
    if (index + len - 1 < aText.size())  
      if (aText.substr(index, len) == config.sentenceEnd[i]) {
        eosSign = true;
      }   
  }
  
  if (eosSign) {
    // no space but end of text
    if (aIndex == aText.size() - 1)
      return(aIndex);
 
    char32_t codePoint = 0;
    codePoint = getCP(aText, index + len);
    if (codePoint <= ' ') 
      // sentence ends at end of sentence sequence
      return(index + len - 1);
  };
  return(nPos);
}

// ***************************************************************************
// find end of UTF-8 BOM in media
// aText    - text media
// aIndex   - byte index 0..
// return   - index (nPos if no BOM)
// ***************************************************************************
std::size_t findBOMark(TFAccess &aText, std::size_t aIndex) {
  // size() - 3 would wrap around for texts shorter than 3 bytes
  if ((aText.size() >= 3) && (aIndex <= aText.size() - 3)) {
    if (((unsigned char)aText.get(aIndex) == 0xEF) && ((unsigned char)aText.get(aIndex + 1) == 0xBB) &&  ((unsigned char)aText.get(aIndex + 2) == 0xBF))
      return(aIndex + 2);
  };
  return(nPos);
}

// ***************************************************************************
// get encoding depending on BOM (ENC_DEFAULT if no BOM is present) in media
// aText    - text media
// aIndex   - byte index 0..
// return   - ENC_XX
// ***************************************************************************
std::size_t getBOMEncoding(TFAccess &aText, std::size_t aIndex) {
  // the BOMs are checked directly: findBOMark only knows the UTF-8 BOM, so asking it first
  // never detected UTF-16 or UTF-32
  std::size_t avail = (aIndex < aText.size()) ? aText.size() - aIndex : 0;
  auto byteAt = [&](std::size_t aOffset) { return((unsigned char)aText.get(aIndex + aOffset)); };

  // UTF-32 first: the UTF-32LE BOM FF FE 00 00 starts like the UTF-16LE BOM FF FE
  if (avail >= 4) {
    if ((byteAt(0) == 0x00) && (byteAt(1) == 0x00) && (byteAt(2) == 0xFE) && (byteAt(3) == 0xFF))
      return(ENC_UTF32B);
    if ((byteAt(0) == 0xFF) && (byteAt(1) == 0xFE) && (byteAt(2) == 0x00) && (byteAt(3) == 0x00))
      return(ENC_UTF32L);
  };
  if (avail >= 3) {
    if ((byteAt(0) == 0xEF) && (byteAt(1) == 0xBB) && (byteAt(2) == 0xBF))
      return(ENC_UTF8);
  };
  if (avail >= 2) {
    if ((byteAt(0) == 0xFE) && (byteAt(1) == 0xFF))
      return(ENC_UTF16B);
    if ((byteAt(0) == 0xFF) && (byteAt(1) == 0xFE))
      return(ENC_UTF16L);
  };

  return(ENC_DEFAULT);
}
// ***************************************************************************
// test if codepoint is part of character class
// aCodePoint - codepoint
// aClass     - class
// return     - true if part of class
// ***************************************************************************
isInline bool isClass(char32_t aCodePoint, uint16_t aClass) {
  bool match = false; 
  switch (aClass) {
    case CL_LETTER:
      match = isLetter(aCodePoint); break;
    case CL_NO_LETTER:
      match = !isLetter(aCodePoint); break;
    case CL_ALPHANUM:
      match = isAlphaNum(aCodePoint); break;
    case CL_NO_ALPHANUM:
      match = !isAlphaNum(aCodePoint); break;
    case CL_WHITE:
      match = isWhiteSpace(aCodePoint); break;
    case CL_NO_WHITE:
      match = !isWhiteSpace(aCodePoint); break;
    case CL_SENT_END:
      if  (std::find(config.sentenceEnd.begin(), config.sentenceEnd.end(), toString(aCodePoint)) != config.sentenceEnd.end())
         match = true; 
      break;
    case CL_NO_SENT_END:
      if  (std::find(config.sentenceEnd.begin(), config.sentenceEnd.end(), toString(aCodePoint)) == config.sentenceEnd.end())
         match = true; 
      break;
    case CL_SEPARATOR:
      // white space always separates words, in addition to config.separators
      if  (isWhiteSpace(aCodePoint) || \
           (std::find(config.separators.begin(), config.separators.end(), toString(aCodePoint)) != config.separators.end()))
         match = true;
      break;
    case CL_NO_SEPARATOR:
      if  (!isWhiteSpace(aCodePoint) && \
           (std::find(config.separators.begin(), config.separators.end(), toString(aCodePoint)) == config.separators.end()))
         match = true;
      break;
  };
  return(match);
}

// ***************************************************************************
// get the end position of any well defined block starting at current position
// that is not preceeded or succeeded by other character class  (in media)
// aText    - text media 
// aIndex   - byte index 0..
// aDefine  - CL_LETTER, CL_ALPHANUM, CL_NONWITE...  class to match
// aExclude - character class to exclude before or after block
// return   - index of last byte (nPos if no more found)
// ***************************************************************************
std::size_t findBlock(TFAccess &aText, std::size_t aIndex, uint8_t aDefine, uint8_t aExclude) {
  std::size_t index = aIndex, result = nPos;
  char32_t codePoint = 0;

  // is there a character before start of word
  std::size_t curPos = getPrevCP(aText, index);
  if (curPos != nPos) {
    codePoint = getCP(aText, curPos);
    
    // is previous character same as match character?
    if (isClass(codePoint, aDefine))
      return(nPos);

    // is previous character exclude character?
    if (isClass(codePoint, aExclude))
      return(nPos);
  } 

  while (index < aText.size())  {
    std::size_t len= getCP(aText, index, codePoint);

    // is character same as match character?
    if (isClass(codePoint, aDefine)) {
      if (result == nPos) {
        result = aIndex + len - 1;
      } else {  
        result += len;
      } 
      index += len;
    } else {
      if (index > aIndex) {
        if (index < aText.size())
          if (isClass(codePoint, aExclude))
            return(nPos);

        return(result);
      } else {  
        return(nPos);
      }
    }
  }  

  return(result);
}

// ***************************************************************************
// get end position of next  block starting with aStart and ending with aEnd
// embedded markers are skipped (in media)
// aText         - text media 
// aIndex        - byte index 0..
// aStartMarker  - start marker
// aEndMarker    - end marker (if same as start marker no nesting is allowed
// aInvalidChars - characters not allowed in block
// aMetaChars    - markers embedded in meta chars are ignored 
// return        - index of last byte of end marker
// ***************************************************************************
std::size_t findMarkedBlock(TFAccess &aText, std::size_t aIndex, const std::string &aStartMarker, const std::string &aEndMarker, \
                            const std::vector<std::string> aInvalidChars, const std::vector<std::string> aMetaChars) {
  std::size_t index = aIndex, len = 0;
  char32_t codePoint = 0;
  std::size_t block = 0;
  bool sameMarker = false;
  std::string metaChar = "";

  // is there a character before start of word
  index = aIndex;
  if (aText.substr(index, aStartMarker.size()) != aStartMarker) 
    return(nPos);

  while (index < aText.size())  {
    // invalid character?
    for (auto it:  aInvalidChars) {
      if (aText.substr(index, it.size()) == it) 
        return(nPos);
    }
      
    // check for meta region  
    for (auto it: aMetaChars) {
      if (aText.substr(index, it.size()) == it) { 
        if (metaChar == "") {
          // meta region starts
          metaChar = it;
        } else {
          if (metaChar == it)
            // meta region ends
            metaChar = "";
        }
      }
    }

    if ((aText.substr(index, aStartMarker.size()) == aStartMarker) && (!sameMarker) && (metaChar == "")) {
      // start marker
      // first block?
      ++block;
      index += aStartMarker.size();
      if (aStartMarker == aEndMarker)
        sameMarker = true; 
      continue;
    };

    if ((aText.substr(index, aEndMarker.size()) == aEndMarker) && (metaChar == "")) {
      // end marker
      
      // block open? -> else error
      if (block == 0) 
        return(nPos);
 
      --block;
      if (block == 0) {
        // all blocks closed -> end
        return(index + aEndMarker.size() - 1);
      };  
      
      index += aEndMarker.size();
      continue;
    };
    
    len = getCP(aText, index, codePoint);
    index += len;
  }  

  return(nPos);
}

// ***************************************************************************
// find begin of first of any given strings in media
// aText         - text media 
// aIndex        - byte index 0..
// aStrings      - strings to look for
// return        - index of last byte of end marker
// ***************************************************************************
std::size_t findFirstOf(TFAccess &aText, std::size_t aIndex, const std::vector<std::string> aStrings) {
  std::size_t index = aIndex, len = 0;
  char32_t codePoint = 0;
  
  while (index < aText.size())  {
    // invalid character?
    for (auto it:  aStrings) {
      if (aText.substr(index, it.size()) == it) 
        return(index);
    }
    
    len = getCP(aText, index, codePoint);
    index += len;
  }  

  return(nPos);
}

// ***************************************************************************
// get the end position of whitespace starting at current position in media
// aText    - text media 
// aIndex   - byte index 0..
// return   - index of last byte (nPos if no more found)
// ***************************************************************************
std::size_t findBlank(TFAccess &aText, std::size_t aIndex) {
  return(findBlock(aText, aIndex, CL_WHITE, CL_WHITE)); 
}

// ***************************************************************************
// get the end position of a word starting at current position in media
// aText    - text media 
// aIndex   - byte index 0..
// return   - index of last byte (nPos if no more found)
// ***************************************************************************
std::size_t findWord(TFAccess &aText, std::size_t aIndex) {
  return(findBlock(aText, aIndex, CL_LETTER, CL_NO_SEPARATOR));
}

// ***************************************************************************
// is the code point a word separator? (white space and config.separators)
// ***************************************************************************
bool isSeparator(char32_t aCodePoint) {
  return(isClass(aCodePoint, CL_SEPARATOR));
}

// ***************************************************************************
// split a text into words, separated by white space and config.separators
// aText  - UTF-8 text
// return - words (without separators)
// ***************************************************************************
std::vector<std::string> splitWords(const std::string &aText) {
  std::vector<std::string> result;
  std::string word;
  std::size_t index = 0;
  char32_t codePoint = 0;

  while (index < aText.size()) {
    int len = getCP(aText, index, codePoint);
    if (len <= 0)
      len = 1;
    if (isSeparator(codePoint)) {
      if (word != "")
        result.push_back(word);
      word.clear();
    } else {
      word += aText.substr(index, len);
    }
    index += len;
  }
  if (word != "")
    result.push_back(word);
  return(result);
}

// ***************************************************************************
// number base of a prefix letter: 'x' 16, 'o' 8, 'b' 2, else 0
// ***************************************************************************
static int prefixBase(char32_t aLetter) {
  switch (aLetter | 0x20) {
    case 'x': return(16);
    case 'o': return(8);
    case 'b': return(2);
  }
  return(0);
}

// ***************************************************************************
// is the code point an ASCII digit of the number base 16, 8 or 2?
// ***************************************************************************
static bool isBaseDigit(char32_t aCodePoint, int aBase) {
  if (aBase == 16)
    return(((aCodePoint >= '0') && (aCodePoint <= '9')) || (((aCodePoint | 0x20) >= 'a') && ((aCodePoint | 0x20) <= 'f')));
  if (aBase == 8)
    return((aCodePoint >= '0') && (aCodePoint <= '7'));
  return((aCodePoint == '0') || (aCodePoint == '1'));
}

// ***************************************************************************
// strict thousands grouping: do exactly 3 digits follow at aIndex (then no further digit)?
// aText    - text media 
// aIndex   - byte index of the first digit of the group
// aAttrs   - attributes (digits of the number type)
// ***************************************************************************
static bool isThousandsGroup(TFAccess &aText, std::size_t aIndex, bool aAttrs[_SP_ATTR_END]) {
  std::size_t pos = aIndex;
  for (int i = 0; i < 3; ++i) {
    if ((pos == nPos) || (pos >= aText.size()) || !isDigit(getCP(aText, pos), aAttrs))
      return(false);
    pos = getNextCP(aText, pos);
  }
  return((pos == nPos) || (pos >= aText.size()) || !isDigit(getCP(aText, pos), aAttrs));
}

// ***************************************************************************
// strict thousands grouping: is the group of digits ending before aSepIndex (a thousands
// separator) a valid group: 1 to 3 digits at the start of the number, else exactly 3?
// aText     - text media 
// aSepIndex - byte index of the thousands separator
// aAttrs    - attributes (digits of the number type)
// ***************************************************************************
static bool isGroupBefore(TFAccess &aText, std::size_t aSepIndex, bool aAttrs[_SP_ATTR_END]) {
  const TFConfig &cfg = config;
  int count = 0;
  char32_t first = 0;        // first digit of the group
  std::size_t pos = getPrevCP(aText, aSepIndex);
  while (pos != nPos) {
    char32_t codePoint = getCP(aText, pos);
    if (!isDigit(codePoint, aAttrs))
      break;
    first = codePoint;
    ++count;
    pos = getPrevCP(aText, pos);
  }
  if ((pos != nPos) && (getCP(aText, pos) == cfg.thousandsSep) && (count == 3))
    // group in the middle of a number: the groups before must be valid too
    return(isGroupBefore(aText, pos, aAttrs));
  // the first group: 1 to 3 digits, no leading zero ('0,100' is 0 and 100)
  return((count >= 1) && (count <= 3) && (first != '0'));
}

// ***************************************************************************
// run of digit groups joined by a separator around a digit: '31.12.2026' and '192.168.0.1'
// for '.', '0,100,55' for ','; a separator counts only between two digits
// aText   - text media 
// aPos    - byte index of a digit in the run
// aSep    - separator
// aAttrs  - attributes (digits of the number type)
// aFirst  - byte index of the first digit of the run
// return  - number of separators in the run
// ***************************************************************************
static int separatedRun(TFAccess &aText, std::size_t aPos, char32_t aSep, bool aAttrs[_SP_ATTR_END], std::size_t &aFirst) {
  int seps = 0;
  std::size_t pos = aPos;
  aFirst = aPos;
  // backwards
  while (true) {
    std::size_t prev = getPrevCP(aText, pos);
    if (prev == nPos)
      break;
    char32_t codePoint = getCP(aText, prev);
    if (isDigit(codePoint, aAttrs)) {
      pos = aFirst = prev;
      continue;
    }
    std::size_t before = (codePoint == aSep) ? getPrevCP(aText, prev) : nPos;
    if ((before == nPos) || !isDigit(getCP(aText, before), aAttrs))
      break;
    ++seps;
    pos = aFirst = before;
  }
  // forwards
  pos = aPos;
  while (true) {
    std::size_t next = getNextCP(aText, pos);
    if ((next == nPos) || (next >= aText.size()))
      break;
    char32_t codePoint = getCP(aText, next);
    if (isDigit(codePoint, aAttrs)) {
      pos = next;
      continue;
    }
    std::size_t after = (codePoint == aSep) ? getNextCP(aText, next) : nPos;
    if ((after == nPos) || (after >= aText.size()) || !isDigit(getCP(aText, after), aAttrs))
      break;
    ++seps;
    pos = after;
  }
  return(seps);
}

// ***************************************************************************
// is the run of digit groups starting at aFirst a valid thousands grouping with aSep:
// 1 to 3 digits without a leading zero, then groups of exactly 3 digits ('12.345.678')?
// ***************************************************************************
static bool isGroupedRun(TFAccess &aText, std::size_t aFirst, char32_t aSep, bool aAttrs[_SP_ATTR_END]) {
  int count = 0;
  bool firstGroup = true;
  std::size_t pos = aFirst;
  if (getCP(aText, aFirst) == '0')
    return(false);
  while ((pos != nPos) && (pos < aText.size())) {
    char32_t codePoint = getCP(aText, pos);
    if (isDigit(codePoint, aAttrs)) {
      ++count;
    } else if (codePoint == aSep) {
      std::size_t after = getNextCP(aText, pos);
      if ((after == nPos) || (after >= aText.size()) || !isDigit(getCP(aText, after), aAttrs))
        break;
      if (firstGroup ? ((count < 1) || (count > 3)) : (count != 3))
        return(false);
      firstGroup = false;
      count = 0;
    } else {
      break;
    }
    pos = getNextCP(aText, pos);
  }
  return(!firstGroup && (count == 3));
}

// ***************************************************************************
// get the end position of a number starting at current position in media
// aText    - text media 
// aIndex   - byte index 0..
// aStrict  - if true, number must begin at aIndex, no digits etc. allowed as successor
// aAttr    - attributes ,SP_ATTR_INT, SP_ATTR_REAL, SP_ATTR_EMBEDDED...
//                        SP_ATTR_DEC, SP_ATTR_HEX
// aNoSign  - if true, '+' and '-' are no signs but ordinary characters ('300' in 'hgf-300-GHT')
// return - index (nPos if no more found)
// ***************************************************************************
std::size_t findNumber(TFAccess &aText, std::size_t aIndex, bool aStrict, bool aAttrs[_SP_ATTR_END], bool aNoSign) {
  // thread_local config: fetch once, every access goes through a TLS wrapper
  const TFConfig &cfg = config;
  std::size_t index = aIndex, result;
  char32_t codePoint = 0, nextCodePoint;
  bool decimal = false;
  bool thousands = false;
  bool digit = false;
  bool exponent = false;    // scientific notation: 'e' or 'E' was accepted
  char32_t firstDigit = 0;  // first digit of the number (no leading zero in a thousands grouping)
  int groupDigits = 0;      // digits in the current group (strict thousands grouping)
  bool grouped = false;     // a thousands separator was accepted

  // quick exit: a number can only start with a digit, a sign or the decimal point
  // (the loop below returns nPos for any other first character; checking it first saves
  // the checks before the number, which run for every position of a find())
  if (index >= aText.size())
    return(nPos);
  codePoint = getCP(aText, index);
  if (!isDigit(codePoint, aAttrs) && (codePoint != cfg.posSign) && (codePoint != cfg.negSign) && (codePoint != cfg.decimalPoint))
    return(nPos);
  const char32_t startCP = codePoint;
  std::size_t runFirst;
  codePoint = 0;

  // what character is before start of number?
  std::size_t curPos = getPrevCP(aText, index);

  if (aStrict) {
    if (curPos != nPos) {
      codePoint = getCP(aText, curPos);
      if (isDigit(codePoint, aAttrs))
        // preceeded by digit -> not start of number
        return(nPos);

      // embedded hex/oct/bin: a letter before the number may be a digit itself ('e' in 'value' is no hex number),
      // only the prefixes 0x, 0o and 0b are allowed ('1F' in '0x1F')
      if (aAttrs[SP_ATTR_EMBEDDED] && (aAttrs[SP_ATTR_HEX] || aAttrs[SP_ATTR_OCT] || aAttrs[SP_ATTR_BIN]) && isLetter(codePoint)) {
        char32_t prefix = aAttrs[SP_ATTR_HEX] ? 'x' : (aAttrs[SP_ATTR_OCT] ? 'o' : 'b');
        std::size_t prefixPos = getPrevCP(aText, curPos);
        if (((codePoint | 0x20) != prefix) || (prefixPos == nPos) || (getCP(aText, prefixPos) != '0'))
          return(nPos);
      }

      if (isLetter(codePoint) || (codePoint == cfg.decimalPoint)) {
        // preceeded by letter or decimal point, cannot be a number unless we are looking for embedded digits
        // or the decimal point ends a sentence
        bool allowed = aAttrs[SP_ATTR_EMBEDDED] || (findEOS(aText, curPos) != nPos);
        if (!allowed && (codePoint == cfg.decimalPoint)) {
          if (!aNoSign && ((startCP == cfg.posSign) || (startCP == cfg.negSign)))
            // a sign after a decimal point starts a new number ('-900' in '3.6.-900')
            allowed = true;
          else if ((cfg.decimalPoint != '.') && isDigit(startCP, aAttrs) &&
                   (separatedRun(aText, index, cfg.decimalPoint, aAttrs, runFirst) >= 2))
            // a list with the decimal comma: '100' in '0,100,55' (decimalPoint ',')
            allowed = true;
        }
        if (!allowed)
          return(nPos);
      }    
      // a group after a thousands separator belongs to the number before it ('567' in '1,234,567'),
      // an embedded number may be any group of digits
      // (not in a list: '675' in '20,40,675,0' is a number of its own)
      if (!aAttrs[SP_ATTR_EMBEDDED] && (codePoint == cfg.thousandsSep) && isThousandsGroup(aText, index, aAttrs) &&
          isGroupBefore(aText, curPos, aAttrs) &&
          !((separatedRun(aText, index, cfg.thousandsSep, aAttrs, runFirst) >= 2) && !isGroupedRun(aText, runFirst, cfg.thousandsSep, aAttrs)))
        return(nPos);
      if (!aNoSign && ((codePoint == cfg.posSign) || (codePoint == cfg.negSign))) {
        // a sign belongs to the number ('-5' is -5, not 5) unless a digit is before it ('3-5'),
        // also at the start of the text; embedded numbers may ignore the sign (aNoSign)
        curPos = getPrevCP(aText, curPos);
        if (curPos == nPos)
          return(nPos);
        codePoint = getCP(aText, curPos);
        if (!isDigit(codePoint, aAttrs))
          return(nPos);
      }
    } 
  };
  
  // result is one character back
  result = curPos;

  // prefixes 0x (hex), 0o (oct) and 0b (bin), after an optional sign:
  // - hex, oct and bin numbers may start with their own prefix ('0x1F' is 31)
  // - '0x1F', '0o17' and '0b101' are no decimal numbers (not 0)
  // embedded numbers are digits anywhere and ignore prefixes ('1F' in '0x1F' for embedded hex)
  if (!aAttrs[SP_ATTR_EMBEDDED]) {
    std::size_t zeroPos = index;
    char32_t first = getCP(aText, zeroPos);
    if (!aNoSign && ((first == cfg.posSign) || (first == cfg.negSign))) {
      zeroPos = getNextCP(aText, zeroPos);
      first = getCP(aText, zeroPos);
    }
    std::size_t prefixPos = (first == '0') ? getNextCP(aText, zeroPos) : nPos;
    char32_t letter = (prefixPos != nPos) ? getCP(aText, prefixPos) : nPos;
    int base = (letter != nPos) ? prefixBase(letter) : 0;
    std::size_t digitPos = (base != 0) ? getNextCP(aText, prefixPos) : nPos;
    char32_t digitCP = (digitPos != nPos) ? getCP(aText, digitPos) : nPos;
    if ((base != 0) && (digitCP != nPos) && isBaseDigit(digitCP, base)) {
      int attrBase = aAttrs[SP_ATTR_HEX] ? 16 : (aAttrs[SP_ATTR_OCT] ? 8 : (aAttrs[SP_ATTR_BIN] ? 2 : 10));
      if (attrBase == base) {
        // own prefix: the number starts with its first digit
        if (zeroPos != index)
          // no sign before a prefixed number
          return(nPos);
        result = prefixPos;
        index = digitPos;
      } else if ((attrBase == 10) || !((attrBase == 16) && (base == 2))) {
        // a number with another base ('0b1' in hex is the hex number B1)
        return(nPos);
      }
    }
  }

  // digit groups joined by '.' more than once ('1.2.3', '192.168.0.1', '31.12.2026') are versions,
  // IP addresses or dates, no numbers, unless they are a valid thousands grouping ('12.345.678' with
  // thousandsSep '.'); embedded numbers are digits anywhere
  if (!aAttrs[SP_ATTR_EMBEDDED]) {
    std::size_t digitPos = index;
    char32_t digitCP = getCP(aText, digitPos);
    if (!aNoSign && ((digitCP == cfg.posSign) || (digitCP == cfg.negSign)))
      digitCP = getCP(aText, digitPos = getNextCP(aText, digitPos));
    if ((digitCP == cfg.decimalPoint) && (digitCP != nPos))
      digitCP = getCP(aText, digitPos = getNextCP(aText, digitPos));
    if ((digitCP != nPos) && isDigit(digitCP, aAttrs) && (separatedRun(aText, digitPos, '.', aAttrs, runFirst) >= 2) &&
        !((cfg.thousandsSep == '.') && isGroupedRun(aText, runFirst, '.', aAttrs)))
      return(nPos);
  }

  while (index < aText.size())  {
    bool advance = false;
    std::size_t len = getCP(aText, index, codePoint);

    if (isDigit(codePoint, aAttrs)) {
      // digit -> advance
      if (!digit)
        firstDigit = codePoint;
      digit = true;
      thousands = false;
      advance = true;      
      ++groupDigits;
    } else if ((codePoint == cfg.posSign) || (codePoint == cfg.negSign)) {
      // +/- -> advance unless number has begun
      if (index != aIndex) 
        break;
      // sign ignored -> a number cannot start with it
      if (aNoSign)
        return(nPos);
      thousands = false;
      advance = true;      
    } else if (codePoint == cfg.decimalPoint) {
      // a list with the decimal comma ('0,100,55' with decimalPoint ','): each part is a number
      if (!aAttrs[SP_ATTR_EMBEDDED] && digit && (cfg.decimalPoint != '.')) {
        std::size_t after = getNextCP(aText, index);
        if ((after != nPos) && (after < aText.size()) && isDigit(getCP(aText, after), aAttrs) &&
            (separatedRun(aText, after, cfg.decimalPoint, aAttrs, runFirst) >= 2))
          break;
      }
      // decimal point, break if second occurence or integer is expected 
      if (aAttrs[SP_ATTR_INT]) {
        // see if number is a real -> break
        if (index == aIndex) {
          return(nPos);
        } else {  
          curPos = getNextCP(aText, index);
          nextCodePoint = getCP(aText, curPos);
          if (nextCodePoint == nPos)
            // decimal point as last character -> number is valid
            break;
          if (isDigit(nextCodePoint, aAttrs))
            // digit after decimal point, not a sentence end -> break
            return(nPos);
          else
           break;  
        } 
      } else if (aAttrs[SP_ATTR_EMBEDDED]) {
        // embedded number (digits only), break
        if (index == aIndex)
          return(nPos);
        else   
          break;
        }  
      curPos = getNextCP(aText, index);
      nextCodePoint = getCP(aText, curPos);
      bool digitNext = (nextCodePoint != nPos) && isDigit(nextCodePoint, aAttrs);
      if (exponent)
        break;
      if (decimal) {
        // second decimal point '.' with a digit after it: a version or an IP address ('1.2.3', '192.168.0.1')
        // is no number; without a digit it ends the sentence
        if (digitNext && (codePoint == '.'))
          return(nPos);
        break;
      }
      // a decimal point without a digit after it ends the sentence, it is not part of the number ('5.')
      if (!digitNext)
        break;
      decimal = true;  
      thousands = false;
      advance = true;      
    } else if (codePoint == cfg.thousandsSep) {
      // thousands separator
      if (aAttrs[SP_ATTR_EMBEDDED]) {
        // embedded number (digits only), break
        if (index == aIndex)
          return(nPos);
        else   
          break;
      }  

      if (thousands)
        return(nPos);
      if (index == aIndex) 
        return(nPos);

      // digit groups joined by the separator more than once are one number only if the whole run is a
      // valid thousands grouping ('1,234,567', '10,200,300'), else a list: '20,40,675,0' is 20, 40, 675, 0
      {
        std::size_t after = getNextCP(aText, index);
        if ((after != nPos) && (after < aText.size()) && isDigit(getCP(aText, after), aAttrs) &&
            (separatedRun(aText, after, cfg.thousandsSep, aAttrs, runFirst) >= 2) &&
            !isGroupedRun(aText, runFirst, cfg.thousandsSep, aAttrs))
          break;
      }

      // strict grouping: 1 to 3 digits before the first separator, exactly 3 between separators,
      // exactly 3 digits after it, none after the decimal point; otherwise the number ends here
      // ('1,5' is 1 and 5, '150,5' is 150 and 5, '1,234,567' is one number)
      if (decimal || exponent || (grouped ? (groupDigits != 3) : ((groupDigits < 1) || (groupDigits > 3) || (firstDigit == '0'))))
        break;
      curPos = getNextCP(aText, index);
      if ((curPos == nPos) || !isThousandsGroup(aText, curPos, aAttrs))
        break;

      thousands = true;
      grouped = true;
      groupDigits = 0;
      advance = true;  
    } else if (((codePoint == 'e') || (codePoint == 'E')) && digit && !exponent && !aAttrs[SP_ATTR_EMBEDDED] &&
               !aAttrs[SP_ATTR_HEX] && !aAttrs[SP_ATTR_OCT] && !aAttrs[SP_ATTR_BIN]) {
      // scientific notation '1e5', '2.5E-3': a digit must follow, with or without a sign,
      // else the 'e' is a letter after the number ('5em')
      curPos = getNextCP(aText, index);
      nextCodePoint = getCP(aText, curPos);
      if ((nextCodePoint == cfg.posSign) || (nextCodePoint == cfg.negSign)) {
        curPos = getNextCP(aText, curPos);
        nextCodePoint = getCP(aText, curPos);
      }
      if ((nextCodePoint == nPos) || !isDigit(nextCodePoint, aAttrs))
        break;
      if (aAttrs[SP_ATTR_INT])
        // '1e5' is not the integer 1
        return(nPos);
      exponent = true;
      thousands = false;
      // continue with the first digit of the exponent
      result = getPrevCP(aText, curPos);
      index = curPos;
    } else {
      // no digit or other character used in numbers
      if (index == aIndex)
        return(nPos);
      // a letter after the number:
      // - plain numbers may be followed by letters ('123test', '45kg')
      // - embedded decimal numbers are found anywhere ('ID45ctx', 'a145b')
      // - embedded hex/oct/bin numbers not: letters can be digits there, 'b' in 'but' is no number
      if (aAttrs[SP_ATTR_EMBEDDED] && isLetter(codePoint) && \
          (aAttrs[SP_ATTR_HEX] || aAttrs[SP_ATTR_OCT] || aAttrs[SP_ATTR_BIN]))
        return(nPos);

      break;
    }
    if (advance) {
      result = index + len - 1; 
      index += len;
    }
  }  

  // no digit found?
  if (!digit) 
    return(nPos);

  return(result);
}

// ***************************************************************************
// get the starting starting position of a number, before aIndex in media
// current position is anywhere in it
// aText    - text media 
// aIndex   - byte index 0.. before which number must lie
// aAttr    - attributes ,SP_ATTR_INT, SP_ATTR_REAL, SP_ATTR_EMBEDDED...
//                        SP_ATTR_DEC, SP_ATTR_HEX, SP_ATTR_OCT, SP_ATTR_BIN, SP_ATTR_DATE 
// return - start of number or nPos
// ***************************************************************************
std::size_t findNumberBegin(TFAccess &aText, std::size_t aIndex, bool aAttrs[_SP_ATTR_END]) {
  std::size_t start = aIndex - 1, end, lastEnd, lastStart = nPos;
  bool found = false;

  while (start != nPos) {
    if ((end = findNumber(aText, start, false, aAttrs)) != nPos) {
      lastEnd = end;
      lastStart = start;
      start = getPrevCP(aText, start);
      found = true;
    } else {
      start = lastStart;
      break;
    }
  } 
 
  if ((start == aIndex) || (lastEnd >= aIndex) || !found) {
    return(nPos);
  } else {
    if (start == nPos)
      start = 0;
      
    return(start);
  }  

  return(nPos);
}

// ***************************************************************************
// find a string in another string, case sensitive in media
// aText    - text media 
// aSearch  - string to search for
// aStart   - start position
// return   - nPos if not found, else index
// ***************************************************************************
std::size_t findStr(TFAccess &aText, const std::string &aSearch, std::size_t aStart) {
  return(aText.find(aSearch, aStart));
}

// ***************************************************************************
// compare text at a position case insensitive with a string in upper case,
// code point by code point: the upper case form may have another byte length
// (U+00DF 'ß' 2 bytes -> U+1E9E 3 bytes)
// aText   - text (string or media)
// aPos    - position in text
// aUpper  - string in upper case (upperText)
// return  - number of text bytes matched, nPos if no match
// ***************************************************************************
template <typename T> static std::size_t matchUpperAtT(T &aText, std::size_t aPos, const std::string &aUpper) {
  std::size_t posText = aPos, posUpper = 0;
  char32_t cpText = 0, cpUpper = 0;

  while (posUpper < aUpper.size()) {
    if (posText >= aText.size())
      return(nPos);
    int lenUpper = getCP(aUpper, posUpper, cpUpper);
    int lenText = getCP(aText, posText, cpText);
    if ((lenUpper <= 0) || (lenText <= 0))
      return(nPos);
    if ((cpText != cpUpper) && (static_cast<char32_t>(Poco::Unicode::toUpper(cpText)) != cpUpper))
      return(nPos);
    posUpper += lenUpper;
    posText += lenText;
  }
  return(posText - aPos);
}

std::size_t matchUpperAt(const std::string &aText, std::size_t aPos, const std::string &aUpper) {
  return(matchUpperAtT(aText, aPos, aUpper));
}

std::size_t matchUpperAt(TFAccess &aText, std::size_t aPos, const std::string &aUpper) {
  return(matchUpperAtT(aText, aPos, aUpper));
}

// ***************************************************************************
// find a string in another string, case insensitive
// aString  - string to look at
// aSearch  - string to search for
// aStart   - start position
// return   - nPos if not found, else index
// ***************************************************************************
std::size_t findStrCase(const std::string &aString, const std::string &aSearch, std::size_t aStart) {
  std::string upperSearch = upperText(aSearch);

  if (upperSearch.empty() || (aStart >= aString.size()))
    return (nPos);

  wchar_t c1 =  Poco::Unicode::toUpper(getCP(aSearch, 0)); 

  // the text may be shorter in bytes than the upper case search string (U+00DF -> U+1E9E)
  for(std::size_t index = aStart; index < aString.size(); ++index) {
    if (c1 <= 127) {
      if (c1 != std::toupper(getCP(aString, index)))
        continue;     
    } else if (c1 != Poco::Unicode::toUpper(getCP(aString, index))) {
      continue;     
    };
    
    if (matchUpperAt(aString, index, upperSearch) != nPos) 
      return(index);  
  }

  return (nPos);
}

// ***************************************************************************
// find a string in another string, case insensitive in media
// aText    - text media 
// aSearch  - string to search for
// aStart   - start position
// return   - nPos if not found, else index
// ***************************************************************************
std::size_t findStrCase(TFAccess &aText, const std::string &aSearch, std::size_t aStart) {
  // special case string
  if (aText.accessType == M_STRING)  
    return(findStrCase(*aText.mString, aSearch, aStart));

  if (aText.accessType == M_FILE) 
   return(nPos); 

  // special case file
  std::string upperSearch = upperText(aSearch);

  if (upperSearch.empty() || (aStart >= aText.size()))
    return (nPos);

  wchar_t c1 =  Poco::Unicode::toUpper(getCP(aSearch, 0)); 

  for(std::size_t index = aStart; index < aText.size(); ++index) {
    if (c1 <= 127) {
      if (c1 != std::toupper(getCP(aText, index)))
        continue;     
    } else if (c1 != Poco::Unicode::toUpper(getCP(aText, index))) {
      continue;     
    };
    
    if (matchUpperAt(aText, index, upperSearch) != nPos) 
      return(index);  
  }

  return (nPos);

}

// ***************************************************************************
// read string from file
// aFile  - path to file  
// aStr   - string to fill
// return - true is succesful
// **************************************************************************
bool readFromFile(const std::string &aFile, std::string &aStr) {
  std::ifstream file(aFile, std::ios_base::binary); 
  aStr = "";
  if(file) {
    std::ostringstream ss;
    ss << file.rdbuf();
    aStr = ss.str();
    return(true);
  };
  return(false);
}   

// ***************************************************************************
// write string to file
// aFile  - path to file  
// aStr   - string to write
// return - true is succesfull
// **************************************************************************
bool writeToFile(const std::string &aFile, const std::string &aStr) {
  std::ofstream file(aFile, std::ios_base::binary);
  if(file) {
    file << aStr;
    return(true);
  };
  return(false);
}   

// ***************************************************************************
// tokenize a line
// aList      - list of tokens 
// aSeparator - separator, white space and control characters at 
//              begining/end are eliminated
// aTokens    . tokens
// **************************************************************************
void tokenize(const std::string &aList, const std::string &aSeperator, std::vector<std::string> &aTokens) {
  using Poco::StringTokenizer;
  aTokens.clear();
  StringTokenizer t1(aList, aSeperator);
  for (auto it : t1) {
    aTokens.push_back(Poco::trim(it));
  }
}  
}
