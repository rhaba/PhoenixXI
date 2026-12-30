#pragma once
#include <cstddef>
#include <cstdint>

/**
 * Finding the client's chat colour table: 8-byte entries, id then packed colour, up to an id of 0.
 * The lookup function names it twice: the first entry's id as it starts, and the next entry's in its loop.
 */
namespace farplaneui::chatpalette
{
    // mov al,[table] / xor ecx,ecx / test al,al / je ... : the whole lookup, the table's address at +1.
    inline constexpr char kColorLookup[] = "A0????????33C984C0741A0FBF54240425FF0000003BC274128A04CD????????4184C075EBB880808080C3";
    // The same from its first je, 9 bytes in: what is left when another plugin has hooked the start.
    inline constexpr char kColorLoop[]   = "741A0FBF54240425FF0000003BC274128A04CD????????4184C075EBB880808080C3";
    // mov al,[ecx*8+table+8]: the operand in kColorLoop, one entry past the table's start.
    inline constexpr std::size_t kLoopOperand   = 19;
    inline constexpr std::uint32_t kEntryBytes  = 8;
} // namespace farplaneui::chatpalette
