#pragma once
#include <algorithm>
#include <random>
#include <cstdint>

// 不同标准库的 shuffle 和 uniform_int_distribution 不保证同种子同结果。单人存档沿用原算法。
class DuoRandom {
    inline static thread_local bool active = false;
    bool previous = active;
public:
    DuoRandom() { active = true; }
    ~DuoRandom() { active = previous; }

    template<class T>
    static T pick(std::mt19937& rng, T low, T high) {
        if (!active) return std::uniform_int_distribution<T>(low, high)(rng);
        const auto count = static_cast<std::uint32_t>(high - low + 1);
        const auto skip = (0u - count) % count;
        auto value = rng();
        while (value < skip) value = rng();
        return low + static_cast<T>(value % count);
    }

    static void shuffle(auto& items, std::mt19937& rng) {
        if (!active) return std::shuffle(items.begin(), items.end(), rng);
        for (auto n = items.size(); n > 1; --n)
            std::swap(items[n - 1], items[pick<std::size_t>(rng, 0, n - 1)]);
    }
};
