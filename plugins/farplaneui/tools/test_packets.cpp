// Tests for src/packets.hpp: each packet's fields come from the right bytes, and a packet too short for its fields is
// read as nothing.
#include "packets.hpp"

#include <cstdio>
#include <vector>

namespace
{
    using namespace farplaneui;
    namespace pk = packets;

    int failures = 0;
    void Check(bool ok, const char* what)
    {
        if (ok)
            return;
        ++failures;
        std::printf("FAIL: %s\n", what);
    }

    // Every byte is its own offset (from 0x100 on, the low byte), so a field's value says where it was read.
    auto Ramp(uint32_t size) -> std::vector<uint8_t>
    {
        std::vector<uint8_t> p(size);
        for (uint32_t i = 0; i < size; ++i)
            p[i] = static_cast<uint8_t>(i);
        return p;
    }
    constexpr auto At8(uint32_t o) -> uint32_t { return o; }
    constexpr auto At16(uint32_t o) -> uint32_t { return o | ((o + 1) << 8); }
    constexpr auto At32(uint32_t o) -> uint32_t { return At16(o) | (At16(o + 2) << 16); }

    // Reads a T from a packet of `size` bytes, and nothing from one a byte shorter.
    template <typename T>
    auto Read(uint16_t id, uint32_t size, const char* name) -> T
    {
        const auto bytes = Ramp(size);
        const pk::Packet whole(id, size, bytes.data()), cut(id, size - 1, bytes.data()), none(id, size, nullptr);
        Check(cut.As<T>() == nullptr, name);
        Check(none.As<T>() == nullptr, name);
        const T* t = whole.As<T>();
        Check(t != nullptr, name);
        return t != nullptr ? *t : T{};
    }
} // namespace

