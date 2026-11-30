#include "WvoOrca.h"

BB_SET_OBJECT_MAKE_HOOK(WvoOrca)
void WvoOrca::registerObject()
{
	BB_INSTALL_SET_OBJECT_MAKE_HOOK(WvoOrca);
}

WvoOrca::~WvoOrca()
{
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
}

bool WvoOrca::SetAddRenderables
(
	Sonic::CGameDocument* in_pGameDocument, 
	const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase
)
{
	// net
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
	m_spAnimPose->AddMotionInfo(&entries.front(), entries.size());
	m_spAnimPose->CreateAnimationCache();
	m_spModel->BindPose(m_spAnimPose);

	// states
	SetContext(this);
	AddAnimationState("Swim");
	AddAnimationState("Rodeo");
	SetAnimationBlend("Swim", "Rodeo", 0.5f);
	SetAnimationBlend("Rodeo", "Swim", 0.5f);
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
		hk2010_2_0::hkpSphereShape* playerShape = new hk2010_2_0::hkpSphereShape(1.0f);
		AddEventCollision("Player", playerShape, *(int*)0x1E0AFD8, true, playerNode); // ColID_PlayerEvent
	}

	return true;
}

void WvoOrca::SetUpdateParallel
(
	const Hedgehog::Universe::SUpdateInfo& in_rUpdateInfo
)
{
	if (!m_started) return;
	
	Update(in_rUpdateInfo);
	m_spAnimPose->Update(in_rUpdateInfo.DeltaTime);

	if (m_Data.m_Speed > 0.0f)
	{
		if (m_Data.m_PathName->m_pMember->m_DefaultValueName.empty())
		{
			hh::math::CVector const forward = m_spMatrixNodeTransform->m_Transform.m_Rotation * hh::math::CVector::UnitZ();
			hh::math::CVector const position = m_spMatrixNodeTransform->m_Transform.m_Position + forward * m_Data.m_Speed * in_rUpdateInfo.DeltaTime;
			m_spMatrixNodeTransform->m_Transform.SetPosition(position);
			m_spMatrixNodeTransform->NotifyChanged();
		}
		else
		{
			// TODO:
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
			if (msg.m_Event == 6)
			{
				m_started = true;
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
			else if (msg.m_Symbol == "Player")
			{
				// TODO:
			}
			return true;
		}
	}

	return Sonic::CObjectBase::ProcessMessage(message, flag);
}
