#include <simdutf.h>
#include <vector>
#include <string>
#include <cassert>
#include <iostream>
int main() {
 int implementations=0,cases=0;
 for(const auto *impl:simdutf::get_available_implementations()) {
  if(!impl->supported_by_runtime_system())continue;
  implementations++;
  for(size_t n=0;n<=257;n++) {
   std::string input(n,'a');for(size_t i=0;i<n;i++)input[i]=char(32+i%95);
   std::vector<char16_t> utf16(n+2,char16_t(0xfeed));
   std::vector<char32_t> utf32(n+2,char32_t(0xfeedface));
   assert(impl->convert_utf8_to_utf16le(input.data(),n,utf16.data()+1)==n);
   assert(impl->convert_utf8_to_utf32(input.data(),n,utf32.data()+1)==n);
   for(size_t i=0;i<n;i++){assert(utf16[i+1]==(unsigned char)input[i]);assert(utf32[i+1]==(unsigned char)input[i]);}
   assert(utf16[0]==0xfeed && utf16[n+1]==0xfeed);
   assert(utf32[0]==0xfeedface && utf32[n+1]==0xfeedface);cases++;
  }
  std::cout<<impl->name()<<" capacity checks passed\n";
 }
 assert(implementations>0);
 std::cout<<"implementations="<<implementations<<" cases="<<cases<<"\n";
}
