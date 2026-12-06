#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_get_random_seed.hpp>

#include <algorithm>
#include <cstdint>
#include <numeric>
#include <optional>
#include <random>
#include <vector>

import core.sparse_set;
using core::SparseSet;

namespace {
struct Component {
    std::uint32_t x, y, z;
    bool operator==(const Component &) const = default;
};

constexpr Component make(std::uint32_t id) { return {id, id * 2, id * 3}; }
} // namespace

TEST_CASE("SparseSet basic operations", "[containers][sparse_set]") {
    constexpr std::uint32_t N = 10'000;
    std::mt19937 rng(Catch::getSeed());

    std::vector<std::uint32_t> ids(N);
    std::iota(ids.begin(), ids.end(), 0u);
    std::ranges::shuffle(ids, rng);

    SparseSet<Component> set;
    for (auto id : ids) {
        set.emplace(id, make(id));
    }
    REQUIRE(set.size() == N);

    SECTION("all inserted values are reachable") {
        for (std::uint32_t id = 0; id < N; ++id) {
            REQUIRE(set.has(id));
            REQUIRE(set.get(id) == make(id));
        }
    }

    SECTION("ids outside the set are not found") {
        REQUIRE_FALSE(set.has(N));
        REQUIRE_FALSE(set.has(N * 10));
        REQUIRE(set.try_get(N) == nullptr);
    }

    SECTION("removing half keeps the other half intact") {
        std::ranges::shuffle(ids, rng);
        constexpr auto half = N / 2;
        for (std::uint32_t i = 0; i < half; ++i) {
            set.remove(ids[i]);
        }

        REQUIRE(set.size() == N - half);
        for (std::uint32_t i = 0; i < half; ++i) {
            REQUIRE_FALSE(set.has(ids[i]));
            REQUIRE(set.try_get(ids[i]) == nullptr);
        }
        for (std::uint32_t i = half; i < N; ++i) {
            REQUIRE(set.get(ids[i]) == make(ids[i]));
        }
    }

    SECTION("removed id can be added again") {
        set.remove(42);
        set.emplace(42, Component{7, 7, 7});
        REQUIRE(set.get(42) == Component{7, 7, 7});
        REQUIRE(set.size() == N);
    }

    SECTION("dense arrays stay in sync") {
        auto entities = set.dense();
        auto values   = set.data();
        REQUIRE(entities.size() == values.size());
        for (std::size_t i = 0; i < entities.size(); ++i) {
            REQUIRE(values[i] == make(entities[i]));
        }
    }
}

TEST_CASE("SparseSet matches reference model under random ops", "[containers][sparse_set]") {
    constexpr std::uint32_t MaxId = 1'000;
    constexpr int Steps = 100'000;

    std::mt19937 rng(Catch::getSeed());
    std::uniform_int_distribution<std::uint32_t> pick(0, MaxId - 1);

    SparseSet<std::uint32_t> set;
    std::vector<std::optional<std::uint32_t>> model(MaxId);

    for (int step = 0; step < Steps; ++step) {
        const auto id = pick(rng);
        if (model[id]) {
            set.remove(id);
            model[id].reset();
        } else {
            const auto value = static_cast<std::uint32_t>(rng());
            set.emplace(id, value);
            model[id] = value;
        }
    }

    std::size_t alive = 0;
    for (std::uint32_t id = 0; id < MaxId; ++id) {
        REQUIRE(set.has(id) == model[id].has_value());
        if (model[id]) {
            REQUIRE(set.get(id) == *model[id]);
            ++alive;
        }
    }
    REQUIRE(set.size() == alive);
}