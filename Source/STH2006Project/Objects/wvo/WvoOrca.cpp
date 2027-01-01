#include "WvoOrca.h"

BB_SET_OBJECT_MAKE_HOOK(WvoOrca)
void WvoOrca::registerObject()
{
	BB_INSTALL_SET_OBJECT_MAKE_HOOK(WvoOrca);
}

WvoOrca::~WvoOrca()
{
	if (m_Data.m_PathContainer)
	{
		m_Data.m_PathContainer->Release();
	}
	if (m_Data.m_PathName)
	{
		m_Data.m_PathName->Release();
	}
}

void WvoOrca::InitializeEditParam
(
	Sonic::CEditParam& in_rEditParam
)
{
	uint32_t dummy = 0u;
	char const* pathContainer = "PathContainer";
	m_Data.m_PathContainer = Sonic::CParamTypeList::Create(&dummy, pathContainer);
	m_Data.m_PathContainer->m_pMember->m_DefaultValue = 1;
	m_Data.m_PathContainer->m_pMember->m_pFuncData->m_ValueMax = 1;
	if (m_Data.m_PathContainer)
	{
		m_Data.m_PathContainer->AddRef();
	}
	in_rEditParam.CreateParamBase(m_Data.m_PathContainer, pathContainer);
	char const* pathName = "PathName";
	m_Data.m_PathName = Sonic::CParamTypeList::Create(&dummy, pathName);
	m_Data.m_PathName->m_pMember->m_DefaultValue = 1;
	m_Data.m_PathName->m_pMember->m_pFuncData->m_ValueMax = 1;
	if (m_Data.m_PathName)
	{
		m_Data.m_PathName->AddRef();
	}
	in_rEditParam.CreateParamBase(m_Data.m_PathName, pathName);
	in_rEditParam.CreateParamInt(&m_Data.m_AnimType, "AnimType");
	in_rEditParam.CreateParamFloat(&m_Data.m_Speed, "Speed");
	in_rEditParam.CreateParamBool(&m_Data.m_CanGrab, "CanGrab");
	in_rEditParam.CreateParamFloat(&m_Data.m_FailProp, "FailProp");
	in_rEditParam.CreateParamFloat(&m_Data.m_DamageProp, "DamageProp");
	in_rEditParam.CreateParamFloat(&m_Data.m_WaterHeight, "WaterHeight");
}

bool WvoOrca::SetAddRenderables
(
	Sonic::CGameDocument* in_pGameDocument, 
	const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase
)
{
	// model
	hh::mr::CMirageDatabaseWrapper wrapper(in_spDatabase.get());
	boost::shared_ptr<hh::mr::CModelData> spModelData = wrapper.GetModelData("wvo_obj_orca", 0);
	m_spModel = boost::make_shared<hh::mr::CSingleElement>(spModelData);
	m_spModel->BindMatrixNode(m_spMatrixNodeTransform);
	Sonic::CGameObject::AddRenderable("Object", m_spModel, m_pMember->m_CastShadow);

	// animations
	m_spAnimPose = boost::make_shared<Hedgehog::Animation::CAnimationPose>(in_spDatabase, "wvo_obj_orca");
	std::vector<hh::anim::SMotionInfo> entries = std::vector<hh::anim::SMotionInfo>(0, { "","" });
	entries.push_back(hh::anim::SMotionInfo("Swim", "wvo_obj_orca_swim", 1.0f, hh::anim::eMotionRepeatType_Loop));
	entries.push_back(hh::anim::SMotionInfo("Rodeo", "wvo_obj_orca_rodeo", 1.0f, hh::anim::eMotionRepeatType_Loop));
	entries.push_back(hh::anim::SMotionInfo("Damage", "wvo_obj_orca_damage", 1.0f, hh::anim::eMotionRepeatType_PlayOnce));
	m_spAnimPose->AddMotionInfo(&entries.front(), entries.size());
	m_spAnimPose->CreateAnimationCache();
	m_spModel->BindPose(m_spAnimPose);

	// states
	SetContext(this);
	AddAnimationState("Swim");
	AddAnimationState("Rodeo");
	AddAnimationState("Damage");
	SetAnimationBlend("Swim", "Rodeo", 0.5f);
	SetAnimationBlend("Rodeo", "Swim", 0.5f);
	SetAnimationBlend("Swim", "Damage", 0.2f);
	SetAnimationBlend("Rodeo", "Damage", 0.2f);
	if (m_Data.m_AnimType == (int)AnimType::Swim)
	{
		ChangeState("Swim");
	}
	else if (m_Data.m_AnimType == (int)AnimType::Rodeo)
	{
		ChangeState("Rodeo");
	}

	SetCullingRange(0.0f);

	return true;
}

