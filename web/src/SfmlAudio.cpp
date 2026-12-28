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

//! \file SFML audio for the browser build. The other half is in library_audio.js.

#include <SFML/Audio.hpp>

#include <sys/stat.h>

extern "C"
{
    void odAudioSetListenerPosition(float x, float y, float z);
    void odAudioSetListenerDirection(float x, float y, float z);
    void odAudioSetGlobalVolume(float volume);
    int odAudioCreateBuffer(const char* filename);
    void odAudioDestroyBuffer(int buffer);
    int odAudioCreateSound();
    void odAudioDestroySound(int sound);
    void odAudioPlaySound(int sound, int buffer, int loop, int relative, float volume,
        float attenuation, float minDistance, float x, float y, float z);
    void odAudioStopSound(int sound);
    int odAudioIsSoundPlaying(int sound);
    int odAudioCreateMusic(const char* filename);
    void odAudioDestroyMusic(int music);
    void odAudioSetMusicVolume(int music, float volume);
    void odAudioSetMusicLoop(int music, int loop);
    void odAudioPlayMusic(int music);
    void odAudioStopMusic(int music);
}

namespace sf
{

namespace
{
    Vector3f listenerPosition;
    float globalVolume = 100.0f;

    bool fileExists(const std::string& filename)
    {
        struct stat info;
        return stat(filename.c_str(), &info) == 0;
    }
}

// Listener

void Listener::setPosition(float x, float y, float z)
{
    listenerPosition = Vector3f(x, y, z);
    odAudioSetListenerPosition(x, y, z);
}

Vector3f Listener::getPosition()
{
    return listenerPosition;
}

void Listener::setDirection(float x, float y, float z)
{
    odAudioSetListenerDirection(x, y, z);
}

void Listener::setGlobalVolume(float volume)
{
    globalVolume = volume;
    odAudioSetGlobalVolume(volume);
}

float Listener::getGlobalVolume()
{
    return globalVolume;
}

// SoundBuffer

SoundBuffer::SoundBuffer():
    mId(0)
{
}

SoundBuffer::~SoundBuffer()
{
    if(mId != 0)
        odAudioDestroyBuffer(mId);
}

bool SoundBuffer::loadFromFile(const std::string& filename)
{
    if(!fileExists(filename))
        return false;

    if(mId != 0)
        odAudioDestroyBuffer(mId);

    mId = odAudioCreateBuffer(filename.c_str());
    return true;
}

// Sound

Sound::Sound():
    mId(odAudioCreateSound()),
    mBufferId(0),
    mLoop(false),
    mRelative(false),
    mVolume(100.0f),
    mAttenuation(1.0f),
    mMinDistance(1.0f)
{
}

Sound::~Sound()
{
    odAudioDestroySound(mId);
}

void Sound::setBuffer(const SoundBuffer& buffer)
{
    mBufferId = buffer.getId();
}

void Sound::setLoop(bool loop)
{
    mLoop = loop;
}

void Sound::setVolume(float volume)
{
    mVolume = volume;
}

void Sound::setAttenuation(float attenuation)
{
    mAttenuation = attenuation;
}

void Sound::setMinDistance(float distance)
{
    mMinDistance = distance;
}

void Sound::setRelativeToListener(bool relative)
{
    mRelative = relative;
}

void Sound::setPosition(float x, float y, float z)
{
    mPosition = Vector3f(x, y, z);
}

void Sound::play()
{
    odAudioPlaySound(mId, mBufferId, mLoop, mRelative, mVolume, mAttenuation, mMinDistance,
        mPosition.x, mPosition.y, mPosition.z);
}

void Sound::stop()
{
    odAudioStopSound(mId);
}

SoundSource::Status Sound::getStatus() const
{
    return (odAudioIsSoundPlaying(mId) != 0) ? Playing : Stopped;
}

// Music

Music::Music():
    mId(0),
    mVolume(100.0f)
{
}

Music::~Music()
{
    if(mId != 0)
        odAudioDestroyMusic(mId);
}

bool Music::openFromFile(const std::string& filename)
{
    if(!fileExists(filename))
        return false;

    if(mId != 0)
        odAudioDestroyMusic(mId);

    mId = odAudioCreateMusic(filename.c_str());
    return true;
}

void Music::setVolume(float volume)
{
    mVolume = volume;
    if(mId != 0)
        odAudioSetMusicVolume(mId, volume);
}

void Music::setLoop(bool loop)
{
    if(mId != 0)
        odAudioSetMusicLoop(mId, loop);
}

void Music::play()
{
    if(mId != 0)
        odAudioPlayMusic(mId);
}

void Music::stop()
{
    if(mId != 0)
        odAudioStopMusic(mId);
}

} // namespace sf
