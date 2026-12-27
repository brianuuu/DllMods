#include "GenericObject.h"

BB_SET_OBJECT_MAKE_HOOK(GenericObject)
void GenericObject::registerObject()
{
	BB_INSTALL_SET_OBJECT_MAKE_HOOK(GenericObject);
}

GenericObject::~GenericObject()
{
	if (m_Data.m_Name)
	{
		m_Data.m_Name->Release();
	}

	if (m_Data.m_BreakableName)
	{
		m_Data.m_BreakableName->Release();
	}
}

void GenericObject::InitializeEditParam
(
	Sonic::CEditParam& in_rEditParam
)
{
	uint32_t dummy = 0u;
	char const* name = "Name";
	m_Data.m_Name = Sonic::CParamTypeList::Create(&dummy, name);
	m_Data.m_Name->m_pMember->m_DefaultValue = 1;
	m_Data.m_Name->m_pMember->m_pFuncData->m_ValueMax = 1;
	if (m_Data.m_Name)
	{
		m_Data.m_Name->AddRef();
	}
	in_rEditParam.CreateParamBase(m_Data.m_Name, name);

	in_rEditParam.CreateParamFloat(&m_Data.m_CullingRange, "CullingRange");
	in_rEditParam.CreateParamBool(&m_Data.m_HasCollision, "HasCollision");
	in_rEditParam.CreateParamBool(&m_Data.m_HasDamage, "HasDamage");

	char const* breakableName = "BreakableName";
	m_Data.m_BreakableName = Sonic::CParamTypeList::Create(&dummy, breakableName);
	m_Data.m_BreakableName->m_pMember->m_DefaultValue = 1;
	m_Data.m_BreakableName->m_pMember->m_pFuncData->m_ValueMax = 1;
	if (m_Data.m_BreakableName)
	{
		m_Data.m_BreakableName->AddRef();
	}
	in_rEditParam.CreateParamBase(m_Data.m_BreakableName, breakableName);
	in_rEditParam.CreateParamInt(&m_Data.m_BreakableCueID, "BreakableCueID");
}

bool GenericObject::SetAddRenderables
(
	Sonic::CGameDocument* in_pGameDocument, 
	const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase
)
{
	hh::mr::CMirageDatabaseWrapper wrapper(in_spDatabase.get());

	// base
	boost::shared_ptr<hh::mr::CModelData> spModelBaseData = wrapper.GetModelData(m_Data.m_Name->m_pMember->m_DefaultValueName, 0);
	m_spModel = boost::make_shared<hh::mr::CSingleElement>(spModelBaseData);
	m_spModel->BindMatrixNode(m_spMatrixNodeTransform);
	Sonic::CGameObject::AddRenderable("Object", m_spModel, m_pMember->m_CastShadow);

	// break
	if (!m_Data.m_BreakableName->m_pMember->m_DefaultValueName.empty())
	{
		boost::shared_ptr<hh::mr::CModelData> spModelBrkData = wrapper.GetModelData(m_Data.m_BreakableName->m_pMember->m_DefaultValueName, 0);
		m_spModelBrk = boost::make_shared<hh::mr::CSingleElement>(spModelBrkData);
		m_spModelBrk->BindMatrixNode(m_spMatrixNodeTransform);

		// animations
		m_spAnimPose = boost::make_shared<Hedgehog::Animation::CAnimationPose>(in_spDatabase, m_Data.m_BreakableName->m_pMember->m_DefaultValueName);
		std::vector<hh::anim::SMotionInfo> entries = std::vector<hh::anim::SMotionInfo>(0, { "","" });
		entries.push_back(hh::anim::SMotionInfo("Break", m_Data.m_BreakableName->m_pMember->m_DefaultValueName.c_str(), 1.0f, hh::anim::eMotionRepeatType_PlayOnce));
		m_spAnimPose->AddMotionInfo(&entries.front(), entries.size());
		m_spAnimPose->CreateAnimationCache();
		m_spModelBrk->BindPose(m_spAnimPose);

		// states
		SetContext(this);
		AddAnimationState("Break");
		ChangeState("Break");
	}

	SetCullingRange(m_Data.m_CullingRange);

	return true;
}