bool WvoOrca::SetAddColliders
(
	const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase
)
{
	// Rigid body
	auto const hipNode = m_spModel->GetNode("Hips_Bone");
	hk2010_2_0::hkpCapsuleShape* hipShape = new hk2010_2_0::hkpCapsuleShape(hh::math::CVector(-2.5f, 0.0f, 0.0f), hh::math::CVector(4.3f, 0.0f, 0.0f), 2.7f);
	AddRigidBody(m_spRigidBody, hipShape, *(int*)0x1E0AFF0, hipNode);

	auto const headNode = m_spModel->GetNode("Head_Bone");
	hk2010_2_0::hkpCapsuleShape* headShape = new hk2010_2_0::hkpCapsuleShape(hh::math::CVector(-2.0f, 0.0f, 0.0f), hh::math::CVector(2.0f, 0.0f, 0.0f), 1.9f);
	AddRigidBody(m_spRigidBody, headShape, *(int*)0x1E0AFF0, headNode);

	auto const tailNode = m_spModel->GetNode("Tail3_Bone");
	hk2010_2_0::hkpCapsuleShape* tailShape = new hk2010_2_0::hkpCapsuleShape(hh::math::CVector(-3.0f, 0.0f, 0.0f), hh::math::CVector(2.5f, 0.0f, 0.0f), 1.7f);
	AddRigidBody(m_spRigidBody, tailShape, *(int*)0x1E0AFF0, tailNode);

	// break hitbox
	uint32_t const typeEnemy = *(uint32_t*)0x1E5E7E8;
	uint32_t const typeBreakable = *(uint32_t*)0x1E5E77C;
	uint64_t const bitfield = (1llu << typeEnemy) | (1llu << typeBreakable);
	AddEventCollision("Attack", headShape, Common::MakeCollisionID(0, bitfield), true, headNode);

	// player
	if (m_Data.m_CanGrab)
	{
		auto const playerNode = m_spModel->GetNode("Character");
		m_spSonicControlNode = boost::make_shared<Sonic::CMatrixNodeTransform>();
		m_spSonicControlNode->SetParent(playerNode.get());

		auto const* context = Sonic::Player::CPlayerSpeedContext::GetInstance();
		bool const valid = Common::IsAnimationValid(context->m_pPlayer->m_spAnimationStateMachine.get(), "Rodeo");
		m_spSonicControlNode->m_Transform.SetRotation(Eigen::AngleAxisf(PI_F * (valid ? 0.5f : 1.0f), hh::math::CVector::UnitX()) * hh::math::CQuaternion::Identity());
		m_spSonicControlNode->m_Transform.SetPosition(valid ? hh::math::CVector::Zero() : hh::math::CVector(0.0f, 1.0f, 0.0f));
		m_spSonicControlNode->NotifyChanged();

		hk2010_2_0::hkpSphereShape* playerShape = new hk2010_2_0::hkpSphereShape(0.5f);
		AddEventCollision("Player", playerShape, *(int*)0x1E0AFD8, true, m_spSonicControlNode); // ColID_PlayerEvent
	}

	return true;
}

