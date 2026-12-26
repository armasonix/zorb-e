#pragma once
#include <cstdint>
#include <random>
#include "RaidDice.h"

namespace Zorb::Core
{
    // metadata for a single run:
    // runIndex: which run in this session (0-based or 1-based, up to the caller).
    // baseSeed: base random seed for the entire run.
    // currentDepth: current dungeon depth/floor (1-based).
    // provides deterministic per-level seeds and per-depth 2d20 raid dice.
    struct RunMetadata
    {
        int           runIndex = 0;
        std::uint32_t baseSeed = 0;
        int           currentDepth = 1;

        // last computed raid dice for this run
        RaidDiceRoll  lastRaidDice{};

        RunMetadata() = default;

        RunMetadata(int runIdx, std::uint32_t seed)
            : runIndex(runIdx)
            , baseSeed(seed)
            , currentDepth(1)
        {
        }

        // returns a deterministic seed for the given depth depth <= 0 is clamped to 1
        std::uint32_t GetLevelSeed(int depth) const noexcept
        {
            if (depth <= 0)
                depth = 1;

            std::uint32_t s = baseSeed;

            // stable mixing based on baseSeed, runIndex and depth
            s ^= static_cast<std::uint32_t>(runIndex)
                + 0x9e3779b9u + (s << 6) + (s >> 2);

            s ^= static_cast<std::uint32_t>(depth)
                + 0x85ebca6bu + (s << 13) + (s >> 7);

            return s;
        }

        // seed for the current depth
        std::uint32_t GetCurrentLevelSeed() const noexcept
        {
            return GetLevelSeed(currentDepth);
        }

        // advances to the next depth
        void AdvanceDepth() noexcept
        {
            ++currentDepth;
            if (currentDepth < 1)
                currentDepth = 1;
        }

        // deterministic seed for raid dice at a given depth (2d20),
        // from (baseSeed, runIndex, depth) separately from GetLevelSeed
        std::uint32_t GetRaidDiceSeed(int depth) const noexcept
        {
            if (depth <= 0)
                depth = 1;

            std::uint32_t s = baseSeed;

            // mix runIndex with different constants than GetLevelSeed
            s ^= static_cast<std::uint32_t>(runIndex)
                + 0x7f4a7c15u + (s << 5) + (s >> 3);

            // mix depth with another set of constants
            s ^= static_cast<std::uint32_t>(depth)
                + 0xbf58476du + (s << 9) + (s >> 4);

            return s;
        }

        // rolls deterministic 2d20 for a given depth:
        // constructs std::minstd_rand with GetRaidDiceSeed(depth)
        // generates d1, d2
        // rawTotal = d1 + d2
        // stores result in lastRaidDice and return
        RaidDiceRoll RollRaidDiceForDepth(int depth) noexcept
        {
            const std::uint32_t seed = GetRaidDiceSeed(depth);

            std::minstd_rand rng(seed);
            std::uniform_int_distribution<int> dist(1, 20);

            RaidDiceRoll roll;

            // up to several attempts, both dice to change relative to the previous roll
            constexpr int kMaxAttempts = 4;
            for (int attempt = 0; attempt < kMaxAttempts; ++attempt)
            {
                roll.d1 = dist(rng);
                roll.d2 = dist(rng);
                roll.rawTotal = roll.d1 + roll.d2;

                // first roll in the run, lastRaidDice is default (1,1,2) accept it
                if (lastRaidDice.rawTotal <= 2)
                    break;

                // requirement: new raid -> both dice are different than in the last raid
                if (roll.d1 != lastRaidDice.d1 && roll.d2 != lastRaidDice.d2)
                    break;
                // otherwise we try again
            }

            lastRaidDice = roll;
            return roll;
        }
    };
}