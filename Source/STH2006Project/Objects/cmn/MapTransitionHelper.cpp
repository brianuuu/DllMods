#include "MapTransitionHelper.h"

#include "UI/LoadingUI.h"
#include "UI/TitleUI.h"

BB_SET_OBJECT_MAKE_HOOK(MapTransitionHelper)
void MapTransitionHelper::registerObject()
{
	BB_INSTALL_SET_OBJECT_MAKE_HOOK(MapTransitionHelper);
}

void MapTransitionHelper::InitializeEditParam
(
	Sonic::CEditParam& in_rEditParam
)
{
	in_rEditParam.CreateParamFloat(&m_Data.m_MachSpeed, "MachSpeed");
	in_rEditParam.CreateParamInt(&m_Data.m_CueID, "CueID");
}

bool MapTransitionHelper::SetAddColliders
(
	const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase
)
{
	if (m_Data.m_MachSpeed)
	{
		hk2010_2_0::hkpSphereShape* playerShape = new hk2010_2_0::hkpSphereShape(1.0f);
		AddEventCollision("Player", playerShape, *(int*)0x1E0AFD8, true, m_spMatrixNodeTransform); // ColID_PlayerEvent
	}

	return true;
}

void MapTransitionHelper::SetUpdateParallel
(
	const Hedgehog::Universe::SUpdateInfo& in_rUpdateInfo
)
{
	if (m_playerID && m_machSpeedTime > 0.0f)
	{
		m_machSpeedTime -= in_rUpdateInfo.DeltaTime;
		if (m_machSpeedTime <= 0.0f)
		{
			// launch player
			SendMessage(m_playerID, boost::make_shared<Sonic::Message::MsgApplyImpulse>(m_spMatrixNodeTransform->m_Transform.m_Position, m_spMatrixNodeTransform->m_Transform.m_Rotation * hh::math::CVector::UnitZ() * m_Data.m_MachSpeed, ImpulseType::DashPanel, 0.0f));
			SendMessageImm(m_playerID, Sonic::Message::MsgFinishExternalControl(Sonic::Message::MsgFinishExternalControl::EChangeState::STAND));
		}
	}
	
	if (m_started)
	{
		m_loadingTime += in_rUpdateInfo.DeltaTime;

		// structure same as 0xCFA400
		FUNCTION_PTR(bool, __stdcall, fpTerrainStatus, 0xCFF400);
		if (fpTerrainStatus() && m_loadingTime > 0.1f)
		{
			if (++m_terrainCompleteFrame > 5)
			{
				StopLoading();
			}
		}
		else
		{
			m_terrainCompleteFrame = 0;
		}
	}
}

bool MapTransitionHelper::ProcessMessage
(
	Hedgehog::Universe::Message& message, 
	bool flag
)
{
	if (flag)
	{
		if (message.Is<Sonic::Message::MsgNotifyObjectEvent>())
		{
			auto& msg = static_cast<Sonic::Message::MsgNotifyObjectEvent&>(message);
			if (msg.m_Event == 6)
			{
				StartLoading();
			}
			return true;
		}

		if (message.Is<Sonic::Message::MsgHitEventCollision>())
		{
			if (m_playerID == 0)
			{
				m_playerID = message.m_SenderActorID;
				SendMessageImm(m_playerID, Sonic::Message::MsgStartExternalControl(m_spMatrixNodeTransform, false, false));
				MachSpeedEvent();
			}
			return true;
		}

		if (message.Is<Sonic::Message::MsgExitedExternalControl>())
		{
			m_playerID = 0;
			return true;
		}
	}

	return Sonic::CObjectBase::ProcessMessage(message, flag);
}

void MapTransitionHelper::StartLoading()
{
	m_started = true;
	m_loadingTime = 0.0f;
	LoadingUI::startStageNowLoading();

	// remove player event collision
	Common::ObjectToggleEventCollision(m_spEventCollisionHolder.get(), "Player", false);

	// freeze and teleport player
	auto const* context = Sonic::Player::CPlayerSpeedContext::GetInstance();
	m_playerID = context->m_pPlayer->m_ActorID;
	SendMessageImm(m_playerID, Sonic::Message::MsgStartExternalControl(m_spMatrixNodeTransform, false, false, false, 2));

	// stop time
	auto const spGameplayFlow = (uint32_t)Sonic::CApplicationDocument::GetInstance()->m_pMember->m_pGameplayFlowManager;
	Hedgehog::Universe::CMessageActor* pGameplayFlowMessageActor = (Hedgehog::Universe::CMessageActor*)(spGameplayFlow + 0x60);
	SendMessage(pGameplayFlowMessageActor->m_ActorID, boost::make_shared<Sonic::Message::MsgSetStageTimeStop>(true));

	// stop BGM and mute sfx
	Common::PlayStageMusic("Dummy", 0.0f);
	m_sfxVolume = *(float*)Common::GetMultiLevelAddress(0x1E77290, { 0x3C });
	TitleUI::SetEffectVolume(0.0f);

	// prevent pausing (including when unfocused window)
	WRITE_JUMP(0xD06DA8, (void*)0xD06E26); // use jump to prevent clash with FreeCamera mod
	WRITE_MEMORY(0xD06D50, uint8_t, 0xEB);
}

void MapTransitionHelper::StopLoading()
{
	m_started = false;
	LoadingUI::stopNowLoading();

	if (m_Data.m_MachSpeed > 0.0f)
	{ 
		MachSpeedEvent();
	}
	else
	{
		// resume player
		SendMessageImm(m_playerID, Sonic::Message::MsgFinishExternalControl(Sonic::Message::MsgFinishExternalControl::EChangeState::STAND));
	}
	
	// resume time
	auto const spGameplayFlow = (uint32_t)Sonic::CApplicationDocument::GetInstance()->m_pMember->m_pGameplayFlowManager;
	Hedgehog::Universe::CMessageActor* pGameplayFlowMessageActor = (Hedgehog::Universe::CMessageActor*)(spGameplayFlow + 0x60);
	SendMessage(pGameplayFlowMessageActor->m_ActorID, boost::make_shared<Sonic::Message::MsgSetStageTimeStop>(false));

	// play BGM and resume sfx volume
	Common::PlayStageMusic(((char const**)0x1655C28)[m_Data.m_CueID], 0.0f);
	TitleUI::SetEffectVolume(m_sfxVolume);

	// resume pausing
	WRITE_MEMORY(0xD06DA8, uint8_t, 0x83, 0xBF, 0xF0, 0x00, 0x00);
	WRITE_MEMORY(0xD06D50, uint8_t, 0x74);
}

void MapTransitionHelper::MachSpeedEvent()
{
	// remove player event collision
	Common::ObjectToggleEventCollision(m_spEventCollisionHolder.get(), "Player", false);

	// Sonic's animation has 72 frames
	m_machSpeedTime = 1.2f;

	// change animation and collision type
	auto const* context = Sonic::Player::CPlayerSpeedContext::GetInstance();
	bool const valid = Common::IsAnimationValid(context->m_pPlayer->m_spAnimationStateMachine.get(), "MachSpeedStart");
	SendMessageImm(m_playerID, Sonic::Message::MsgChangeMotionInExternalControl(valid ? "MachSpeedStart" : "Squat", true));
	SendMessageImm(m_playerID, Sonic::Message::MsgChangeEventCollisionTypeInExternalControl(0));
}
