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

//! \file The SFML event types modes/InputBridge.h relies on, for the browser build.

#ifndef WEB_SFML_EVENT_HPP
#define WEB_SFML_EVENT_HPP

#include <SFML/System.hpp>

namespace sf
{

class Mouse
{
public:
    enum Wheel
    {
        VerticalWheel,
        HorizontalWheel
    };
};

class Event
{
public:
    struct MouseMoveEvent
    {
        int x;
        int y;
    };

    struct MouseWheelScrollEvent
    {
        Mouse::Wheel wheel;
        float delta;
        int x;
        int y;
    };
};

} // namespace sf

#endif // WEB_SFML_EVENT_HPP
