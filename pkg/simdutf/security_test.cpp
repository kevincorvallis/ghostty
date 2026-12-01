#include <simdutf.h>
#include <vector>
#include <string>
#include <cassert>
#include <iostream>
int main() {
 int implementations=0,cases=0,validation_cases=0;
 for(const auto *impl:simdutf::get_available_implementations()) {
  if(!impl->supported_by_runtime_system()) {
   std::cout<<impl->name()<<" skipped: runtime CPU support is absent\n";
   continue;
  }
  implementations++;
  if(impl->name()=="icelake") {
   auto empty=impl->validate_utf32_with_errors(nullptr,0);
   assert(empty.error==simdutf::error_code::SUCCESS && empty.count==0);
   validation_cases++;
  }
  for(size_t n=0;n<=257;n++) {
   std::string input(n,'a');for(size_t i=0;i<n;i++)input[i]=char(32+i%95);
   std::vector<char16_t> utf16(n+2,char16_t(0xfeed));
   std::vector<char32_t> utf32(n+2,char32_t(0xfeedface));
   assert(impl->convert_utf8_to_utf16le(input.data(),n,utf16.data()+1)==n);
   assert(impl->convert_utf8_to_utf32(input.data(),n,utf32.data()+1)==n);
   for(size_t i=0;i<n;i++){assert(utf16[i+1]==(unsigned char)input[i]);assert(utf32[i+1]==(unsigned char)input[i]);}
   assert(utf16[0]==0xfeed && utf16[n+1]==0xfeed);
   assert(utf32[0]==0xfeedface && utf32[n+1]==0xfeedface);cases++;
   std::vector<char32_t> valid(n+1,U'A');
   assert(impl->validate_utf32(valid.data(),n));
   auto result=impl->validate_utf32_with_errors(valid.data(),n);
   assert(result.error==simdutf::error_code::SUCCESS && result.count==n);
   validation_cases++;
   if(n)for(size_t position:{size_t(0),n/2,n-1}) {
    valid[position]=char32_t(0x110000);
    result=impl->validate_utf32_with_errors(valid.data(),n);
    assert(result.error==simdutf::error_code::TOO_LARGE && result.count==position);
    valid[position]=char32_t(0xd800);
    result=impl->validate_utf32_with_errors(valid.data(),n);
    assert(result.error==simdutf::error_code::SURROGATE && result.count==position);
    valid[position]=U'A';
    validation_cases+=2;
   }
  }
  std::cout<<impl->name()<<" capacity and UTF-32 validation checks passed\n";
 }
 assert(implementations>0);
 std::cout<<"implementations="<<implementations<<" cases="<<cases
          <<" validation_cases="<<validation_cases<<"\n";
}
