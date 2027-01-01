#pragma once

#include <Hedgehog/Universe/Engine/hhMessage.h>

namespace Sonic::Message
{
    class MsgChangeEventCollisionTypeInExternalControl : public Hedgehog::Universe::MessageTypeSet
	{
	public:
		HH_FND_MSG_MAKE_TYPE(0x01680888);

		int m_ChangeCollisionType;

		MsgChangeEventCollisionTypeInExternalControl
		(
			int in_ChangeCollisionType
		)
		: m_ChangeCollisionType(in_ChangeCollisionType)
		{}
	};
	
	BB_ASSERT_OFFSETOF(MsgChangeEventCollisionTypeInExternalControl, m_ChangeCollisionType, 0x10);
    BB_ASSERT_SIZEOF(MsgChangeEventCollisionTypeInExternalControl, 0x14);
}