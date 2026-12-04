#pragma once
#include <cstdint>
#include <stdexcept>
#include <limits>
namespace disk {
// Диапазон в байтах, без переполнения и выхода за границы устройства.
inline bool validRange(uint64_t capacity,uint64_t offset,uint64_t length,uint64_t alignment){return alignment && length && offset%alignment==0 && length%alignment==0 && offset<=capacity && length<=capacity-offset;}
}
