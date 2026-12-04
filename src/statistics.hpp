#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
namespace disk {
// Ограниченная память: логарифмические интервалы задержек в микросекундах.
class Latency {
 std::array<std::uint64_t,64> bins{}; std::uint64_t count=0;
public:
 void add(std::uint64_t us){unsigned i=0;while(us>1&&i<63){us>>=1;++i;}++bins[i];++count;}
 std::uint64_t percentile(double p) const {if(!count)return 0; auto rank=std::max(1.0L,std::ceil(static_cast<long double>(count)*std::clamp(p,0.,100.)/100));std::uint64_t n=0;for(unsigned i=0;i<64;++i){n+=bins[i];if(n>=rank)return std::uint64_t{1}<<i;}return 0;}
};
// Номер ячейки карты относительно выбранного диапазона, без целочисленного переполнения.
inline int mapCell(std::uint64_t offset,std::uint64_t length){if(!length||offset>=length)return 479;return std::clamp(int(static_cast<long double>(offset)/length*480),0,479);}
}
