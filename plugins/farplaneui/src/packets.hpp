#pragma once
// The one place that knows how the server's packets are laid out. FarplaneUI reads each packet once, as it arrives
// (plugin::HandleIncomingPacket), and panels get the result:
//
//   if (const auto* m = in.As<packets::BattleMessage>(); m != nullptr && m->actor == me) ...
//
// A packet nobody here knows, or one shorter than its fields need, has no body: every As gives nullptr. To use a new
// one, add its struct, its line in Read, and a check in tools/test_packets.cpp; don't read bytes in a panel
// (tools/test_sharedlookups.cpp fails if one does). Combat actions (0x028) are in action.hpp, through Context::action.
// Headless: tools/test_packets.cpp includes this without Ashita.

#include "tellpacket.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <variant>

namespace farplaneui::packets
{
    constexpr uint16_t kZoneIn = 0x00A,
                       kZoneOut = 0x00B,
                       kChat = 0x017,
                       kBagsSent = 0x01D,
                       kTradeAnswer = 0x022,
                       kTalkItem = 0x027,
                       kAction = 0x028,
                       kBattleMessage = 0x029,
                       kZoneText = 0x02A,
                       kPoints = 0x02D,
                       kDig = 0x02F,
                       kEvent = 0x032,
                       kEventNumbers = 0x034,
                       kTalk = 0x036,
                       kPlayerStatus = 0x037,
                       kTalkAlso = 0x043,
                       kReleased = 0x052,
                       kQuestLog = 0x056,
                       kWeather = 0x057,
                       kPoolItem = 0x0D2,
                       kPoolLot = 0x0D3,
                       kPartyList = 0x0DD,
                       kPartyHealth = 0x0DF,
                       kWidescan = 0x0F4;

    struct ZoneIn // 0x00A: also at login. Bags and the treasure pool are sent again after it.
    {
        int weather{-1}; // -1: not in this packet
    };
    struct ZoneOut {}; // 0x00B, and logging out
    struct BagsSent    // 0x01D: a bag's items are sent (flag 0), or every bag's (flag 1)
    {
        uint32_t flag{0}, bag{0};
    };
    struct TradeAnswer {}; // 0x022: a trade request was answered or cancelled
    struct TalkMessage     // 0x027 (names an item), 0x036, 0x043: a line of the zone's own text, about `who`
    {
        uint16_t id{0};
        uint32_t who{0}, message{0};
        uint32_t item{0}, quantity{0}; // 0x027 only
    };
    struct BattleMessage // 0x029: "defeats", a /check's answer, skill-ups, effects wearing off
    {
        uint32_t actor{0}, target{0}, param{0}, value{0};
        uint16_t targetIndex{0};
        uint16_t message{0};    // the message's number
        uint16_t rawMessage{0}; // with the top bit, as sent; a /check's answer needs it
    };
    struct ZoneText // 0x02A: a line of the zone's own text with a number in it
    {
        uint32_t who{0}, param{0}, message{0};
    };
    struct PointsMessage // 0x02D: experience, limit and capacity points
    {
        uint32_t who{0}, value{0}, chain{0}, message{0};
    };
    struct Dig // 0x02F: someone's chocobo digs
    {
        uint32_t who{0};
    };
    struct EventStart // 0x032 and 0x034 (with numbers): a cutscene or an NPC's window
    {
        uint32_t npc{0}, zone{0}, event{0};
        uint16_t sequence{0};
        bool numbered{false};
        std::array<uint32_t, 3> numbers{}; // the first three, 0x034 only
    };
    struct PlayerStatus // 0x037: sent for you when your state changes
    {
        uint32_t who{0};
        int animation{0};
    };
    struct Released // 0x052: the game lets you act again
    {
        uint32_t kind{0}; // 4: fishing ended
    };
    struct QuestLog // 0x056: one page of a quest or mission log, a bit for each
    {
        uint32_t page{0};
        std::array<uint8_t, 32> bits{};
    };
    struct Weather // 0x057
    {
        int weather{0};
    };
    struct PoolItem // 0x0D2: something in the treasure pool
    {
        uint32_t from{0}, count{0}, item{0}, slot{0}, stamp{0};
        uint16_t fromIndex{0};
        bool resent{false}; // it was there already, and is sent again after zoning
        auto Any(void) const -> bool { return item != 0 && item != 0xFFFF; }
        auto JustDropped(void) const -> bool { return Any() && !resent; } // what is worth telling
    };
    struct PoolLot // 0x0D3: someone lots, or an item leaves the pool
    {
        uint32_t slot{0}, state{0}; // state 0: still there, 1: won, others: lost
        uint16_t lot{0};
        char winner[17]{};
    };
    struct PartyMember // 0x0DD, the party's list, and 0x0DF, someone's health
    {
        uint32_t who{0}, hp{0};
        uint16_t index{0}; // 0: not in this zone, or between zones; then hp says nothing
    };
    struct Widescan // 0x0F4: one line of a widescan
    {
        uint16_t index{0};
        int8_t level{0};
    };
    struct Tell // 0x017, tells only
    {
        std::string from, text;
    };

    class Packet
    {
        const uint8_t* data_;
        uint32_t size_;
        std::variant<std::monostate, ZoneIn, ZoneOut, BagsSent, TradeAnswer, TalkMessage, BattleMessage, ZoneText, PointsMessage, Dig, EventStart,
            PlayerStatus, Released, QuestLog, Weather, PoolItem, PoolLot, PartyMember, Widescan, Tell>
            body_;

