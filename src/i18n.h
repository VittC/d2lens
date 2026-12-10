// Serial localization is selected at build time. HTTP data always uses canonical
// English text; each browser selects its own display language independently.
#pragma once
#include <string>
#include <cstring>
#include <cctype>
#ifndef TD5_LOG_LANGUAGE
#define TD5_LOG_LANGUAGE 0
#endif
#if TD5_LOG_LANGUAGE < 0 || TD5_LOG_LANGUAGE > 4
#error "TD5_LOG_LANGUAGE must be 0 (en), 1 (it), 2 (fr), 3 (de), or 4 (es)"
#endif
#include "i18n_data.h"
namespace i18n {
#if TD5_LOG_LANGUAGE > 0
inline bool word(unsigned char c) { return std::isalnum(c) || c == '_' || c >= 128; }
inline size_t specEnd(const std::string& pattern, size_t start) {
  for(size_t p=start+1; p<pattern.size(); ++p)
    if(std::strchr("diuoxXfFeEgGcs", pattern[p])) return p+1;
  return start;
}
// Match the small printf subset used by diagnostics, preserving numeric spelling.
inline bool match(const std::string& pattern, const std::string& text,
                  std::string (&args)[8], size_t& count) {
  size_t p=0, t=0; count=0;
  while(p<pattern.size()) {
    if(pattern[p]!='%') {
      if(t>=text.size() || pattern[p++]!=text[t++]) return false;
      continue;
    }
    const size_t end=specEnd(pattern,p);
    if(end==p || count==8) return false;
    const char kind=pattern[end-1];
    size_t stop=t;
    if(kind=='s') {
      const size_t next=pattern.find('%',end);
      const std::string delimiter=pattern.substr(end,next==std::string::npos?next:next-end);
      stop=delimiter.empty()?text.size():text.find(delimiter,t);
      if(stop==std::string::npos) return false;
    } else if(kind=='c') {
      stop=t+1; if(stop>text.size()) return false;
    } else {
      const bool hex=kind=='x'||kind=='X';
      while(stop<text.size() && (hex?std::isxdigit(static_cast<unsigned char>(text[stop])):
            (std::isdigit(static_cast<unsigned char>(text[stop]))||text[stop]=='-'||text[stop]=='+'))) ++stop;
    }
    if(stop==t) return false;
    args[count++]=text.substr(t,stop-t);t=stop;p=end;
  }
  return t==text.size();
}
#endif
inline std::string translate(const std::string& text, unsigned depth=0) {
#if TD5_LOG_LANGUAGE == 0
  (void)depth;
  return text;
#else
  if(text.empty() || depth>4) return text;
  for(const auto& entry:ENTRIES) if(text==entry.key) return entry.value;
  // Preserve the timestamp prefix added by the K-line logger.
  const size_t space=text.find(' ');
  if(space!=std::string::npos && text.substr(0,space).find_first_not_of("0123456789.")==std::string::npos)
    return text.substr(0,space+1)+translate(text.substr(space+1),depth+1);
  for(const auto& entry:ENTRIES) {
    if(!std::strchr(entry.key,'%')) continue;
    std::string args[8];size_t count=0;
    if(!match(entry.key,text,args,count)) continue;
    const std::string target=entry.value;std::string out;size_t index=0;
    for(size_t p=0;p<target.size();) {
      if(target[p]!='%') {out+=target[p++];continue;}
      const size_t end=specEnd(target,p);
      if(end==p || index>=count) return text;
      out+=target[end-1]=='s'?translate(args[index++],depth+1):args[index++];p=end;
    }
    return out;
  }
  // Some messages concatenate fixed clauses. Translate each original clause once.
  std::string out;
  for(size_t p=0;p<text.size();) {
    bool found=false;
    for(const auto& entry:ENTRIES) {
      if(std::strchr(entry.key,'%')) continue;
      const size_t n=std::strlen(entry.key);
      if(!n || text.compare(p,n,entry.key)!=0) continue;
      if(p && word(entry.key[0]) && word(text[p-1])) continue;
      if(p+n<text.size() && word(entry.key[n-1]) && word(text[p+n])) continue;
      out+=entry.value;p+=n;found=true;break;
    }
    if(!found) out+=text[p++];
  }
  return out;
#endif
}
} // namespace i18n
