#include "../src/statistics.hpp"
#include <limits>
int main(){disk::Latency l;if(l.percentile(99)!=0)return 1;for(int i=0;i<100;++i)l.add(i<95?8:128);if(l.percentile(50)!=8||l.percentile(95)!=8||l.percentile(99)!=128)return 2;if(disk::mapCell(0,1000)!=0||disk::mapCell(500,1000)!=240||disk::mapCell(UINT64_MAX-1,UINT64_MAX)!=479)return 3;return 0;}
