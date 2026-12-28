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

//! \file The part of the SFML audio module the game uses, on top of the browser's own audio.
//! See src/library_audio.js for the other half.

#ifndef WEB_SFML_AUDIO_HPP
#define WEB_SFML_AUDIO_HPP

#include <SFML/System.hpp>

#include <string>

namespace sf
{

class Listener
{
public:
    static void setPosition(float x, float y, float z);
    static Vector3f getPosition();
    static void setDirection(float x, float y, float z);
    static void setGlobalVolume(float volume);
    static float getGlobalVolume();
};

class SoundSource
{
public:
    enum Status
    {
        Stopped,
        Paused,
        Playing
    };
};

//! \brief A sound file. It is decoded the first time it is played: decoding all of them when the
//! game starts would take a lot of time and memory.
class SoundBuffer
{
public:
    SoundBuffer();
    ~SoundBuffer();
    SoundBuffer(const SoundBuffer&) = delete;
    SoundBuffer& operator=(const SoundBuffer&) = delete;

    bool loadFromFile(const std::string& filename);

    int getId() const
    { return mId; }

private:
    int mId;
};

class Sound : public SoundSource
{
public:
    Sound();
    ~Sound();
    Sound(const Sound&) = delete;
    Sound& operator=(const Sound&) = delete;

    void setBuffer(const SoundBuffer& buffer);
    void setLoop(bool loop);
    void setVolume(float volume);
    void setAttenuation(float attenuation);
    float getAttenuation() const
    { return mAttenuation; }
    void setMinDistance(float distance);
    void setRelativeToListener(bool relative);
    void setPosition(float x, float y, float z);
    void play();
    void stop();
    Status getStatus() const;

private:
    int mId;
    int mBufferId;
    bool mLoop;
    bool mRelative;
    float mVolume;
    float mAttenuation;
    float mMinDistance;
    Vector3f mPosition;
};

//! \brief Streams a track from the music folder next to the page.
class Music : public SoundSource
{
public:
    Music();
    ~Music();
    Music(const Music&) = delete;
    Music& operator=(const Music&) = delete;

    bool openFromFile(const std::string& filename);
    void setVolume(float volume);
    float getVolume() const
    { return mVolume; }
    void setAttenuation(float)
    {}
    void setLoop(bool loop);
    void play();
    void stop();

private:
    int mId;
    float mVolume;
};

} // namespace sf

#endif // WEB_SFML_AUDIO_HPP
