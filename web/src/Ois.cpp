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

#include <OIS.h>

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace OIS
{

namespace
{
    const char* const CANVAS = "#canvas";

    //! \brief What the native OIS reports for one notch of the wheel
    const int WHEEL_NOTCH = 120;

    Keyboard* currentKeyboard = nullptr;
    Mouse* currentMouse = nullptr;

    std::map<std::string, KeyCode> buildKeyTable()
    {
        std::map<std::string, KeyCode> table;
        table["Escape"] = KC_ESCAPE;
        table["Digit1"] = KC_1;
        table["Digit2"] = KC_2;
        table["Digit3"] = KC_3;
        table["Digit4"] = KC_4;
        table["Digit5"] = KC_5;
        table["Digit6"] = KC_6;
        table["Digit7"] = KC_7;
        table["Digit8"] = KC_8;
        table["Digit9"] = KC_9;
        table["Digit0"] = KC_0;
        table["Minus"] = KC_MINUS;
        table["Equal"] = KC_EQUALS;
        table["Backspace"] = KC_BACK;
        table["Tab"] = KC_TAB;
        table["KeyQ"] = KC_Q;
        table["KeyW"] = KC_W;
        table["KeyE"] = KC_E;
        table["KeyR"] = KC_R;
        table["KeyT"] = KC_T;
        table["KeyY"] = KC_Y;
        table["KeyU"] = KC_U;
        table["KeyI"] = KC_I;
        table["KeyO"] = KC_O;
        table["KeyP"] = KC_P;
        table["BracketLeft"] = KC_LBRACKET;
        table["BracketRight"] = KC_RBRACKET;
        table["Enter"] = KC_RETURN;
        table["ControlLeft"] = KC_LCONTROL;
        table["KeyA"] = KC_A;
        table["KeyS"] = KC_S;
        table["KeyD"] = KC_D;
        table["KeyF"] = KC_F;
        table["KeyG"] = KC_G;
        table["KeyH"] = KC_H;
        table["KeyJ"] = KC_J;
        table["KeyK"] = KC_K;
        table["KeyL"] = KC_L;
        table["Semicolon"] = KC_SEMICOLON;
        table["Quote"] = KC_APOSTROPHE;
        table["Backquote"] = KC_GRAVE;
        table["ShiftLeft"] = KC_LSHIFT;
        table["Backslash"] = KC_BACKSLASH;
        table["KeyZ"] = KC_Z;
        table["KeyX"] = KC_X;
        table["KeyC"] = KC_C;
        table["KeyV"] = KC_V;
        table["KeyB"] = KC_B;
        table["KeyN"] = KC_N;
        table["KeyM"] = KC_M;
        table["Comma"] = KC_COMMA;
        table["Period"] = KC_PERIOD;
        table["Slash"] = KC_SLASH;
        table["ShiftRight"] = KC_RSHIFT;
        table["NumpadMultiply"] = KC_MULTIPLY;
        table["AltLeft"] = KC_LMENU;
        table["Space"] = KC_SPACE;
        table["CapsLock"] = KC_CAPITAL;
        table["F1"] = KC_F1;
        table["F2"] = KC_F2;
        table["F3"] = KC_F3;
        table["F4"] = KC_F4;
        table["F5"] = KC_F5;
        table["F6"] = KC_F6;
        table["F7"] = KC_F7;
        table["F8"] = KC_F8;
        table["F9"] = KC_F9;
        table["F10"] = KC_F10;
        table["F11"] = KC_F11;
        table["F12"] = KC_F12;
        table["NumLock"] = KC_NUMLOCK;
        table["ScrollLock"] = KC_SCROLL;
        table["Numpad0"] = KC_NUMPAD0;
        table["Numpad1"] = KC_NUMPAD1;
        table["Numpad2"] = KC_NUMPAD2;
        table["Numpad3"] = KC_NUMPAD3;
        table["Numpad4"] = KC_NUMPAD4;
        table["Numpad5"] = KC_NUMPAD5;
        table["Numpad6"] = KC_NUMPAD6;
        table["Numpad7"] = KC_NUMPAD7;
        table["Numpad8"] = KC_NUMPAD8;
        table["Numpad9"] = KC_NUMPAD9;
        table["NumpadSubtract"] = KC_SUBTRACT;
        table["NumpadAdd"] = KC_ADD;
        table["NumpadDecimal"] = KC_DECIMAL;
        table["NumpadEnter"] = KC_NUMPADENTER;
        table["NumpadDivide"] = KC_DIVIDE;
        table["IntlBackslash"] = KC_OEM_102;
        table["ControlRight"] = KC_RCONTROL;
        table["PrintScreen"] = KC_SYSRQ;
        table["AltRight"] = KC_RMENU;
        table["Pause"] = KC_PAUSE;
        table["Home"] = KC_HOME;
        table["ArrowUp"] = KC_UP;
        table["PageUp"] = KC_PGUP;
        table["ArrowLeft"] = KC_LEFT;
        table["ArrowRight"] = KC_RIGHT;
        table["End"] = KC_END;
        table["ArrowDown"] = KC_DOWN;
        table["PageDown"] = KC_PGDOWN;
        table["Insert"] = KC_INSERT;
        table["Delete"] = KC_DELETE;
        return table;
    }

    KeyCode toKeyCode(const std::string& code)
    {
        static const std::map<std::string, KeyCode> table = buildKeyTable();
        std::map<std::string, KeyCode>::const_iterator it = table.find(code);
        return (it == table.end()) ? KC_UNASSIGNED : it->second;
    }

    //! \brief The code point the key types, or 0. The browser gives either one character or the
    //! name of the key, such as "Enter".
    unsigned int toText(const std::string& key)
    {
        if(key.empty())
            return 0;

        const unsigned char first = static_cast<unsigned char>(key[0]);
        std::size_t length = 1;
        unsigned int codePoint = first;
        if(first >= 0xF0)
        {
            length = 4;
            codePoint = first & 0x07;
        }
        else if(first >= 0xE0)
        {
            length = 3;
            codePoint = first & 0x0F;
        }
        else if(first >= 0xC0)
        {
            length = 2;
            codePoint = first & 0x1F;
        }

        if(key.size() != length)
            return 0;

        for(std::size_t i = 1; i < length; ++i)
            codePoint = (codePoint << 6) | (static_cast<unsigned char>(key[i]) & 0x3F);

        return codePoint;
    }

    //! \brief How many pixels of the canvas there are for one of the page
    void getCanvasScale(double& scaleX, double& scaleY)
    {
        int width = 0;
        int height = 0;
        double cssWidth = 0.0;
        double cssHeight = 0.0;
        emscripten_get_canvas_element_size(CANVAS, &width, &height);
        emscripten_get_element_css_size(CANVAS, &cssWidth, &cssHeight);
        scaleX = (cssWidth > 0.0) ? width / cssWidth : 1.0;
        scaleY = (cssHeight > 0.0) ? height / cssHeight : 1.0;
    }

    //! \brief The buttons are numbered left, middle, right by the browser
    MouseButtonID toMouseButton(unsigned short button)
    {
        switch(button)
        {
            case 0:
                return MB_Left;
            case 1:
                return MB_Middle;
            case 2:
                return MB_Right;
            default:
                return static_cast<MouseButtonID>(std::min<int>(button, MB_Button7));
        }
    }

    //! \brief The browser keeps its own shortcuts, such as Ctrl+T or Ctrl+R, but the keys the
    //! game uses must not scroll the page or open the help or the search bar.
    bool isLeftToBrowser(const EmscriptenKeyboardEvent& event)
    {
        return event.metaKey || (event.ctrlKey && ((toKeyCode(event.code) == KC_R)
            || (toKeyCode(event.code) == KC_T) || (toKeyCode(event.code) == KC_W)));
    }

    bool onKey(int eventType, const EmscriptenKeyboardEvent* event, void*)
    {
        if((currentKeyboard == nullptr) || isLeftToBrowser(*event))
            return false;

        const KeyCode key = toKeyCode(event->code);
        const bool pressed = (eventType == EMSCRIPTEN_EVENT_KEYDOWN);
        unsigned int text = toText(event->key);
        // Like the native OIS, which gets the control characters from the system
        if(key == KC_BACK)
            text = 8;
        else if((key == KC_RETURN) || (key == KC_NUMPADENTER))
            text = 13;

        currentKeyboard->queueKey(key, text, pressed);
        return true;
    }

    bool onBlur(int, const EmscriptenFocusEvent*, void*)
    {
        if(currentKeyboard != nullptr)
            currentKeyboard->queueReleaseAll();

        return false;
    }

    bool onMouseMove(int, const EmscriptenMouseEvent* event, void*)
    {
        if(currentMouse == nullptr)
            return false;

        double scaleX;
        double scaleY;
        getCanvasScale(scaleX, scaleY);
        const int relativeX = static_cast<int>(std::lround(event->movementX * scaleX));
        const int relativeY = static_cast<int>(std::lround(event->movementY * scaleY));

        EmscriptenPointerlockChangeEvent lock;
        if((emscripten_get_pointerlock_status(&lock) == EMSCRIPTEN_RESULT_SUCCESS) && lock.isActive)
        {
            // The browser only tells about the movement of a captured pointer
            currentMouse->queueRelativeMove(relativeX, relativeY);
            return true;
        }

        currentMouse->queueMove(static_cast<int>(event->targetX * scaleX),
            static_cast<int>(event->targetY * scaleY), relativeX, relativeY);
        return true;
    }

    bool onMouseButton(int eventType, const EmscriptenMouseEvent* event, void* userData)
    {
        if(currentMouse == nullptr)
            return false;

        const bool pressed = (eventType == EMSCRIPTEN_EVENT_MOUSEDOWN);
        if(pressed)
        {
            // The first click may come before any movement
            onMouseMove(eventType, event, userData);
            // Browsers only allow capturing the pointer in reaction to the user
            if(currentMouse->isGrabbing())
                emscripten_request_pointerlock(CANVAS, true);
        }

        currentMouse->queueButton(toMouseButton(event->button), pressed);
        // Letting the browser handle the press as well is what gives the focus to the page
        return false;
    }

    bool onWheel(int, const EmscriptenWheelEvent* event, void*)
    {
        if((currentMouse == nullptr) || (event->deltaY == 0.0))
            return false;

        // The distance depends on the browser, the system and the device: only keep the direction
        currentMouse->queueWheel(event->deltaY < 0.0 ? WHEEL_NOTCH : -WHEEL_NOTCH);
        return true;
    }

    void registerEventHandlers()
    {
        static bool isRegistered = false;
        if(isRegistered)
            return;

        isRegistered = true;
        emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, onKey);
        emscripten_set_keyup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, onKey);
        emscripten_set_blur_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, onBlur);
        emscripten_set_mousemove_callback(CANVAS, nullptr, true, onMouseMove);
        emscripten_set_mousedown_callback(CANVAS, nullptr, true, onMouseButton);
        // On the window, so that a button released outside of the canvas is noticed
        emscripten_set_mouseup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, onMouseButton);
        emscripten_set_wheel_callback(CANVAS, nullptr, true, onWheel);
    }
}

