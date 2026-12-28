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

//! \file The part of the OIS input library the game uses, fed by the browser's events.
//!
//! Events are queued as the browser reports them, and handed to the listener by capture(), like
//! the native OIS does. That way the game never sees input in the middle of a frame.

#ifndef WEB_OIS_H
#define WEB_OIS_H

#include <deque>
#include <map>
#include <set>
#include <string>

namespace OIS
{

enum Type
{
    OISKeyboard = 1,
    OISMouse = 2
};

typedef std::multimap<std::string, std::string> ParamList;

class Object
{
public:
    virtual ~Object()
    {}

    virtual void capture() = 0;
};

//! \brief Same values as the native OIS: they are DirectInput scan codes, which CEGUI shares.
enum KeyCode
{
    KC_UNASSIGNED = 0x00,
    KC_ESCAPE = 0x01,
    KC_1 = 0x02,
    KC_2 = 0x03,
    KC_3 = 0x04,
    KC_4 = 0x05,
    KC_5 = 0x06,
    KC_6 = 0x07,
    KC_7 = 0x08,
    KC_8 = 0x09,
    KC_9 = 0x0A,
    KC_0 = 0x0B,
    KC_MINUS = 0x0C,
    KC_EQUALS = 0x0D,
    KC_BACK = 0x0E,
    KC_TAB = 0x0F,
    KC_Q = 0x10,
    KC_W = 0x11,
    KC_E = 0x12,
    KC_R = 0x13,
    KC_T = 0x14,
    KC_Y = 0x15,
    KC_U = 0x16,
    KC_I = 0x17,
    KC_O = 0x18,
    KC_P = 0x19,
    KC_LBRACKET = 0x1A,
    KC_RBRACKET = 0x1B,
    KC_RETURN = 0x1C,
    KC_LCONTROL = 0x1D,
    KC_A = 0x1E,
    KC_S = 0x1F,
    KC_D = 0x20,
    KC_F = 0x21,
    KC_G = 0x22,
    KC_H = 0x23,
    KC_J = 0x24,
    KC_K = 0x25,
    KC_L = 0x26,
    KC_SEMICOLON = 0x27,
    KC_APOSTROPHE = 0x28,
    KC_GRAVE = 0x29,
    KC_LSHIFT = 0x2A,
    KC_BACKSLASH = 0x2B,
    KC_Z = 0x2C,
    KC_X = 0x2D,
    KC_C = 0x2E,
    KC_V = 0x2F,
    KC_B = 0x30,
    KC_N = 0x31,
    KC_M = 0x32,
    KC_COMMA = 0x33,
    KC_PERIOD = 0x34,
    KC_SLASH = 0x35,
    KC_RSHIFT = 0x36,
    KC_MULTIPLY = 0x37,
    KC_LMENU = 0x38,
    KC_SPACE = 0x39,
    KC_CAPITAL = 0x3A,
    KC_F1 = 0x3B,
    KC_F2 = 0x3C,
    KC_F3 = 0x3D,
    KC_F4 = 0x3E,
    KC_F5 = 0x3F,
    KC_F6 = 0x40,
    KC_F7 = 0x41,
    KC_F8 = 0x42,
    KC_F9 = 0x43,
    KC_F10 = 0x44,
    KC_NUMLOCK = 0x45,
    KC_SCROLL = 0x46,
    KC_NUMPAD7 = 0x47,
    KC_NUMPAD8 = 0x48,
    KC_NUMPAD9 = 0x49,
    KC_SUBTRACT = 0x4A,
    KC_NUMPAD4 = 0x4B,
    KC_NUMPAD5 = 0x4C,
    KC_NUMPAD6 = 0x4D,
    KC_ADD = 0x4E,
    KC_NUMPAD1 = 0x4F,
    KC_NUMPAD2 = 0x50,
    KC_NUMPAD3 = 0x51,
    KC_NUMPAD0 = 0x52,
    KC_DECIMAL = 0x53,
    KC_OEM_102 = 0x56,
    KC_F11 = 0x57,
    KC_F12 = 0x58,
    KC_NUMPADENTER = 0x9C,
    KC_RCONTROL = 0x9D,
    KC_DIVIDE = 0xB5,
    KC_SYSRQ = 0xB7,
    KC_RMENU = 0xB8,
    KC_PAUSE = 0xC5,
    KC_HOME = 0xC7,
    KC_UP = 0xC8,
    KC_PGUP = 0xC9,
    KC_LEFT = 0xCB,
    KC_RIGHT = 0xCD,
    KC_END = 0xCF,
    KC_DOWN = 0xD0,
    KC_PGDOWN = 0xD1,
    KC_INSERT = 0xD2,
    KC_DELETE = 0xD3
};

class KeyEvent
{
public:
    KeyEvent(Object* source, KeyCode keyCode, unsigned int character):
        device(source),
        key(keyCode),
        text(character)
    {}