void WvoOrca::AddCallback
(
	const Hedgehog::Base::THolder<Sonic::CWorld>& in_rWorldHolder,
	Sonic::CGameDocument* in_pGameDocument,
	const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase
)
{
	Sonic::CObjectBase::AddCallback(in_rWorldHolder, in_pGameDocument, in_spDatabase);

	if (m_Data.m_Speed != 0.0f && !m_Data.m_PathContainer->m_pMember->m_DefaultValueName.empty() && !m_Data.m_PathName->m_pMember->m_DefaultValueName.empty())
	{
		if (!PathManager::requestPath(m_Data.m_PathContainer->m_pMember->m_DefaultValueName.c_str()))
		{
			Kill();
			return;
		}

		m_followData.m_yawOnly = false;
		m_followData.m_speed = m_Data.m_Speed;
		m_followData.m_loop = false;
		m_followData.m_pPathData = &PathManager::getPathWithName(m_Data.m_PathContainer->m_pMember->m_DefaultValueName.c_str(), m_Data.m_PathName->m_pMember->m_DefaultValueName.c_str());

		m_followData.m_rotation = Eigen::Quaternionf::Identity();
		m_followData.m_position = m_followData.m_pPathData->m_knots[0].m_point;
	}

	if (!m_Data.m_CanGrab)
	{
		// invisible unless can be grabbed
		SendMessageSelfImm(Sonic::Message::MsgSetVisible(false));
	}
}

void WvoOrca::GetObjectTriggerType
(
	hh::vector<uint32_t>& in_rTriggerTypeList
)
{
	in_rTriggerTypeList.push_back(0);
	in_rTriggerTypeList.push_back(1);
}

void WvoOrca::SetUpdateParallel
(
	const Hedgehog::Universe::SUpdateInfo& in_rUpdateInfo
)
{
	if (!m_started) return;
	
	// animations
	Update(in_rUpdateInfo);
	m_spAnimPose->Update(in_rUpdateInfo.DeltaTime);

	// handle events
	if (m_succeed)
	{
		if (m_Data.m_DamageProp > 0.0f && !m_damaged && m_followData.m_prop >= m_Data.m_DamageProp)
		{
			m_damaged = true;
			Common::fEventTrigger(this, 1);

			ChangeState("Damage");
		}
	}
	else
	{
		if (m_Data.m_FailProp > 0.0f && !m_failed && m_followData.m_prop >= m_Data.m_FailProp)
		{
			m_failed = true;
			Common::fEventTrigger(this, 0);
		}
	}

	// water splash
	float const headYPos = m_spModel->GetNode("Head_Bone")->GetWorldMatrix().translation().y();
	m_waterDelay = max(0.0f, m_waterDelay - in_rUpdateInfo.DeltaTime);
	if (m_inWater)
	{
		if (headYPos >= m_Data.m_WaterHeight)
		{
			LeaveWater();
		}
	}
	else
	{
		if (headYPos < m_Data.m_WaterHeight)
		{
			EnterWater();
		}
	}


	// pathing
	if (m_damaged)
	{
		if (Common::IsAnimationFinished(this))
		{
			Kill();
			return;
		}
	}
	else if (m_Data.m_Speed > 0.0f)
	{
		if (m_followData.m_pPathData == nullptr)
		{
			hh::math::CVector const forward = m_spMatrixNodeTransform->m_Transform.m_Rotation * hh::math::CVector::UnitZ();
			hh::math::CVector const position = m_spMatrixNodeTransform->m_Transform.m_Position + forward * m_Data.m_Speed * in_rUpdateInfo.DeltaTime;
			m_spMatrixNodeTransform->m_Transform.SetPosition(position);
			m_spMatrixNodeTransform->NotifyChanged();
		}
		else
		{
			PathManager::followAdvance(m_followData, in_rUpdateInfo.DeltaTime);

			m_spMatrixNodeTransform->m_Transform.SetRotationAndPosition(m_followData.m_rotation, m_followData.m_position);
			m_spMatrixNodeTransform->NotifyChanged();

			if (m_followData.m_finished)
			{
				Kill();
				return;
			}
		}
	}
}