// Keyboard

Keyboard::Keyboard():
    mListener(nullptr)
{
    currentKeyboard = this;
}

Keyboard::~Keyboard()
{
    if(currentKeyboard == this)
        currentKeyboard = nullptr;
}

bool Keyboard::isModifierDown(Modifier modifier) const
{
    switch(modifier)
    {
        case Shift:
            return isKeyDown(KC_LSHIFT) || isKeyDown(KC_RSHIFT);
        case Ctrl:
            return isKeyDown(KC_LCONTROL) || isKeyDown(KC_RCONTROL);
        case Alt:
            return isKeyDown(KC_LMENU) || isKeyDown(KC_RMENU);
        default:
            return false;
    }
}

void Keyboard::queueKey(KeyCode key, unsigned int text, bool pressed)
{
    QueuedKey queued;
    queued.mKey = key;
    queued.mText = text;
    queued.mPressed = pressed;
    mQueue.push_back(queued);
}

void Keyboard::queueReleaseAll()
{
    std::set<KeyCode> pressedKeys = mKeysDown;
    // Some keys may still be waiting for the next capture()
    for(const QueuedKey& queued : mQueue)
    {
        if(queued.mPressed)
            pressedKeys.insert(queued.mKey);
        else
            pressedKeys.erase(queued.mKey);
    }

    for(KeyCode key : pressedKeys)
        queueKey(key, 0, false);
}