int main()
{
    {
        const auto m = Read<pk::BattleMessage>(0x029, 0x1A, "battle message");
        Check(m.actor == At32(0x04) && m.target == At32(0x08) && m.param == At32(0x0C) && m.value == At32(0x10), "battle message: who and numbers");
        Check(m.targetIndex == At16(0x16) && m.message == At16(0x18), "battle message: index and message");
        auto b = Ramp(0x1A);
        b[0x19] |= 0x80;
        const pk::Packet top(0x029, 0x1A, b.data());
        Check(top.As<pk::BattleMessage>()->message == At16(0x18) && top.As<pk::BattleMessage>()->rawMessage == (At16(0x18) | 0x8000), "battle message: the top bit");
    }
    {
        const auto p = Read<pk::PointsMessage>(0x02D, 0x1A, "points");
        Check(p.who == At32(0x04) && p.value == At32(0x10) && p.chain == At32(0x14) && p.message == At16(0x18) % 1024, "points: fields");
    }
    {
        const auto i = Read<pk::PoolItem>(0x0D2, 0x1C, "pool item");
        Check(i.from == At32(0x08) && i.count == At32(0x0C) && i.item == At16(0x10) && i.fromIndex == At16(0x12), "pool item: what and from where");
        Check(i.slot == At8(0x14) && i.resent && i.stamp == At32(0x18) && i.Any(), "pool item: slot, resent, time");
        Check(!pk::PoolItem{}.Any(), "pool item: none");
        Check(!i.JustDropped(), "pool item: sent again after zoning, not a new drop");
        auto fresh = i;
        fresh.resent = false;
        Check(fresh.JustDropped(), "pool item: a new drop");
        fresh.item = 0;
        Check(!fresh.JustDropped(), "pool item: an empty place");
        fresh.item = 0xFFFF;
        Check(!fresh.JustDropped(), "pool item: gil's place");
    }
    {
        const auto m = Read<pk::PartyMember>(0x0DD, 0x1A, "party list");
        Check(m.who == At32(0x04) && m.hp == At32(0x08) && m.index == At16(0x18), "party list: who, health, index");
        const auto h = Read<pk::PartyMember>(0x0DF, 0x16, "party health");
        Check(h.who == At32(0x04) && h.hp == At32(0x08) && h.index == At16(0x14), "party health: who, health, index");
    }
    {
        const auto l = Read<pk::PoolLot>(0x0D3, 0x16, "pool lot");
        Check(l.lot == At16(0x0E) && l.slot == At8(0x14) && l.state == At8(0x15) && l.winner[0] == '\0', "pool lot: fields, no winner in a short one");
        auto b = Ramp(0x26);
        std::memset(b.data() + 0x16, 'A', 16); // a name that fills its space has no end mark
        const pk::Packet full(0x0D3, 0x26, b.data());
        Check(std::string(full.As<pk::PoolLot>()->winner) == std::string(16, 'A'), "pool lot: the longest name");
    }
    {
        const auto e = Read<pk::EventStart>(0x032, 0x0E, "event");
        Check(e.npc == At32(0x04) && e.zone == At16(0x0A) && e.event == At16(0x0C) && !e.numbered, "event: fields");
        const auto n = Read<pk::EventStart>(0x034, 0x2E, "event with numbers");
        Check(n.npc == At32(0x04) && n.zone == At16(0x2A) && n.event == At16(0x2C) && n.sequence == At16(0x02) && n.numbered, "event with numbers: fields");
        Check(n.numbers[0] == At32(0x08) && n.numbers[1] == At32(0x0C) && n.numbers[2] == At32(0x10), "event with numbers: the numbers");
    }
    {
        const auto t = Read<pk::TalkMessage>(0x027, 0x18, "talk with an item");
        Check(t.id == 0x027 && t.who == At32(0x04) && t.message == At16(0x0A) % 0x8000 && t.item == At32(0x10) && t.quantity == At32(0x14), "talk with an item: fields");
        for (const uint16_t id : {uint16_t{0x036}, uint16_t{0x043}})
        {
            const auto o = Read<pk::TalkMessage>(id, 0x0C, "talk");
            Check(o.id == id && o.who == At32(0x04) && o.message == At16(0x0A) % 0x8000 && o.item == 0, "talk: fields");
        }
        const auto z = Read<pk::ZoneText>(0x02A, 0x1C, "zone text");
        Check(z.who == At32(0x04) && z.param == At32(0x08) && z.message == At16(0x1A) % 0x8000, "zone text: fields");
    }
    {
        const auto q = Read<pk::QuestLog>(0x056, 0x26, "quest log");
        Check(q.page == At16(0x24) && q.bits[0] == 0x04 && q.bits[31] == 0x23, "quest log: page and bits");
        const auto s = Read<pk::PlayerStatus>(0x037, 0x31, "status");
        Check(s.who == At32(0x24) && s.animation == 0x30, "status: fields");
        Check(Read<pk::Dig>(0x02F, 0x08, "dig").who == At32(0x04), "dig: who");
        Check(Read<pk::Released>(0x052, 0x08, "released").kind == At32(0x04), "released: kind");
        Check(Read<pk::Weather>(0x057, 0x0A, "weather").weather == static_cast<int>(At16(0x08)), "weather");
        const auto b = Read<pk::BagsSent>(0x01D, 0x06, "bags sent");
        Check(b.flag == 0x04 && b.bag == 0x05, "bags sent: fields");
    }
    {
        auto b = Ramp(0x07);
        b[0x06] = 0xFF;
        const pk::Packet scan(0x0F4, 0x07, b.data()), cut(0x0F4, 0x06, b.data());
        Check(scan.As<pk::Widescan>() != nullptr && scan.As<pk::Widescan>()->index == At16(0x04) && scan.As<pk::Widescan>()->level == -1, "widescan: index, signed level");
        Check(cut.As<pk::Widescan>() == nullptr, "widescan: cut short");
    }
    {
        // Zoning counts at any length: panels must forget the old zone even if the rest can't be read.
        const auto b = Ramp(0x6A);
        const pk::Packet in(0x00A, 0x6A, b.data()), cut(0x00A, 4, b.data()), out(0x00B, 0, nullptr), other(0x029, 0x6A, b.data());
        Check(in.Zoning() && in.As<pk::ZoneIn>()->weather == static_cast<int>(At16(0x68)), "zone in: weather");
        Check(cut.Zoning() && cut.As<pk::ZoneIn>()->weather == -1, "zone in: cut short, no weather");
        Check(out.Zoning() && !other.Zoning(), "zone out, and not zoning");
    }
    {
        auto b = Ramp(0x1C);
        b[0x04] = 3;
        std::memcpy(b.data() + 0x08, "Friend\0", 7);
        std::memcpy(b.data() + 0x17, "hi\0", 3);
        const pk::Packet tell(0x017, 0x1C, b.data());
        Check(tell.As<pk::Tell>() != nullptr && tell.As<pk::Tell>()->from == "Friend" && tell.As<pk::Tell>()->text == "hi", "tell: who and what");
        b[0x04] = 0;
        const pk::Packet say(0x017, 0x1C, b.data());
        Check(say.As<pk::Tell>() == nullptr, "say is not a tell");
    }
    {
        // No id reads past the end, whatever the length (a checked build would stop here).
        for (uint32_t size = 0; size < 0x70; ++size)
        {
            const std::vector<uint8_t> b = Ramp(size);
            for (uint32_t id = 0; id < 0x200; ++id)
                (void)pk::Packet(static_cast<uint16_t>(id), size, b.data());
        }
        const auto b = Ramp(0x40);
        const pk::Packet unknown(0x1FF, 0x40, b.data());
        Check(unknown.As<pk::BattleMessage>() == nullptr && unknown.id == 0x1FF && unknown.RawSize() == 0x40 && unknown.RawData() == b.data(), "unknown: only the bytes");
    }
    std::printf(failures == 0 ? "All passed\n" : "%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
