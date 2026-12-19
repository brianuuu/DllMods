#pragma once

#include <Hedgehog/Universe/Engine/hhMessage.h>

namespace Sonic::Message
{
    class MsgChangeTerrainGroupSubsetLoadState : public Hedgehog::Universe::MessageTypeSet
    {
    public:
        HH_FND_MSG_MAKE_TYPE(0x167EA94);

        uint32_t m_ID = 0;
        uint32_t m_State = 0; // 1 = unload, 0 = load

        MsgChangeTerrainGroupSubsetLoadState
        (
            uint32_t in_ID,
            bool in_Load
        ) 
            : m_ID(in_ID)
            , m_State(in_Load ? 0 : 1)
        {}
    };

    BB_ASSERT_OFFSETOF(MsgChangeTerrainGroupSubsetLoadState, m_ID, 0x10);
    BB_ASSERT_OFFSETOF(MsgChangeTerrainGroupSubsetLoadState, m_State, 0x14);
    BB_ASSERT_SIZEOF(MsgChangeTerrainGroupSubsetLoadState, 0x18);
}