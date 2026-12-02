#include "../src/core.hpp"
#include <version>
#include <iostream>
int main(){ // Проверяем циклическую адресацию, случайные адреса и 64-битный диапазон.
 disk::Address a(16384,4096);for(int i=0;i<100;++i)if(a.take(false)!=unsigned(i%4))return 1;
 disk::Address b(1ULL<<45,512),c(1ULL<<45,512);for(int i=0;i<100000;++i){auto n=b.take(true);if(n>=(1ULL<<36)||n!=c.take(true))return 2;}
 try{disk::Address bad(1,0);return 3;}catch(const std::invalid_argument&){}try{disk::Address bad(1,2);return 4;}catch(const std::invalid_argument&){} disk::Address single(513,512);for(int i=0;i<1000;++i)if(single.take(i%2)!=0)return 5; disk::Address huge(UINT64_MAX,1);for(int i=0;i<1000;++i)if(huge.take(false)!=unsigned(i))return 6;std::cout<<"OK\n";
}
