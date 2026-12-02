#pragma once

#include <array>

namespace cocos2d
{
    class CCEGLViewProtocol;
}

namespace touch
{
    constexpr std::size_t MAX = 5;

    template <std::size_t N = MAX>
    struct Events
    {
        std::array<int, N> id;
        std::array<float, N> x;
        std::array<float, N> y;

        constexpr auto size() const { return N; }
    };

    using Func = void (cocos2d::CCEGLViewProtocol::*)(int, int*, float*, float*, double);
}