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

//! \file The part of the SFML system module the game uses, for the browser build.
//! The browser build runs everything on one thread: mutexes have nothing to protect.

#ifndef WEB_SFML_SYSTEM_HPP
#define WEB_SFML_SYSTEM_HPP

#include <cstdint>

#define SFML_VERSION_MAJOR 2
#define SFML_VERSION_MINOR 6
#define SFML_VERSION_PATCH 0

namespace sf
{

typedef std::int8_t Int8;
typedef std::uint8_t Uint8;
typedef std::int16_t Int16;
typedef std::uint16_t Uint16;
typedef std::int32_t Int32;
typedef std::uint32_t Uint32;
typedef long long Int64;
typedef unsigned long long Uint64;

class Time
{
public:
    Time():
        mMicroseconds(0)
    {}

    explicit Time(Int64 microseconds):
        mMicroseconds(microseconds)
    {}

    float asSeconds() const
    { return static_cast<float>(static_cast<double>(mMicroseconds) / 1000000.0); }

    Int32 asMilliseconds() const
    { return static_cast<Int32>(mMicroseconds / 1000); }

    Int64 asMicroseconds() const
    { return mMicroseconds; }

    static const Time Zero;

private:
    Int64 mMicroseconds;
};

inline Time milliseconds(Int32 amount)
{ return Time(static_cast<Int64>(amount) * 1000); }

inline Time operator+(Time left, Time right)
{ return Time(left.asMicroseconds() + right.asMicroseconds()); }

inline Time& operator+=(Time& left, Time right)
{ return left = left + right; }

class Clock
{
public:
    Clock();
    Time getElapsedTime() const;
    Time restart();

private:
    Int64 mStart;
};

class Mutex
{
public:
    Mutex()
    {}
    Mutex(const Mutex&) = delete;
    Mutex& operator=(const Mutex&) = delete;
};

class Lock
{
public:
    explicit Lock(Mutex&)
    {}
    Lock(const Lock&) = delete;
    Lock& operator=(const Lock&) = delete;
};

template<typename T>
class Vector3
{
public:
    Vector3():
        x(0), y(0), z(0)
    {}

    Vector3(T vx, T vy, T vz):
        x(vx), y(vy), z(vz)
    {}

    T x;
    T y;
    T z;
};

typedef Vector3<float> Vector3f;

} // namespace sf

#endif // WEB_SFML_SYSTEM_HPP
