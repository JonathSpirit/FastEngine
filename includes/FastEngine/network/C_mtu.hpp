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

#ifndef _FGE_C_MTU_HPP_INCLUDED
#define _FGE_C_MTU_HPP_INCLUDED

#include "FastEngine/network/C_ipAddress.hpp"
#include "FastEngine/network/C_socket.hpp"
#include <cstddef>
#include <cstdint>

/*
 * The word "MTU" alone can be ambiguous, so the sizes used by the network code are explicitly typed :
 *
 *  |<------------------------------ PathMTU (e.g. 1500) ------------------------------>|
 *  | IP header (20 or 40) | UDP header (8) |<--- UdpPayloadSize (e.g. 1472 or 1452) -->|
 *                                          | what is given to SocketUdp::send/sendTo   |
 *
 * There is no implicit conversion between these types and integers : the only way to go from one
 * to the other is PathMTU::toUdpPayloadSize(), which always removes the IP and UDP headers.
 */

namespace fge::net
{

/**
 * \class UdpPayloadSize
 * \ingroup network
 * \brief Size in bytes of the data inside a UDP datagram, \b without the IP and UDP headers
 *
 * This is the size to compare with Packet::getDataSize().
 */
class UdpPayloadSize
{
public:
    constexpr UdpPayloadSize() = default;
    constexpr explicit UdpPayloadSize(std::size_t bytes) :
            g_bytes(bytes)
    {}

    [[nodiscard]] constexpr std::size_t bytes() const { return this->g_bytes; }

    constexpr bool operator==(UdpPayloadSize const& r) const = default;

private:
    std::size_t g_bytes{0};
};

/**
 * \class PathMTU
 * \ingroup network
 * \brief Size in bytes of the biggest IP packet between two peers, IP and UDP headers \b included
 *
 * This is the "MTU" of a network adapter (1500 for ethernet). It must never be compared directly with
 * the size of a Packet, use toUdpPayloadSize() for that.
 *
 * A default constructed PathMTU is unknown (not discovered yet).
 */
class PathMTU
{
public:
    constexpr PathMTU() = default;
    constexpr explicit PathMTU(uint16_t ipPacketSize) :
            g_ipPacketSize(ipPacketSize)
    {}

    [[nodiscard]] constexpr bool isKnown() const { return this->g_ipPacketSize != 0; }
    [[nodiscard]] constexpr uint16_t ipPacketSize() const { return this->g_ipPacketSize; }

    /**
     * \brief Get the biggest UDP payload that can be sent without any IP fragmentation
     *
     * \param addressType The address type of the socket, anything else than Ipv4 use the (bigger) Ipv6 header
     * \return The payload size, 0 if the MTU is unknown or too small to contain the headers
     */
    [[nodiscard]] constexpr UdpPayloadSize toUdpPayloadSize(IpAddress::Types addressType) const
    {
        std::size_t const headers =
                (addressType == IpAddress::Types::Ipv4 ? FGE_SOCKET_IPV4_HEADER_SIZE : FGE_SOCKET_IPV6_HEADER_SIZE) +
                FGE_SOCKET_UDP_HEADER_SIZE;
        return UdpPayloadSize{this->g_ipPacketSize > headers ? this->g_ipPacketSize - headers : 0};
    }

    constexpr bool operator==(PathMTU const& r) const = default;

private:
    uint16_t g_ipPacketSize{0};
};

} // namespace fge::net

#endif // _FGE_C_MTU_HPP_INCLUDED
