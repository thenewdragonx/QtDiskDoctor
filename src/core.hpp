#pragma once
#include <cstdint>
#include <random>
#include <stdexcept>
namespace disk {
// Адресация только целых блоков, без выхода за границы файла.
class Address {
 std::uint64_t count, next=0; std::mt19937_64 rng;
public:
 Address(std::uint64_t bytes, std::uint64_t block, std::uint64_t seed=42): count(block?bytes/block:0),rng(seed) {if(!count) throw std::invalid_argument("empty range");}
 std::uint64_t take(bool random) {if(random) return std::uniform_int_distribution<std::uint64_t>(0,count-1)(rng); auto n=next; if(++next==count) next=0; return n;}
};
}
