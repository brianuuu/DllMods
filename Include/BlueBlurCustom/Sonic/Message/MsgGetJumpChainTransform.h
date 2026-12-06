#pragma once

#include <Hedgehog/Universe/Engine/hhMessage.h>

namespace Sonic::Message
{
    class MsgGetJumpChainTransform : public Hedgehog::Universe::MessageTypeGet
    {
    public:
        static constexpr const char* ms_pType = "MsgGetJumpChainTransform";

        bool IsOfType(const char* in_pType) const override
        {
            return strcmp(in_pType, ms_pType) == 0;
        }
           
        const char* GetType() const override
        {
            return ms_pType;
        }

        Hedgehog::Math::CVector* m_pPosition;
        Hedgehog::Math::CQuaternion* m_pRotation;
		int m_Index = -1;

        MsgGetJumpChainTransform(Hedgehog::Math::CVector* in_pPosition, Hedgehog::Math::CQuaternion* in_pRotation, int in_Index = -1) : m_pPosition(in_pPosition), m_pRotation(in_pRotation), m_Index(in_Index) {}
        MsgGetJumpChainTransform(Hedgehog::Math::CVector& in_rPosition, Hedgehog::Math::CQuaternion& in_rRotation, int in_Index = -1) : m_pPosition(&in_rPosition), m_pRotation(&in_rRotation), m_Index(in_Index) {}
    };

    BB_ASSERT_OFFSETOF(MsgGetJumpChainTransform, m_pPosition, 0x10);
    BB_ASSERT_OFFSETOF(MsgGetJumpChainTransform, m_pRotation, 0x14);
    BB_ASSERT_OFFSETOF(MsgGetJumpChainTransform, m_Index, 0x18);
    BB_ASSERT_SIZEOF(MsgGetJumpChainTransform, 0x1C);
}