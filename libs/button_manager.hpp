#pragma once

#include <cstddef>
#include <iostream>
#include <vector>

#include "properties_classes.hpp" // Color3

using ButtonAction = void (*)();

struct Button
{
    size_t id {};

    int x {};
    int y {};
    int width {};
    int height {};

    Color3 color {255, 255, 255};

    ButtonAction onClick {nullptr}; // nullptr = button does nothing

    void changePos(int xIn, int yIn)
    {
        x = xIn;
        y = yIn;
    }

    // true if the point (px, py) is inside this button
    bool contains(int px, int py) const
    {
        return px >= x && px < x + width &&
               py >= y && py < y + height;
    }
};

inline std::vector<Button> buttonArray {};

inline const std::vector<Button>& getButtons()
{
    return buttonArray;
}

inline size_t addButton(int x, int y, int width, int height,
                             Color3 color, ButtonAction action)
{
    Button button {};
    button.id = buttonArray.size();
    button.x = x;
    button.y = y;
    button.width = width;
    button.height = height;
    button.color = color;
    button.onClick = action;

    buttonArray.push_back(button);
    return button.id;
}

inline const Button* findButtonAt(int px, int py)
{
    for (auto it = buttonArray.rbegin(); it != buttonArray.rend(); it++)
    {
        if (it->contains(px, py))
        {
            return &*it;
        }
    }
    return nullptr;
}

inline bool clickButtonAt(int px, int py)
{
    const Button* button = findButtonAt(px, py);
    if (!button)
    {
        return false;
    }

    const ButtonAction action = button->onClick;
    if (action)
    {
        action();
    }
    return true;
}

inline void buttonPrint()
{
    std::cout << "Button was clicked" << std::endl;
}