        auto Has(uint32_t bytes) const -> bool { return data_ != nullptr && size_ >= bytes; }
        auto U8(uint32_t at) const -> uint8_t { return data_[at]; }
        auto U16(uint32_t at) const -> uint16_t { return static_cast<uint16_t>(data_[at] | (data_[at + 1] << 8)); }
        auto U32(uint32_t at) const -> uint32_t { return U16(at) | (static_cast<uint32_t>(U16(at + 2)) << 16); }

        void Read(void) // each size is where the last field read ends
        {
            switch (id)
            {
            case kZoneIn: body_ = ZoneIn{Has(0x6A) ? U16(0x68) : -1}; break;
            case kZoneOut: body_ = ZoneOut{}; break;
            case kChat:
                if (Tell t; tellpacket::Parse(data_, size_, t.from, t.text))
                    body_ = std::move(t);
                break;
            case kBagsSent:
                if (Has(0x06))
                    body_ = BagsSent{U8(0x04), U8(0x05)};
                break;
            case kTradeAnswer: body_ = TradeAnswer{}; break;
            case kTalkItem:
                if (Has(0x18))
                    body_ = TalkMessage{id, U32(0x04), U16(0x0A) & 0x7FFFu, U32(0x10), U32(0x14)};
                break;
            case kTalk:
            case kTalkAlso:
                if (Has(0x0C))
                    body_ = TalkMessage{id, U32(0x04), U16(0x0A) & 0x7FFFu, 0, 0};
                break;
            case kBattleMessage:
                if (Has(0x1A))
                    body_ = BattleMessage{U32(0x04), U32(0x08), U32(0x0C), U32(0x10), U16(0x16), static_cast<uint16_t>(U16(0x18) & 0x7FFF), U16(0x18)};
                break;
            case kZoneText:
                if (Has(0x1C))
                    body_ = ZoneText{U32(0x04), U32(0x08), U16(0x1A) & 0x7FFFu};
                break;
            case kPoints:
                if (Has(0x1A))
                    body_ = PointsMessage{U32(0x04), U32(0x10), U32(0x14), U16(0x18) & 0x3FFu};
                break;
            case kDig:
                if (Has(0x08))
                    body_ = Dig{U32(0x04)};
                break;
            case kEvent:
                if (Has(0x0E))
                    body_ = EventStart{U32(0x04), U16(0x0A), U16(0x0C), U16(0x02), false, {}};
                break;
            case kEventNumbers:
                if (Has(0x2E))
                    body_ = EventStart{U32(0x04), U16(0x2A), U16(0x2C), U16(0x02), true, {U32(0x08), U32(0x0C), U32(0x10)}};
                break;
            case kPlayerStatus:
                if (Has(0x31))
                    body_ = PlayerStatus{U32(0x24), U8(0x30)};
                break;
            case kReleased:
                if (Has(0x08))
                    body_ = Released{U32(0x04)};
                break;
            case kQuestLog:
                if (Has(0x26))
                {
                    QuestLog q;
                    q.page = U16(0x24);
                    std::memcpy(q.bits.data(), data_ + 0x04, q.bits.size());
                    body_ = q;
                }
                break;
            case kWeather:
                if (Has(0x0A))
                    body_ = Weather{U16(0x08)};
                break;
            case kPoolItem:
                if (Has(0x1C))
                    body_ = PoolItem{U32(0x08), U32(0x0C), U16(0x10), U8(0x14), U32(0x18), U16(0x12), U8(0x15) != 0};
                break;
            case kPoolLot:
                if (Has(0x16))
                {
                    PoolLot l;
                    l.slot = U8(0x14), l.state = U8(0x15), l.lot = U16(0x0E);
                    if (Has(0x26))
                        std::memcpy(l.winner, data_ + 0x16, sizeof l.winner - 1);
                    body_ = l;
                }
                break;
            case kPartyList:
                if (Has(0x1A))
                    body_ = PartyMember{U32(0x04), U32(0x08), U16(0x18)};
                break;
            case kPartyHealth:
                if (Has(0x16))
                    body_ = PartyMember{U32(0x04), U32(0x08), U16(0x14)};
                break;
            case kWidescan:
                if (Has(0x07))
                    body_ = Widescan{U16(0x04), static_cast<int8_t>(U8(0x06))};
                break;
            default: break;
            }
        }

    public:
        const uint16_t id;

        Packet(uint16_t packetId, uint32_t size, const uint8_t* data) : data_(data), size_(data != nullptr ? size : 0), id(packetId) { Read(); }

        // The packet as a T, or nullptr if it's another kind.
        template <typename T>
        auto As(void) const -> const T*
        {
            return std::get_if<T>(&body_);
        }
        // Leaving a zone or arriving in one: what most panels forget everything at.
        auto Zoning(void) const -> bool { return As<ZoneIn>() != nullptr || As<ZoneOut>() != nullptr; }

        // The bytes themselves, for a trace and for the Craft Guide's own reader (ember_craft.cpp). Not for panels.
        auto RawData(void) const -> const uint8_t* { return data_; }
        auto RawSize(void) const -> uint32_t { return size_; }
    };
} // namespace farplaneui::packets
