// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#pragma once

// The hashing algorithm below is a C++23 port of rapidhash V3 (default FAST and COMPACT modes),
// https://github.com/Nicoshev/rapidhash, which carries this notice:
//
// rapidhash V3 - Very fast, high quality, platform-independent hashing algorithm.
//
// Based on 'wyhash', by Wang Yi <godspeed_china@yeah.net>
//
// Copyright (C) 2025 Nicolas De Carli
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string_view>

#if defined(_MSC_VER) && !defined(__SIZEOF_INT128__)
#include <intrin.h>
#endif

namespace CppWard
{

/** @brief Seed used when the caller gives none; upstream rapidhash uses the same value. */
inline constexpr uint64_t RAPIDHASH_DEFAULT_SEED = 0;

namespace Detail
{

inline constexpr std::array<uint64_t, 8> RAPIDHASH_SECRET{
    0x2d358dccaa6c78a5ULL,
    0x8bb84b93962eacc9ULL,
    0x4b33a62ed433d4a3ULL,
    0x4d5a2da51de1aa47ULL,
    0xa0761d6478bd642fULL,
    0xe7037ed1a0b428dbULL,
    0x90ed1765281c388cULL,
    0xaaaaaaaaaaaaaaaaULL,
};

/**
 * @brief The two halves of a 64 x 64 -> 128-bit product.
 */
struct Product128
{
    uint64_t Low = 0;
    uint64_t High = 0;
};

[[nodiscard]] constexpr Product128 MultiplyPortable(uint64_t a, uint64_t b) noexcept
{
    const uint64_t highA = a >> 32;
    const uint64_t highB = b >> 32;
    const uint64_t lowA = a & 0xffffffffULL;
    const uint64_t lowB = b & 0xffffffffULL;
    const uint64_t highProduct = highA * highB;
    const uint64_t middle0 = highA * lowB;
    const uint64_t middle1 = highB * lowA;
    const uint64_t lowProduct = lowA * lowB;

    const uint64_t partial = lowProduct + (middle0 << 32);
    uint64_t carry = partial < lowProduct ? 1 : 0;
    const uint64_t low = partial + (middle1 << 32);
    carry += low < partial ? 1 : 0;
    const uint64_t high = highProduct + (middle0 >> 32) + (middle1 >> 32) + carry;

    return Product128{ .Low = low, .High = high };
}

[[nodiscard]] constexpr Product128 Multiply(uint64_t a, uint64_t b) noexcept
{
#if defined(__SIZEOF_INT128__)
    // __int128 is a GCC and Clang extension; __extension__ keeps -Wpedantic quiet about it
    __extension__ typedef unsigned __int128 Uint128; // a typedef, not using: __extension__ only applies to a typedef
    const Uint128 product = static_cast<Uint128>(a) * b;
    return Product128{ .Low = static_cast<uint64_t>(product), .High = static_cast<uint64_t>(product >> 64) };
#else
    if consteval
    {
        return MultiplyPortable(a, b);
    }
    else
    {
#if defined(_MSC_VER) && defined(_M_X64) && !defined(_M_ARM64EC)
        uint64_t high = 0;
        const uint64_t low = _umul128(a, b, &high);
        return Product128{ .Low = low, .High = high };
#elif defined(_MSC_VER) && (defined(_M_ARM64) || defined(_M_ARM64EC))
        return Product128{ .Low = a * b, .High = __umulh(a, b) };
#else
        return MultiplyPortable(a, b);
#endif
    }
#endif
}

[[nodiscard]] constexpr uint64_t Mix(uint64_t a, uint64_t b) noexcept
{
    const Product128 product = Multiply(a, b);
    return product.Low ^ product.High;
}

template <typename Byte>
[[nodiscard]] constexpr uint64_t ReadByte(std::span<const Byte> bytes, size_t offset) noexcept
{
    return static_cast<uint8_t>(bytes[offset]);
}

/**
 * @brief Reads Size bytes at offset as a little-endian integer, whatever the platform's byte order.
 */
template <typename Unsigned, typename Byte>
[[nodiscard]] constexpr uint64_t ReadLittleEndian(std::span<const Byte> bytes, size_t offset) noexcept
{
    if consteval
    {
        uint64_t value = 0;
        for (size_t i = 0; i < sizeof(Unsigned); ++i)
        {
            value |= ReadByte(bytes, offset + i) << (8 * i);
        }

        return value;
    }
    else
    {
        Unsigned value = 0;
        std::memcpy(&value, bytes.data() + offset, sizeof(Unsigned));
        if constexpr (std::endian::native == std::endian::big)
        {
            value = std::byteswap(value);
        }

        return value;
    }
}

template <typename Byte>
[[nodiscard]] constexpr uint64_t Read64(std::span<const Byte> bytes, size_t offset) noexcept
{
    return ReadLittleEndian<uint64_t>(bytes, offset);
}

template <typename Byte>
[[nodiscard]] constexpr uint64_t Read32(std::span<const Byte> bytes, size_t offset) noexcept
{
    return ReadLittleEndian<uint32_t>(bytes, offset);
}

template <typename Byte>
[[nodiscard]] constexpr uint64_t RapidHash(std::span<const Byte> bytes, uint64_t seed) noexcept
{
    static_assert(sizeof(Byte) == 1, "rapidhash reads its input one byte at a time");

    const std::array<uint64_t, 8>& secret = RAPIDHASH_SECRET;
    const size_t length = bytes.size();
    seed ^= Mix(seed ^ secret[2], secret[1]);

    uint64_t a = 0;
    uint64_t b = 0;
    size_t offset = 0;
    size_t remaining = length;
    if (length <= 16)
    {
        if (length >= 8)
        {
            seed ^= length;
            a = Read64(bytes, 0);
            b = Read64(bytes, length - 8);
        }
        else if (length >= 4)
        {
            seed ^= length;
            a = Read32(bytes, 0);
            b = Read32(bytes, length - 4);
        }
        else if (length > 0)
        {
            a = (ReadByte(bytes, 0) << 45) | ReadByte(bytes, length - 1);
            b = ReadByte(bytes, length >> 1);
        }
    }
    else
    {
        if (remaining > 112)
        {
            uint64_t see1 = seed;
            uint64_t see2 = seed;
            uint64_t see3 = seed;
            uint64_t see4 = seed;
            uint64_t see5 = seed;
            uint64_t see6 = seed;
            do
            {
                seed = Mix(Read64(bytes, offset) ^ secret[0], Read64(bytes, offset + 8) ^ seed);
                see1 = Mix(Read64(bytes, offset + 16) ^ secret[1], Read64(bytes, offset + 24) ^ see1);
                see2 = Mix(Read64(bytes, offset + 32) ^ secret[2], Read64(bytes, offset + 40) ^ see2);
                see3 = Mix(Read64(bytes, offset + 48) ^ secret[3], Read64(bytes, offset + 56) ^ see3);
                see4 = Mix(Read64(bytes, offset + 64) ^ secret[4], Read64(bytes, offset + 72) ^ see4);
                see5 = Mix(Read64(bytes, offset + 80) ^ secret[5], Read64(bytes, offset + 88) ^ see5);
                see6 = Mix(Read64(bytes, offset + 96) ^ secret[6], Read64(bytes, offset + 104) ^ see6);
                offset += 112;
                remaining -= 112;
            } while (remaining > 112);

            seed ^= see1;
            see2 ^= see3;
            see4 ^= see5;
            seed ^= see6;
            see2 ^= see4;
            seed ^= see2;
        }

        // Each step implies the ones before it, so these match upstream's nested ifs
        if (remaining > 16)
        {
            seed = Mix(Read64(bytes, offset) ^ secret[2], Read64(bytes, offset + 8) ^ seed);
        }
        if (remaining > 32)
        {
            seed = Mix(Read64(bytes, offset + 16) ^ secret[2], Read64(bytes, offset + 24) ^ seed);
        }
        if (remaining > 48)
        {
            seed = Mix(Read64(bytes, offset + 32) ^ secret[1], Read64(bytes, offset + 40) ^ seed);
        }
        if (remaining > 64)
        {
            seed = Mix(Read64(bytes, offset + 48) ^ secret[1], Read64(bytes, offset + 56) ^ seed);
        }
        if (remaining > 80)
        {
            seed = Mix(Read64(bytes, offset + 64) ^ secret[2], Read64(bytes, offset + 72) ^ seed);
        }
        if (remaining > 96)
        {
            seed = Mix(Read64(bytes, offset + 80) ^ secret[1], Read64(bytes, offset + 88) ^ seed);
        }

        a = Read64(bytes, offset + remaining - 16) ^ remaining;
        b = Read64(bytes, offset + remaining - 8);
    }

    a ^= secret[1];
    b ^= seed;
    const Product128 product = Multiply(a, b);
    return Mix(product.Low ^ secret[7], product.High ^ secret[1] ^ remaining);
}

} // namespace Detail

/**
 * @brief Hashes text with rapidhash V3; the result matches upstream rapidhash_withSeed on every platform.
 * @param text The characters to hash; no terminator is included.
 * @param seed Changes the result predictably; the default matches upstream rapidhash().
 */
[[nodiscard]] constexpr uint64_t RapidHash(std::string_view text, uint64_t seed = RAPIDHASH_DEFAULT_SEED) noexcept
{
    return Detail::RapidHash(std::span<const char>{ text.data(), text.size() }, seed);
}

/**
 * @brief Hashes raw bytes with rapidhash V3; the result matches upstream rapidhash_withSeed on every platform.
 * @param bytes The bytes to hash.
 * @param seed Changes the result predictably; the default matches upstream rapidhash().
 */
[[nodiscard]] constexpr uint64_t RapidHash(std::span<const std::byte> bytes, uint64_t seed = RAPIDHASH_DEFAULT_SEED) noexcept
{
    return Detail::RapidHash(bytes, seed);
}

/**
 * @brief Transparent string hasher for unordered containers, built on RapidHash.
 *
 * Pair it with std::equal_to<> so a container keyed on std::string can be searched with a
 * std::string_view or a string literal without building a std::string:
 * std::unordered_set<std::string, RapidHasher, std::equal_to<>>.
 */
struct RapidHasher
{
    using is_transparent = void; // NOLINT(readability-identifier-naming): name required by the standard library

    [[nodiscard]] constexpr size_t operator()(std::string_view text) const noexcept { return static_cast<size_t>(RapidHash(text)); }
};

} // namespace CppWard