void Keyboard::capture()
{
    // The listener may change while the events are handled, when a key opens another menu
    while(!mQueue.empty())
    {
        const QueuedKey queued = mQueue.front();
        mQueue.pop_front();

        if(queued.mPressed)
            mKeysDown.insert(queued.mKey);
        else
            mKeysDown.erase(queued.mKey);

        if(mListener == nullptr)
            continue;

        const KeyEvent event(this, queued.mKey, queued.mText);
        if(queued.mPressed)
            mListener->keyPressed(event);
        else
            mListener->keyReleased(event);
    }
}

// Mouse

Mouse::Mouse(bool grab):
    mListener(nullptr),
    mGrab(grab)
{
    currentMouse = this;
    // Works when the grab follows a click or a key, as when possessing a creature. If the
    // browser refuses, the next click captures the pointer, see onMouseButton().
    if(mGrab)
        emscripten_request_pointerlock(CANVAS, true);
}

Mouse::~Mouse()
{
    if(mGrab)
        emscripten_exit_pointerlock();

    if(currentMouse == this)
        currentMouse = nullptr;
}

void Mouse::queueMove(int x, int y, int relativeX, int relativeY)
{
    // A mouse can report many more movements than there are frames
    if(!mQueue.empty() && (mQueue.back().mKind == QueuedAction::move))
    {
        mQueue.back().mX = x;
        mQueue.back().mY = y;
        mQueue.back().mRelativeX += relativeX;
        mQueue.back().mRelativeY += relativeY;
        return;
    }

    QueuedAction action = QueuedAction();
    action.mKind = QueuedAction::move;
    action.mX = x;
    action.mY = y;
    action.mRelativeX = relativeX;
    action.mRelativeY = relativeY;
    mQueue.push_back(action);
}