    const Object* device;
    KeyCode key;
    unsigned int text;
};

class KeyListener
{
public:
    virtual ~KeyListener()
    {}

    virtual bool keyPressed(const KeyEvent& arg) = 0;
    virtual bool keyReleased(const KeyEvent& arg) = 0;
};

class Keyboard : public Object
{
public:
    enum TextTranslationMode
    {
        Off,
        Unicode,
        Ascii
    };

    enum Modifier
    {
        Shift = 0x0000001,
        Ctrl = 0x0000010,
        Alt = 0x0000100
    };

    Keyboard();
    ~Keyboard();
    Keyboard(const Keyboard&) = delete;
    Keyboard& operator=(const Keyboard&) = delete;

    void setTextTranslation(TextTranslationMode)
    {}
    void setEventCallback(KeyListener* listener)
    { mListener = listener; }
    bool isKeyDown(KeyCode key) const
    { return mKeysDown.count(key) > 0; }
    bool isModifierDown(Modifier modifier) const;
    void capture() override;

    //! \brief Queues what the browser reported. Called by the event handlers only.
    void queueKey(KeyCode key, unsigned int text, bool pressed);
    //! \brief Queues the release of every key: once the page loses the focus, the browser does
    //! not tell about releases any more.
    void queueReleaseAll();

private:
    struct QueuedKey
    {
        KeyCode mKey;
        unsigned int mText;
        bool mPressed;
    };

    KeyListener* mListener;
    std::deque<QueuedKey> mQueue;
    std::set<KeyCode> mKeysDown;
};

class Axis
{
public:
    Axis():
        abs(0),
        rel(0)
    {}

    int abs;
    int rel;
};

enum MouseButtonID
{
    MB_Left = 0,
    MB_Right,
    MB_Middle,
    MB_Button3,
    MB_Button4,
    MB_Button5,
    MB_Button6,
    MB_Button7
};

class MouseState
{
public:
    MouseState():
        width(50),
        height(50),
        buttons(0)
    {}

    mutable int width;
    mutable int height;
    Axis X;
    Axis Y;
    Axis Z;
    int buttons;
};

class MouseEvent
{
public:
    MouseEvent(Object* source, const MouseState& mouseState):
        device(source),
        state(mouseState)
    {}

    const Object* device;
    const MouseState& state;
};

class MouseListener
{
public:
    virtual ~MouseListener()
    {}

    virtual bool mouseMoved(const MouseEvent& arg) = 0;
    virtual bool mousePressed(const MouseEvent& arg, MouseButtonID id) = 0;
    virtual bool mouseReleased(const MouseEvent& arg, MouseButtonID id) = 0;
};

class Mouse : public Object
{
public:
    explicit Mouse(bool grab);
    ~Mouse();
    Mouse(const Mouse&) = delete;
    Mouse& operator=(const Mouse&) = delete;

    void setEventCallback(MouseListener* listener)
    { mListener = listener; }
    const MouseState& getMouseState() const
    { return mState; }
    void capture() override;

    bool isGrabbing() const
    { return mGrab; }

    //! \brief Queues what the browser reported. Called by the event handlers only.
    void queueMove(int x, int y, int relativeX, int relativeY);
    //! \brief For a captured pointer, whose position has to be worked out
    void queueRelativeMove(int relativeX, int relativeY);
    void queueWheel(int delta);
    void queueButton(MouseButtonID button, bool pressed);

private:
    struct QueuedAction
    {
        enum Kind
        {
            move,
            wheel,
            button
        };

        Kind mKind;
        int mX;
        int mY;
        int mRelativeX;
        int mRelativeY;
        int mWheel;
        MouseButtonID mButton;
        bool mPressed;
    };

    MouseListener* mListener;
    MouseState mState;
    std::deque<QueuedAction> mQueue;
    //! \brief Whether the pointer should stay captured by the page
    bool mGrab;
};

class InputManager
{
public:
    static InputManager* createInputSystem(ParamList& paramList);
    static void destroyInputSystem(InputManager* manager);

    Object* createInputObject(Type type, bool bufferMode);
    void destroyInputObject(Object* object);

private:
    explicit InputManager(bool mouseGrab):
        mMouseGrab(mouseGrab)
    {}

    bool mMouseGrab;
};

} // namespace OIS

#endif // WEB_OIS_H
