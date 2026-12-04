#include "../src/native.hpp"
int main(){using disk::validRange; if(!validRange(8192,4096,4096,512))return 1;if(validRange(8192,4096,8192,512))return 2;if(validRange(UINT64_MAX,UINT64_MAX-511,1024,512))return 3;if(validRange(8192,1,512,512)||validRange(8192,0,512,0)||validRange(8192,0,0,512))return 4;return 0;}
