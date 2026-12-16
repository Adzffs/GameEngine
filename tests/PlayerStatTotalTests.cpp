#include "Stats/PlayerStatTotal.h"
#include <array>
#include <cstdlib>
#include <iostream>
int main() {
    constexpr long long hi = std::numeric_limits<int>::max();
    constexpr long long lo = std::numeric_limits<int>::min();
    constexpr std::array<long long,9> equipment{8*lo,2*lo,lo,-1,0,1,hi,2*hi,8*hi};
    constexpr std::array<long long,9> effects{3*lo,2*lo,lo,-1,0,1,hi,2*hi,3*hi};
    constexpr std::array<int,4> bases{0,1,99,100};
    int cases = 0;
    for (int s = 0; s < 4; ++s) for (auto base : bases) for (auto eq : equipment) for (auto fx : effects) {
        const auto sum = base + eq + fx;
        const long long floor = s == 3 ? 1 : 0;
        const auto expected = sum < floor ? floor : sum > hi ? hi : sum;
        if (CalculatePlayerStatTotal(static_cast<StatType>(s),base,eq,fx) != expected) return EXIT_FAILURE;
        ++cases;
    }
    if (CalculatePlayerStatTotal(StatType::COUNT,100,hi,hi) != 0 || CalculatePlayerStatTotal(static_cast<StatType>(-1),1,hi,hi) != 0) return EXIT_FAILURE;
    std::cout << cases << " valid boundary cases and 2 invalid stat checks passed\n";
}
