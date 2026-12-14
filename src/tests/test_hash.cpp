// Copyright (c) 2026 Michael Filion
// This code is licensed under the MIT License (MIT).
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <cppward/utils/hash.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace CppWard
{
namespace
{
// Expected values were produced by upstream rapidhash V3 (rapidhash.h on master, default FAST and
// COMPACT modes) with rapidhash_withSeed over Pattern(Length). The lengths cover every branch: the
// 1 to 3, 4 to 7 and 8 to 16 byte reads, each step of the 17 to 112 byte cascade, and one, two and
// many passes of the 112-byte loop.
struct ByteVector
{
    size_t Length = 0;
    uint64_t Seed = 0;
    uint64_t Expected = 0;
};

struct TextVector
{
    std::string_view Text;
    uint64_t Expected = 0;
};

constexpr uint64_t OTHER_SEED = 0x123456789abcdef0ULL;

constexpr std::array<ByteVector, 56> BYTE_VECTORS{ {
    { 0, 0, 0x0338dc4be2cecdaeULL },
    { 1, 0, 0x5c2caf7d68f06d3eULL },
    { 2, 0, 0xae51663c7995f8f8ULL },
    { 3, 0, 0x3bd769fd1eeff68bULL },
    { 4, 0, 0x94c4e44cba1be502ULL },
    { 5, 0, 0x20b60f776813eba8ULL },
    { 7, 0, 0x3402f3bff7d5ef0fULL },
    { 8, 0, 0xefd148285045d1f3ULL },
    { 9, 0, 0x2f8407ca55d0192dULL },
    { 15, 0, 0x94192c8d95e7a5a5ULL },
    { 16, 0, 0x0811971e7cf397baULL },
    { 17, 0, 0x6d84939d31572677ULL },
    { 32, 0, 0xba48299a836e97daULL },
    { 33, 0, 0xaf3a3a115f66dba3ULL },
    { 48, 0, 0xb647c688e65ab5d9ULL },
    { 49, 0, 0xeb24b4c29d6da81eULL },
    { 64, 0, 0xecac72effb517b5dULL },
    { 65, 0, 0x45f05f1baab30c17ULL },
    { 80, 0, 0x533c9fc90f0516dcULL },
    { 81, 0, 0x0f7545b5c1c5b9c6ULL },
    { 96, 0, 0xe2fc8588a9bfb097ULL },
    { 97, 0, 0xc343800740e6176bULL },
    { 112, 0, 0x7fe548224c71702aULL },
    { 113, 0, 0xdd9a928d4d5f38beULL },
    { 224, 0, 0xb58fdb872bdb4e42ULL },
    { 225, 0, 0x5e32d5a5f2c4ba73ULL },
    { 300, 0, 0x0f2ff3650b9babc1ULL },
    { 1000, 0, 0xa43ecd1f34504ec6ULL },
    { 0, OTHER_SEED, 0x66db63b3916becf4ULL },
    { 1, OTHER_SEED, 0x6fb6d13a2130e588ULL },
    { 2, OTHER_SEED, 0xcff489f4bbef0eb5ULL },
    { 3, OTHER_SEED, 0x878393e51eff36d9ULL },
    { 4, OTHER_SEED, 0x193f2337d06597c5ULL },
    { 5, OTHER_SEED, 0x86e445e951c43ba3ULL },
    { 7, OTHER_SEED, 0x5af52af8ef8856cbULL },
    { 8, OTHER_SEED, 0xbf59d10f43403811ULL },
    { 9, OTHER_SEED, 0x23616b3e61d2fb99ULL },
    { 15, OTHER_SEED, 0x3d66dde0e3844629ULL },
    { 16, OTHER_SEED, 0xf64d12184cc00388ULL },
    { 17, OTHER_SEED, 0xce8d994d9793a50bULL },
    { 32, OTHER_SEED, 0xb1146ecfae627cceULL },
    { 33, OTHER_SEED, 0xe4ae146b4617908fULL },
    { 48, OTHER_SEED, 0x470b177590841602ULL },
    { 49, OTHER_SEED, 0xb6363089d2d37f29ULL },
    { 64, OTHER_SEED, 0x83c8f8089c9d2dbfULL },
    { 65, OTHER_SEED, 0xa9bbfc309f4ed5f0ULL },
    { 80, OTHER_SEED, 0xe4d24bfad60ad646ULL },
    { 81, OTHER_SEED, 0xa82046d1d0b1ae3bULL },
    { 96, OTHER_SEED, 0xf96a5444c4a4fc93ULL },
    { 97, OTHER_SEED, 0xfc1b1331ff444c47ULL },
    { 112, OTHER_SEED, 0x21dd0fc74ac91c57ULL },
    { 113, OTHER_SEED, 0x608f721c20e671a2ULL },
    { 224, OTHER_SEED, 0x2588b74f0680aa97ULL },
    { 225, OTHER_SEED, 0xa2da382c71347298ULL },
    { 300, OTHER_SEED, 0xe162ae8cfaf6d55cULL },
    { 1000, OTHER_SEED, 0x61d852b5ca36664aULL },
} };

// Produced by upstream rapidhash() with the default seed.
constexpr std::array<TextVector, 6> TEXT_VECTORS{ {
    { "", 0x0338dc4be2cecdaeULL },
    { "a", 0x599f47df33a2e1ebULL },
    { "abc", 0xcb475beafa9c0da2ULL },
    { "hello world", 0x2f27cb27d5240940ULL },
    { "cppward-reserved-identifier", 0xee76fa20b7fcc5c8ULL },
    { "The quick brown fox jumps over the lazy dog", 0x91722dc8d52a3f7bULL },
} };

// The input the byte vectors were generated from: byte i is (i * 31 + 7) mod 256.
[[nodiscard]] std::vector<std::byte> Pattern(size_t length)
{
    std::vector<std::byte> bytes(length);
    for (size_t i = 0; i < length; ++i)
    {
        bytes[i] = static_cast<std::byte>(((i * 31) + 7) & 0xff);
    }

    return bytes;
}

// Compile-time evaluation takes the portable multiply and byte-by-byte reads, so these check that
// path against the same upstream values.
static_assert(RapidHash("") == 0x0338dc4be2cecdaeULL);
static_assert(RapidHash("abc") == 0xcb475beafa9c0da2ULL);
static_assert(RapidHash("hello world") == 0x2f27cb27d5240940ULL);
static_assert(RapidHash("The quick brown fox jumps over the lazy dog") == 0x91722dc8d52a3f7bULL);
} // namespace

TEST_CASE("RapidHash matches upstream rapidhash V3 for every input length branch")
{
    for (const ByteVector& vector : BYTE_VECTORS)
    {
        INFO("length " << vector.Length << ", seed " << vector.Seed);
        const std::vector<std::byte> bytes = Pattern(vector.Length);
        CHECK(RapidHash(std::span<const std::byte>{ bytes }, vector.Seed) == vector.Expected);
    }
}

TEST_CASE("RapidHash of text matches upstream rapidhash V3")
{
    for (const TextVector& vector : TEXT_VECTORS)
    {
        INFO("text \"" << vector.Text << "\"");
        CHECK(RapidHash(vector.Text) == vector.Expected);
    }
}

TEST_CASE("RapidHash gives the same result for text and for its bytes")
{
    const std::string_view text = "The quick brown fox jumps over the lazy dog";
    const std::span<const std::byte> bytes = std::as_bytes(std::span<const char>{ text.data(), text.size() });

    CHECK(RapidHash(text) == RapidHash(bytes));
    CHECK(RapidHash(text, OTHER_SEED) == RapidHash(bytes, OTHER_SEED));
}

TEST_CASE("RapidHash results change with the seed")
{
    CHECK(RapidHash("hello world") != RapidHash("hello world", OTHER_SEED));
}

TEST_CASE("RapidHasher finds std::string keys from a std::string_view without converting")
{
    const std::unordered_set<std::string, RapidHasher, std::equal_to<>> names{ "__reserved", "_Reserved", "ordinary" };
    const std::string_view lookup = "_Reserved";

    CHECK(names.contains(lookup));
    CHECK(names.find(std::string_view{ "missing" }) == names.end());
    CHECK(RapidHasher{}(lookup) == RapidHasher{}(std::string{ lookup }));
}
} // namespace CppWard
