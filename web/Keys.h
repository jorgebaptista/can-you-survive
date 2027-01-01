#pragma once

// Letters and digits use ASCII. The browser maps named keys in controls.js.
namespace gfx {
struct Keyboard {
    enum Key : int {
        Enter = 13, Escape = 27, Space = 32, Left = 37, Up, Right, Down,
        Num1 = '1', Num6 = '6',
        A = 'A', D = 'D', E = 'E', F = 'F', M = 'M', Q = 'Q', R = 'R', S = 'S', W = 'W',
        KeyCount = 128
    };
};
}
extern "C" void toggleScreen();