void Mouse::queueRelativeMove(int relativeX, int relativeY)
{
    // Follow what is still in the queue
    int x = mState.X.abs;
    int y = mState.Y.abs;
    for(const QueuedAction& action : mQueue)
    {
        if(action.mKind != QueuedAction::move)
            continue;

        x = action.mX;
        y = action.mY;
    }

    queueMove(std::max(0, std::min(mState.width, x + relativeX)),
        std::max(0, std::min(mState.height, y + relativeY)), relativeX, relativeY);
}

void Mouse::queueWheel(int delta)
{
    // A touchpad reports a stream of small steps: handle at most one per frame
    if(!mQueue.empty() && (mQueue.back().mKind == QueuedAction::wheel))
    {
        mQueue.back().mWheel = delta;
        return;
    }

    QueuedAction action = QueuedAction();
    action.mKind = QueuedAction::wheel;
    action.mWheel = delta;
    mQueue.push_back(action);
}

void Mouse::queueButton(MouseButtonID button, bool pressed)
{
    QueuedAction action = QueuedAction();
    action.mKind = QueuedAction::button;
    action.mButton = button;
    action.mPressed = pressed;
    mQueue.push_back(action);
}

void Mouse::capture()
{
    while(!mQueue.empty())
    {
        const QueuedAction action = mQueue.front();
        mQueue.pop_front();

        mState.X.rel = 0;
        mState.Y.rel = 0;
        mState.Z.rel = 0;

        switch(action.mKind)
        {
            case QueuedAction::move:
            {
                mState.X.rel = action.mRelativeX;
                mState.Y.rel = action.mRelativeY;
                mState.X.abs = std::max(0, std::min(mState.width, action.mX));
                mState.Y.abs = std::max(0, std::min(mState.height, action.mY));
                if(mListener != nullptr)
                    mListener->mouseMoved(MouseEvent(this, mState));
                break;
            }
            case QueuedAction::wheel:
            {
                mState.Z.rel = action.mWheel;
                mState.Z.abs += action.mWheel;
                if(mListener != nullptr)
                    mListener->mouseMoved(MouseEvent(this, mState));
                break;
            }
            case QueuedAction::button:
            {
                const int mask = 1 << action.mButton;
                // The release of a button pressed outside of the canvas is not for the game
                if(!action.mPressed && ((mState.buttons & mask) == 0))
                    break;

                mState.buttons = action.mPressed ? (mState.buttons | mask) : (mState.buttons & ~mask);
                if(mListener == nullptr)
                    break;

                if(action.mPressed)
                    mListener->mousePressed(MouseEvent(this, mState), action.mButton);
                else
                    mListener->mouseReleased(MouseEvent(this, mState), action.mButton);
                break;
            }
            default:
                break;
        }
    }

    mState.X.rel = 0;
    mState.Y.rel = 0;
    mState.Z.rel = 0;
}

// InputManager

InputManager* InputManager::createInputSystem(ParamList& paramList)
{
    registerEventHandlers();
    ParamList::const_iterator it = paramList.find("web_mouse_grab");
    return new InputManager((it != paramList.end()) && (it->second == "true"));
}

void InputManager::destroyInputSystem(InputManager* manager)
{
    delete manager;
}

Object* InputManager::createInputObject(Type type, bool)
{
    if(type == OISKeyboard)
        return new Keyboard();

    return new Mouse(mMouseGrab);
}

void InputManager::destroyInputObject(Object* object)
{
    delete object;
}

} // namespace OIS
