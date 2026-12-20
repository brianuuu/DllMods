#pragma once

#include <Hedgehog/Universe/Engine/hhMessage.h>

namespace Sonic::Message
{
    class MsgGetTerrainGroupSubsetLoadState : public Hedgehog::Universe::MessageTypeSet
    {
    public:
        HH_FND_MSG_MAKE_TYPE(0x167EABC);

        uint32_t m_ID = 0;
        uint32_t m_State = 0; // 1 = unload, 0 = load

        MsgGetTerrainGroupSubsetLoadState
        (
            uint32_t in_ID
        ) 
            : m_ID(in_ID)
        {}
    };

    BB_ASSERT_OFFSETOF(MsgGetTerrainGroupSubsetLoadState, m_ID, 0x10);
    BB_ASSERT_OFFSETOF(MsgGetTerrainGroupSubsetLoadState, m_State, 0x14);
    BB_ASSERT_SIZEOF(MsgGetTerrainGroupSubsetLoadState, 0x18);
}