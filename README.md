# Human Qt KWin

A lightweight, native Human-style window decoration for KDE Plasma 6.

## Features

- Classic Human gradients and beveled window frames
- Traditional titlebar buttons
- Active and inactive window appearances
- Native KDE colour scheme integration
- Window shadows
- Native KDecoration3 integration

## Dependencies

- C++20
- CMake
- Extra CMake Modules 6
- Qt 6
- KDE Frameworks 6 CoreAddons
- KDecoration3

## Build and install

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
    cmake --build build -j "$(nproc)"
    sudo cmake --install build

Select Human Qt under System Settings > Colors & Themes > Window Decorations.

## Credits

Human rendering derived from Grassy.
Box shadow rendering derived from KDE Breeze.
Original copyright and licensing declarations are retained.

## License

GPL-3.0-only.
