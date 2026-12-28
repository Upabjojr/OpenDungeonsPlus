/*
 *  Copyright (C) 2011-2016  OpenDungeons Team
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <SFML/Network.hpp>

#include <emscripten/emscripten.h>

#include <algorithm>
#include <cstring>
#include <cwchar>
#include <map>

namespace sf
{

const Time Time::Zero;

namespace
{
    Int64 nowMicroseconds()
    { return static_cast<Int64>(emscripten_get_now() * 1000.0); }

    //! \brief The ports something in this page listens on
    std::map<unsigned short, TcpListener*>& getListeners()
    {
        static std::map<unsigned short, TcpListener*> listeners;
        return listeners;
    }
}

// Clock

Clock::Clock():
    mStart(nowMicroseconds())
{
}

Time Clock::getElapsedTime() const
{
    return Time(nowMicroseconds() - mStart);
}

Time Clock::restart()
{
    const Int64 now = nowMicroseconds();
    const Time elapsed(now - mStart);
    mStart = now;
    return elapsed;
}

// Packet

Packet::Packet():
    mReadPos(0),
    mIsValid(true)
{
}

void Packet::append(const void* data, std::size_t sizeInBytes)
{
    const char* bytes = static_cast<const char*>(data);
    mData.insert(mData.end(), bytes, bytes + sizeInBytes);
}

void Packet::clear()
{
    mData.clear();
    mReadPos = 0;
    mIsValid = true;
}

const void* Packet::getData() const
{
    return mData.empty() ? nullptr : mData.data();
}

std::size_t Packet::getDataSize() const
{
    return mData.size();
}

bool Packet::endOfPacket() const
{
    return mReadPos >= mData.size();
}

bool Packet::checkSize(std::size_t size)
{
    mIsValid = mIsValid && (size <= mData.size() - mReadPos);
    return mIsValid;
}

Uint32 Packet::readBigEndian(std::size_t size)
{
    Uint32 value = 0;
    for(std::size_t i = 0; i < size; ++i)
        value = (value << 8) | static_cast<Uint8>(mData[mReadPos + i]);

    mReadPos += size;
    return value;
}

void Packet::writeBigEndian(Uint32 value, std::size_t size)
{
    for(std::size_t i = size; i > 0; --i)
        mData.push_back(static_cast<char>((value >> (8 * (i - 1))) & 0xFF));
}

Packet& Packet::operator>>(bool& data)
{
    Uint8 value;
    if(*this >> value)
        data = (value != 0);

    return *this;
}

Packet& Packet::operator>>(Int8& data)
{
    if(checkSize(sizeof(data)))
        data = static_cast<Int8>(readBigEndian(sizeof(data)));

    return *this;
}

Packet& Packet::operator>>(Uint8& data)
{
    if(checkSize(sizeof(data)))
        data = static_cast<Uint8>(readBigEndian(sizeof(data)));

    return *this;
}

Packet& Packet::operator>>(Int16& data)
{
    if(checkSize(sizeof(data)))
        data = static_cast<Int16>(readBigEndian(sizeof(data)));

    return *this;
}

Packet& Packet::operator>>(Uint16& data)
{
    if(checkSize(sizeof(data)))
        data = static_cast<Uint16>(readBigEndian(sizeof(data)));

    return *this;
}

Packet& Packet::operator>>(Int32& data)
{
    if(checkSize(sizeof(data)))
        data = static_cast<Int32>(readBigEndian(sizeof(data)));

    return *this;
}

Packet& Packet::operator>>(Uint32& data)
{
    if(checkSize(sizeof(data)))
        data = readBigEndian(sizeof(data));

    return *this;
}

Packet& Packet::operator>>(float& data)
{
    // Like SFML, floating point numbers are sent as they are in memory
    if(checkSize(sizeof(data)))
    {
        std::memcpy(&data, &mData[mReadPos], sizeof(data));
        mReadPos += sizeof(data);
    }

    return *this;
}

Packet& Packet::operator>>(double& data)
{
    if(checkSize(sizeof(data)))
    {
        std::memcpy(&data, &mData[mReadPos], sizeof(data));
        mReadPos += sizeof(data);
    }

    return *this;
}

Packet& Packet::operator>>(char* data)
{
    std::string value;
    if(*this >> value)
        std::memcpy(data, value.c_str(), value.size() + 1);

    return *this;
}

Packet& Packet::operator>>(std::string& data)
{
    Uint32 length = 0;
    *this >> length;

    data.clear();
    if((length > 0) && checkSize(length))
    {
        data.assign(&mData[mReadPos], length);
        mReadPos += length;
    }

    return *this;
}

Packet& Packet::operator>>(wchar_t* data)
{
    std::wstring value;
    if(*this >> value)
        std::wmemcpy(data, value.c_str(), value.size() + 1);

    return *this;
}

Packet& Packet::operator>>(std::wstring& data)
{
    Uint32 length = 0;
    *this >> length;

    data.clear();
    // Compared by division: the size in bytes of a corrupted length could overflow
    if((length > 0) && (length <= (mData.size() - mReadPos) / sizeof(Uint32)))
    {
        for(Uint32 i = 0; i < length; ++i)
            data += static_cast<wchar_t>(readBigEndian(sizeof(Uint32)));
    }
    else if(length > 0)
    {
        mIsValid = false;
    }

    return *this;
}

Packet& Packet::operator<<(bool data)
{
    return *this << static_cast<Uint8>(data);
}

Packet& Packet::operator<<(Int8 data)
{
    writeBigEndian(static_cast<Uint8>(data), sizeof(data));
    return *this;
}

Packet& Packet::operator<<(Uint8 data)
{
    writeBigEndian(data, sizeof(data));
    return *this;
}

Packet& Packet::operator<<(Int16 data)
{
    writeBigEndian(static_cast<Uint16>(data), sizeof(data));
    return *this;
}

Packet& Packet::operator<<(Uint16 data)
{
    writeBigEndian(data, sizeof(data));
    return *this;
}

Packet& Packet::operator<<(Int32 data)
{
    writeBigEndian(static_cast<Uint32>(data), sizeof(data));
    return *this;
}

Packet& Packet::operator<<(Uint32 data)
{
    writeBigEndian(data, sizeof(data));
    return *this;
}

Packet& Packet::operator<<(float data)
{
    append(&data, sizeof(data));
    return *this;
}

Packet& Packet::operator<<(double data)
{
    append(&data, sizeof(data));
    return *this;
}

Packet& Packet::operator<<(const char* data)
{
    return *this << std::string(data);
}

Packet& Packet::operator<<(const std::string& data)
{
    *this << static_cast<Uint32>(data.size());
    append(data.data(), data.size());
    return *this;
}

Packet& Packet::operator<<(const wchar_t* data)
{
    return *this << std::wstring(data);
}

Packet& Packet::operator<<(const std::wstring& data)
{
    *this << static_cast<Uint32>(data.size());
    for(wchar_t character : data)
        *this << static_cast<Uint32>(character);

    return *this;
}

// TcpSocket

TcpSocket::TcpSocket()
{
}

TcpSocket::~TcpSocket()
{
    disconnect();
}

Socket::Status TcpSocket::connect(const std::string& host, unsigned short port, Time)
{
    disconnect();

    if((host != "localhost") && (host != "127.0.0.1"))
        return Error;

    std::map<unsigned short, TcpListener*>::iterator it = getListeners().find(port);
    if(it == getListeners().end())
        return Error;

    mIncoming = std::make_shared<Pipe>();
    mOutgoing = std::make_shared<Pipe>();

    TcpListener::Pending pending;
    pending.mIncoming = mOutgoing;
    pending.mOutgoing = mIncoming;
    it->second->mPending.push_back(pending);
    return Done;
}

void TcpSocket::disconnect()
{
    if(mIncoming != nullptr)
        mIncoming->mClosed = true;
    if(mOutgoing != nullptr)
        mOutgoing->mClosed = true;

    mIncoming.reset();
    mOutgoing.reset();
}

Socket::Status TcpSocket::send(Packet& packet)
{
    if((mOutgoing == nullptr) || mOutgoing->mClosed)
        return Disconnected;

    // Only the content goes through, not how far the sender read its own packet
    Packet copy;
    copy.append(packet.getData(), packet.getDataSize());
    mOutgoing->mPackets.push_back(copy);
    return Done;
}

Socket::Status TcpSocket::receive(Packet& packet)
{
    packet.clear();
    if(mIncoming == nullptr)
        return Disconnected;

    // What was sent before the other side left can still be read
    if(mIncoming->mPackets.empty())
        return mIncoming->mClosed ? Disconnected : NotReady;

    packet = mIncoming->mPackets.front();
    mIncoming->mPackets.pop_front();
    return Done;
}

bool TcpSocket::isReadable() const
{
    return (mIncoming != nullptr) && (mIncoming->mClosed || !mIncoming->mPackets.empty());
}

// TcpListener

TcpListener::TcpListener():
    mPort(0)
{
}

TcpListener::~TcpListener()
{
    close();
}

Socket::Status TcpListener::listen(unsigned short port)
{
    close();

    if(getListeners().count(port) > 0)
        return Error;

    getListeners()[port] = this;
    mPort = port;
    return Done;
}

void TcpListener::close()
{
    for(Pending& pending : mPending)
    {
        pending.mIncoming->mClosed = true;
        pending.mOutgoing->mClosed = true;
    }
    mPending.clear();

    if(mPort != 0)
        getListeners().erase(mPort);

    mPort = 0;
}

Socket::Status TcpListener::accept(TcpSocket& socket)
{
    if(mPending.empty())
        return NotReady;

    socket.disconnect();
    socket.mIncoming = mPending.front().mIncoming;
    socket.mOutgoing = mPending.front().mOutgoing;
    mPending.pop_front();
    return Done;
}

bool TcpListener::isReadable() const
{
    return !mPending.empty();
}

// SocketSelector

void SocketSelector::add(Socket& socket)
{
    if(std::find(mSockets.begin(), mSockets.end(), &socket) == mSockets.end())
        mSockets.push_back(&socket);
}

void SocketSelector::remove(Socket& socket)
{
    mSockets.erase(std::remove(mSockets.begin(), mSockets.end(), &socket), mSockets.end());
}

void SocketSelector::clear()
{
    mSockets.clear();
}

bool SocketSelector::wait(Time)
{
    for(const Socket* socket : mSockets)
    {
        if(socket->isReadable())
            return true;
    }
    return false;
}

bool SocketSelector::isReady(Socket& socket) const
{
    return (std::find(mSockets.begin(), mSockets.end(), &socket) != mSockets.end())
        && socket.isReadable();
}

} // namespace sf
