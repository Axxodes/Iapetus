#pragma once

enum Key
{
    UNKNOWN = 0, // all other keys

    Backspace = 8,
    Tab,
    Enter = 13,

    Esc = 27, 

    Space = 32,

    A = 65,B,C,D,E,F,G,
    H,I,J,K,
    L,M,N,O,P,
    Q,R,S,T,U,V,W,
    X,Y,Z,


    Shift = 16, // both shift keys
    LShift = 160, // ONLY left shift key
    RShift, // ONLY right shift key
};

inline Key processKeyInput(WPARAM wParam)
{
    switch (wParam) 
    {
        case A:
        {
            return Key::A;
        }
        case B:
        {
            return Key::B;
        }
        case C:
        {
            return Key::C;
        }
        case D:
        {
            return Key::D;
        }
        case E:
        {
            return Key::E;
        }
        case F:
        {
            return Key::F;
        }
        case G:
        {
            return Key::G;
        }
        case H:
        {
            return Key::H;
        }
        case I:
        {
            return Key::I;
        }
        case J:
        {
            return Key::J;
        }
        case K:
        {
            return Key::K;
        }
        case L:
        {
            return Key::L;
        }
        case M:
        {
            return Key::M;
        }
        case N:
        {
            return Key::N;
        }
        case O:
        {
            return Key::O;
        }
        case P:
        {
            return Key::P;
        }
        case Q:
        {
            return Key::Q;
        }
        case R:
        {
            return Key::R;
        }
        case S:
        {
            return Key::S;
        }
        case T:
        {
            return Key::T;
        }
        case U:
        {
            return Key::U;
        }
        case V:
        {
            return Key::V;
        }
        case W:
        {
            return Key::W;
        }
        case X:
        {
            return Key::X;
        }
        case Y:
        {
            return Key::Y;
        }
        case Z:
        {
            return Key::Z;
        }


        case VK_SPACE:
        {
            return Key::Space;
        }

        case VK_RETURN:
        {
            return Key::Enter;
        }
        case VK_BACK:
        {
            return Key::Backspace;
        }
        case VK_TAB:
        {
            return Key::Tab;
        }


        case VK_SHIFT:
        {
            return Key::Shift;
        }
        case VK_LSHIFT:
        {
            return Key::LShift;
        }
        case VK_RSHIFT:
        {
            return Key::RShift;
        }


        case VK_ESCAPE:
        {
            return Key::Esc;
        }
    }
    return Key::UNKNOWN;
}

enum KeyState
{
    KeyReleased = 1,
    KeyDown,
};

struct KeyEvent
{
    Key key;
    KeyState keyState;
};

// use case example:
// KeyEvent{Key.A,KeyPressed}

enum MouseButton
{
    OTHER = 0, // extra buttons

    Left = 1,
    Right,
    Middle,
};

enum MouseButtonState
{
    MouseButtonReleased = 1,
    MouseButtonDown,
};

struct MouseButtonEvent
{
    MouseButton mouseButton;
    MouseButtonState mouseButtonState;
};

// use case example:
// MouseButtonEvent{MouseButton.Left,MouseButtonPressed}

using InputEventAction = void (*)();

struct InputEvent
{
    std::variant<MouseButtonEvent,KeyEvent> extraInfo;
    InputEventAction eventAction;
};

struct InputDispatcher
{
    std::vector<InputEvent> callbacks;

    void loop_over(WPARAM wParam, KeyState state) // preserved for inner game engine functionality: when compiling a game, check that this isnt used in user scripts
    {
        bool foundCallback {false};
        Key key = processKeyInput(wParam);

        for(size_t i{0};i<callbacks.size();i++)
        {
            const KeyEvent* keyEvent = std::get_if<KeyEvent>(&callbacks[i].extraInfo);
            if(keyEvent != nullptr)
            {
                if(keyEvent->key == key && keyEvent->keyState == state)
                {
                    callbacks[i].eventAction();
                    foundCallback = true;
                }
            }
        }

        if(foundCallback)
        {
            returnFrame();
        }
    }

    void loop_over(MouseButton input,MouseButtonState state) // preserved for inner game engine functionality: when compiling a game, check that this isnt used in user scripts
    {
        bool foundCallback {false};

        for(size_t i{0};i<callbacks.size();i++)
        {
            const MouseButtonEvent* mouseButtonEvent = std::get_if<MouseButtonEvent>(&callbacks[i].extraInfo);
            if(mouseButtonEvent != nullptr)
            {
                if(mouseButtonEvent->mouseButton == input && mouseButtonEvent->mouseButtonState == state)
                {
                    callbacks[i].eventAction();
                    foundCallback = true;
                }
            }
        }

        if(foundCallback)
        {
            returnFrame();
        }
    }

    int Connect(InputEvent event)
    {
        // add checking for invalid events later

        callbacks.push_back(event);
        return 0;
    }
};

// use case example:
// KeyEvent pressedA {Key.A,KeyPressed,foo()};
// inputDispatcher.Connect(pressedA);

// make it so other sub-processes 'send their mail'(give it a function) to this input handler,
// and then have this input handler 'shred the mail'(execute it) to that sub-process