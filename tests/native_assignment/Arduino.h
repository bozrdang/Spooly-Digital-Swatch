// Minimal Arduino String shim for the host-side LVGL interaction test only.
#pragma once
#include <string>
#include <algorithm>
#include <cstring>
#include <cctype>
#include <cstdlib>
#include <cstdint>
class String {
  std::string v;
 public:
  String()=default;
  String(const char* s):v(s?s:""){}
  String(const std::string& s):v(s){}
  String(int n):v(std::to_string(n)){}
  unsigned length()const{return v.size();}
  const char* c_str()const{return v.c_str();}
  char charAt(unsigned i)const{return i<v.size()?v[i]:0;}
  char operator[](unsigned i)const{return charAt(i);}
  bool startsWith(const char* s)const{return v.rfind(s,0)==0;}
  void remove(unsigned p,unsigned n){v.erase(p,n);}
  String substring(unsigned p,unsigned e)const{return v.substr(p,e-p);}
  String substring(unsigned p)const{return v.substr(p);}
  void trim(){auto a=v.find_first_not_of(" \t\r\n"); if(a==std::string::npos)v.clear();else v=v.substr(a,v.find_last_not_of(" \t\r\n")-a+1);}
  void toLowerCase(){for(char& c:v)c=std::tolower(static_cast<unsigned char>(c));}
  int indexOf(const String& s)const{auto i=v.find(s.v);return i==std::string::npos?-1:static_cast<int>(i);}
  friend bool operator==(const String&a,const String&b){return a.v==b.v;}
  friend bool operator!=(const String&a,const String&b){return !(a==b);}
  friend String operator+(const String&a,const String&b){return a.v+b.v;}
  String& operator+=(const String& s){v+=s.v;return *this;}
};
