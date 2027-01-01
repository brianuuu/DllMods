#pragma once

#include <Hedgehog/Universe/Engine/hhMessage.h>

namespace Sonic::Message
{
    class MsgSetStageTimeStop : public Hedgehog::Universe::MessageTypeSet
    {
    public:
        HH_FND_MSG_MAKE_TYPE(0x1681B38);

        uint32_t m_Mode = 0; // 0 = normal, 1 = paused
        uint32_t m_AlwaysZero = 0;

        MsgSetStageTimeStop
        (
            bool in_Stop
        ) 
            : m_Mode(in_Stop ? 1 : 0)
        {}
    };

    BB_ASSERT_OFFSETOF(MsgSetStageTimeStop, m_Mode, 0x10);
    BB_ASSERT_OFFSETOF(MsgSetStageTimeStop, m_AlwaysZero, 0x14);
    BB_ASSERT_SIZEOF(MsgSetStageTimeStop, 0x18);
}