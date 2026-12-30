// FarplaneUI - whether what the game hands its name-drawing call is what we take it for (pure, tested headless by
// tools/test_askedname.cpp). A client update can move an entity's data without changing the call itself: then nothing here
// fits any more, and the name goes back to the game instead of being drawn wrong.
#pragma once

#include <cstddef>
#include <cstdint>

namespace farplaneui::askedname
{
    inline constexpr uintptr_t kActorEntity = 0x70, kEntityIndex = 0x74;
    inline constexpr uint32_t kEntityCount = 0x900;
    inline constexpr size_t kTextBytes     = 36; // the most the game draws
    inline constexpr float kFarthest       = 20000.0f; // no zone is this wide

    // The index of the entity `actor` belongs to, by the game's own table of entities; 0 if it isn't in there.
    // `memory.U32(address)` gives 0 for what can't be read. `entities.At(index)` and `.ActorOf(index)` are the table.
    template <typename Memory, typename Entities>
    [[nodiscard]] auto IndexOf(const Memory& memory, const Entities& entities, uintptr_t actor) -> uint16_t
    {
        const uintptr_t entity = actor != 0 ? memory.U32(actor + kActorEntity) : 0;
        const uintptr_t index  = entity != 0 ? memory.U32(entity + kEntityIndex) : 0;
        if (index == 0 || index >= kEntityCount || entities.At(static_cast<uint16_t>(index)) != entity ||
            entities.ActorOf(static_cast<uint16_t>(index)) != actor)
            return 0;
        return static_cast<uint16_t>(index);
    }

    // A place in the scene. False for NaN too.
    [[nodiscard]] constexpr auto IsPlace(float x, float y, float z) -> bool
    {
        const auto in = [](float v) { return v > -kFarthest && v < kFarthest; };
        return in(x) && in(y) && in(z);
    }

    // A name: something in it, and no control bytes.
    [[nodiscard]] constexpr auto IsText(const char* s) -> bool
    {
        if (s[0] == '\0')
            return false;
        for (size_t i = 0; i < kTextBytes && s[i] != '\0'; ++i)
            if (static_cast<unsigned char>(s[i]) < 0x20 || s[i] == 0x7F)
                return false;
        return true;
    }
} // namespace farplaneui::askedname
