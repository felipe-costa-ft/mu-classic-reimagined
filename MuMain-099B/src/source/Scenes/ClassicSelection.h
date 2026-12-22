#pragma once

#include "Core/Globals/_TextureIndex.h"

namespace ClassicSelection
{
    enum Texture
    {
        ForestLeft = BITMAP_TEMP, ForestRight, FloorLeft, FloorRight, Moon, Mist, Earth, Grass,
        Border, KnightTop, KnightBottom, Guardian, NewPanel, NewGlow, OkPanel, OkGlow,
        DeletePanel, DeleteGlow, End
    };
    static_assert(End <= BITMAP_TEMP_END);
    bool Enabled();
    void Release();
}
