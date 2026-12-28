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

//! \file The part of the SFML network module the game uses, for the browser build.
//!
//! A page cannot open TCP sockets. The game only needs them to link its client to the server
//! living in the same process, so these sockets are pipes within the process: listening on a
//! port makes it reachable from this page, and connecting anywhere else fails.

#ifndef WEB_SFML_NETWORK_HPP
#define WEB_SFML_NETWORK_HPP

#include <SFML/System.hpp>

#include <cstddef>
#include <deque>
#include <memory>
#include <string>
#include <vector>

namespace sf
{

//! \brief Same serialization as SFML, so that replays can be exchanged with the desktop game.
class Packet
{
public:
    Packet();

    void append(const void* data, std::size_t sizeInBytes);
    void clear();
    const void* getData() const;
    std::size_t getDataSize() const;
    bool endOfPacket() const;

    operator bool() const
    { return mIsValid; }

    Packet& operator>>(bool& data);
    Packet& operator>>(Int8& data);
    Packet& operator>>(Uint8& data);
    Packet& operator>>(Int16& data);
    Packet& operator>>(Uint16& data);
    Packet& operator>>(Int32& data);
    Packet& operator>>(Uint32& data);
    Packet& operator>>(float& data);
    Packet& operator>>(double& data);
    Packet& operator>>(char* data);
    Packet& operator>>(std::string& data);
    Packet& operator>>(wchar_t* data);
    Packet& operator>>(std::wstring& data);

    Packet& operator<<(bool data);
    Packet& operator<<(Int8 data);
    Packet& operator<<(Uint8 data);
    Packet& operator<<(Int16 data);
    Packet& operator<<(Uint16 data);
    Packet& operator<<(Int32 data);
    Packet& operator<<(Uint32 data);
    Packet& operator<<(float data);
    Packet& operator<<(double data);
    Packet& operator<<(const char* data);
    Packet& operator<<(const std::string& data);
    Packet& operator<<(const wchar_t* data);
    Packet& operator<<(const std::wstring& data);

private:
    bool checkSize(std::size_t size);
    //! \brief Reads an unsigned integer of the given size, most significant byte first
    Uint32 readBigEndian(std::size_t size);
    //! \brief Writes an unsigned integer of the given size, most significant byte first
    void writeBigEndian(Uint32 value, std::size_t size);

    std::vector<char> mData;
    std::size_t mReadPos;
    bool mIsValid;
};

class Socket
{
public:
    enum Status
    {
        Done,
        NotReady,
        Partial,
        Disconnected,
        Error
    };

    virtual ~Socket()
    {}

    bool isBlocking() const
    { return true; }

    //! \brief Whether a read (or an accept) would give a result right now
    virtual bool isReadable() const = 0;
};

class TcpSocket : public Socket
{
    friend class TcpListener;
public:
    TcpSocket();
    ~TcpSocket();

    Status connect(const std::string& host, unsigned short port, Time timeout);
    void disconnect();
    Status send(Packet& packet);
    Status receive(Packet& packet);
    bool isReadable() const override;

private:
    //! \brief One direction of a connection
    struct Pipe
    {
        Pipe():
            mClosed(false)
        {}

        std::deque<Packet> mPackets;
        bool mClosed;
    };

    std::shared_ptr<Pipe> mIncoming;
    std::shared_ptr<Pipe> mOutgoing;
};

class TcpListener : public Socket
{
    friend class TcpSocket;
public:
    TcpListener();
    ~TcpListener();

    Status listen(unsigned short port);
    void close();
    Status accept(TcpSocket& socket);
    bool isReadable() const override;

private:
    //! \brief The server side of a connection waiting to be accepted
    struct Pending
    {
        std::shared_ptr<TcpSocket::Pipe> mIncoming;
        std::shared_ptr<TcpSocket::Pipe> mOutgoing;
    };

    unsigned short mPort;
    std::deque<Pending> mPending;
};

//! \brief Never blocks, whatever the timeout: nothing could arrive while the only thread waits.
class SocketSelector
{
public:
    void add(Socket& socket);
    void remove(Socket& socket);
    void clear();
    bool wait(Time timeout = Time::Zero);
    bool isReady(Socket& socket) const;

private:
    std::vector<Socket*> mSockets;
};

//! \brief The master server only matters to network games. Every request fails.
class Http
{
public:
    class Request
    {
    public:
        enum Method
        {
            Get,
            Post
        };

        Request(const std::string&, Method)
        {}

        void setBody(const std::string&)
        {}
    };

    class Response
    {
    public:
        enum Status
        {
            Ok = 200,
            ConnectionFailed = 1001
        };

        Status getStatus() const
        { return ConnectionFailed; }

        const std::string& getBody() const
        { return mBody; }

    private:
        std::string mBody;
    };

    explicit Http(const std::string&)
    {}

    Response sendRequest(const Request&)
    { return Response(); }
};

} // namespace sf

#endif // WEB_SFML_NETWORK_HPP