bool WvoOrca::ProcessMessage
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
			if (msg.m_Event == 0 && !m_failed)
			{
				// skip to fail position, expecting a camera change too
				m_succeed = true;
				PathManager::followSetProp(m_followData, m_Data.m_FailProp);
				Start();
			}
			else if (msg.m_Event == 1)
			{
				// player has skipped the orca event, just kill
				Kill();
			}
			else if (msg.m_Event == 6)
			{
				Start();
			}
			return true;
		}

		if (message.Is<Sonic::Message::MsgHitEventCollision>())
		{
			auto& msg = static_cast<Sonic::Message::MsgHitEventCollision&>(message);
			if (msg.m_Symbol == "Attack")
			{
				SendMessage(msg.m_SenderActorID, boost::make_shared<Sonic::Message::MsgDamage>
					(
						Common::MakeDamageID(SonicCollision::TypeGunTruckAttack),
						m_spMatrixNodeTransform->m_Transform.m_Position,
						m_spMatrixNodeTransform->m_Transform.m_Rotation * hh::math::CVector::UnitZ() * m_Data.m_Speed
					)
				);
			}
			else if (msg.m_Symbol == "Player" && !m_started)
			{
				Start();
				m_playerID = msg.m_SenderActorID;
				SendMessageImm(m_playerID, Sonic::Message::MsgStartExternalControl(m_spSonicControlNode, false, false));
				
				auto const* context = Sonic::Player::CPlayerSpeedContext::GetInstance();
				bool const valid = Common::IsAnimationValid(context->m_pPlayer->m_spAnimationStateMachine.get(), "Rodeo");
				SendMessageImm(m_playerID, Sonic::Message::MsgChangeMotionInExternalControl(valid ? "Rodeo" : "UpReelStart", true));
			}
			return true;
		}

		if (message.Is<Sonic::Message::MsgExitedExternalControl>())
		{
			m_playerID = 0;
			return true;
		}

		if (message.Is<Sonic::Message::MsgGetJumpChainTransform>())
		{
			auto& msg = static_cast<Sonic::Message::MsgGetJumpChainTransform&>(message);
			*msg.m_pPosition = m_spSonicControlNode->GetWorldMatrix().translation();
			*msg.m_pRotation = hh::math::CQuaternion::Identity();

			return true;
		}
	}

	return Sonic::CObjectBase::ProcessMessage(message, flag);
}

void WvoOrca::Start()
{
	m_started = true;
	SendMessageSelfImm(Sonic::Message::MsgSetVisible(true));

	EnterWater(true);
}

void WvoOrca::EnterWater(bool start)
{
	m_inWater = true;
	if (m_waterDelay <= 0.0f)
	{
		m_waterDelay = 0.1f;

		SharedPtrTypeless soundHandle;
		Common::ObjectPlaySound(this, 200601007, soundHandle);

		// only play pfx during advance
		if (!start)
		{
			CreateEffectOnHead("ef_st_ssh_yh1_orca_watersplash2");
		}
	}
}

void WvoOrca::LeaveWater()
{
	m_inWater = false;
	if (m_waterDelay <= 0.0f)
	{
		m_waterDelay = 0.1f;
		CreateEffectOnHead("ef_st_ssh_yh1_orca_watersplash1");
	}
}

void WvoOrca::CreateEffectOnHead(hh::base::CSharedString const& name)
{
	hh::math::CVector waterSplashPos = m_spModel->GetNode("Head_Bone")->GetWorldMatrix().translation();
	waterSplashPos.y() = m_Data.m_WaterHeight;

	auto attackEffectNode = boost::make_shared<Sonic::CMatrixNodeTransform>();
	attackEffectNode->SetParent(Sonic::CApplicationDocument::GetInstance()->m_pMember->m_spMatrixNodeRoot.get());
	attackEffectNode->m_Transform.SetPosition(waterSplashPos);
	attackEffectNode->NotifyChanged();
	m_pGlitterPlayer->PlayOneshot(attackEffectNode, name, 1.0f, 1);
}