bool GenericObject::SetAddColliders
(
	const boost::shared_ptr<Hedgehog::Database::CDatabase>& in_spDatabase
)
{
	if (m_Data.m_HasCollision || m_Data.m_HasDamage)
	{
		// Rigid body, ColID_Basic
		AddRigidBody(m_spRigidBody, m_Data.m_Name->m_pMember->m_DefaultValueName.c_str(), m_Data.m_Name->m_pMember->m_DefaultValueName.c_str(), *(int*)0x1E0AFF0, m_spMatrixNodeTransform, in_spDatabase);
		
		if (!m_Data.m_HasCollision || !m_Data.m_BreakableName->m_pMember->m_DefaultValueName.empty())
		{
			Common::ToggleRigidBodyCollision(m_spRigidBody.get(), false);
		}

		if (!m_Data.m_BreakableName->m_pMember->m_DefaultValueName.empty())
		{
			AddEventCollision("Break", m_spRigidBody->GetShape(), *(int*)0x1E0AFE8, true, m_spMatrixNodeTransform); // ColID_BasicBreakable
		}

		if (m_Data.m_HasDamage)
		{
			AddEventCollision("Damage", m_spRigidBody->GetShape(), *(int*)0x1E0AFD8, true, m_spMatrixNodeTransform); // ColID_PlayerEvent
		}
	}

	return true;
}

void GenericObject::SetUpdateParallel
(
	const Hedgehog::Universe::SUpdateInfo& in_rUpdateInfo
)
{
	if (m_broken && m_spModelBrk)
	{
		m_spAnimPose->Update(in_rUpdateInfo.DeltaTime);
	}
}

bool GenericObject::ProcessMessage
(
	Hedgehog::Universe::Message& message, 
	bool flag
)
{
	if (flag)
	{
		if (message.Is<Sonic::Message::MsgHitEventCollision>())
		{
			auto& msg = static_cast<Sonic::Message::MsgHitEventCollision&>(message);
			if (m_Data.m_HasDamage && msg.m_Symbol == "Damage")
			{
				SendMessage(message.m_SenderActorID, boost::make_shared<Sonic::Message::MsgDamage>
					(
						*(uint32_t*)0x1E0BE28, // DamageID_Heavy
						m_spMatrixNodeTransform->m_Transform.m_Position,
						hh::math::CVector::Zero()
					)
				);
			}
			return true;
		}

		if (message.Is<Sonic::Message::MsgDamage>())
		{
			auto& msg = static_cast<Sonic::Message::MsgDamage&>(message);
			if (!m_Data.m_BreakableName->m_pMember->m_DefaultValueName.empty() 
			&& !m_broken && msg.m_DamageType == Common::MakeDamageID(SonicCollision::TypeGunTruckAttack))
			{
				Break();
			}
		}
	}

	return Sonic::CObjectBase::ProcessMessage(message, flag);
}

void GenericObject::Break(bool endAnimation)
{
	m_broken = true;

	// remove base model
	auto& bundle = m_pMember->m_pWorld->m_pMember->m_BundlePairMap;
	bundle.at("Object")->m_pBundle->RemoveRenderable(m_spModel);
	if (m_pMember->m_CastShadow)
	{
		bundle.at("SMO")->m_pBundle->RemoveRenderable(m_spModel);
	}

	// add break model
	Sonic::CGameObject::AddRenderable("Object", m_spModelBrk, m_pMember->m_CastShadow);

	// play sfx if provided (must not loop)
	if (m_Data.m_BreakableCueID && !endAnimation)
	{
		SharedPtrTypeless sfx;
		Common::ObjectPlaySound(this, m_Data.m_BreakableCueID, sfx);
	}

	// swap rigid body
	if (m_Data.m_HasCollision)
	{
		Common::ObjectToggleEventCollision(m_spEventCollisionHolder.get(), "Break", false);
		AddRigidBody(m_spRigidBodyBrk, m_Data.m_BreakableName->m_pMember->m_DefaultValueName.c_str(), m_Data.m_BreakableName->m_pMember->m_DefaultValueName.c_str(), *(int*)0x1E0AFF0, m_spMatrixNodeTransform, m_pMember->m_pGameDocument->m_pMember->m_spDatabase);
	}

	// skip to end animation
	if (endAnimation)
	{
		m_spAnimPose->Update(1000.0f);
	}
}
