/*
 * Copyright 2027 Guillaume Guillet
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "doctest/doctest.h"
#include "FastEngine/network/C_mtu.hpp"
#include "FastEngine/network/C_protocol.hpp"
#include <algorithm>
#include <cstdint>
#include <type_traits>

using namespace fge::net;

//A MTU can't be used by mistake in place of a payload size (and vice versa)
static_assert(!std::is_convertible_v<PathMTU, UdpPayloadSize>);
static_assert(!std::is_convertible_v<uint16_t, UdpPayloadSize>);
static_assert(!std::is_convertible_v<uint16_t, PathMTU>);
static_assert(!std::is_convertible_v<PathMTU, uint16_t>);

static_assert(PathMTU{1500}.toUdpPayloadSize(IpAddress::Types::Ipv4).bytes() == 1472);
static_assert(PathMTU{1500}.toUdpPayloadSize(IpAddress::Types::Ipv6).bytes() == 1452);
static_assert(PathMTU{}.toUdpPayloadSize(IpAddress::Types::Ipv4).bytes() == 0);
static_assert(PathMTU{20}.toUdpPayloadSize(IpAddress::Types::Ipv4).bytes() == 0);

namespace
{

constexpr auto gMaxPayload = PathMTU{1500}.toUdpPayloadSize(IpAddress::Types::Ipv4);

ProtocolPacket MakePacket(std::size_t totalSize)
{
    ProtocolPacket packet{FGE_NET_CUSTOM_ID_START, 0, 42};
    auto const start = packet.getDataSize();
    packet.append(totalSize - start);
    for (std::size_t i = start; i < totalSize; ++i)
    {
        packet.getData()[i] = static_cast<uint8_t>(i * 7);
    }
    return packet;
}

} // namespace

TEST_CASE("testing ProtocolPacket::fragment limits")
{
    CHECK(MakePacket(1472).fragment(gMaxPayload).size() == 1);

    //1495 was the size of the first crypt packet with OpenSSL 4.1, it fit in 1500 but not with the IP/UDP headers
    for (std::size_t const size: {1473, 1495, 1499, 1500, 5000, 20000})
    {
        auto const fragments = MakePacket(size).fragment(gMaxPayload);
        CHECK(fragments.size() > 1);
        for (auto const& fragment: fragments)
        {
            CHECK(fragment->getDataSize() <= 1472);
        }
    }
}

TEST_CASE("testing ProtocolPacket::fragment with encryption")
{
    auto packet = MakePacket(1472);
    packet.markForEncryption();
    auto const fragments = packet.fragment(gMaxPayload);
    CHECK(fragments.size() == 2);
    for (auto const& fragment: fragments)
    {
        CHECK(fragment->isMarkedForEncryption());
        CHECK(fragment->getDataSize() + FGE_NET_CRYPT_RECORD_OVERHEAD <= 1472);
    }
}

TEST_CASE("testing PacketDefragmentation")
{
    auto const original = MakePacket(5000);
    auto fragments = original.fragment(gMaxPayload);
    REQUIRE(fragments.size() > 2);

    PacketDefragmentation defragmentation;

    SUBCASE("out of order fragments are rebuilt")
    {
        PacketDefragmentation::Result result{};
        for (std::size_t i = fragments.size(); i != 0; --i)
        {
            result = defragmentation.process(std::move(fragments[i - 1]));
            CHECK(result._result == (i == 1 ? PacketDefragmentation::Results::RETRIEVABLE
                                            : PacketDefragmentation::Results::WAITING));
        }
        auto const rebuilt = defragmentation.retrieve(result._id, Identity{});
        REQUIRE(rebuilt != nullptr);
        REQUIRE(rebuilt->getDataSize() == original.getDataSize());
        CHECK(std::equal(original.getData(), original.getData() + original.getDataSize(), rebuilt->getData()));
    }
    SUBCASE("a fragment index bigger than the total is discarded")
    {
        InternalFragmentedPacketData const data{2};
        auto bad = std::make_unique<ProtocolPacket>(NET_INTERNAL_ID_FRAGMENTED_PACKET, 1, 200);
        bad->pack(&data, sizeof(data));
        CHECK(defragmentation.process(std::move(bad))._result == PacketDefragmentation::Results::DISCARDED);
    }
    SUBCASE("a fragment without fragment data is discarded")
    {
        auto bad = std::make_unique<ProtocolPacket>(NET_INTERNAL_ID_FRAGMENTED_PACKET, 1, 0);
        CHECK(defragmentation.process(std::move(bad))._result == PacketDefragmentation::Results::DISCARDED);
    }
}
