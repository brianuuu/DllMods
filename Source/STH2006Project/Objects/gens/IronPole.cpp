#include "IronPole.h"

HOOK(void, __fastcall, IronPole3D_InitializeEditParam, 0xF498B0, uint32_t This, void* Edx, Sonic::CEditParam& in_rEditParam)
{
	originalIronPole3D_InitializeEditParam(This, Edx, in_rEditParam);

	IronPole3D* spIronPole3D = (IronPole3D*)(This - sizeof(Sonic::CGameObject3D));
	spIronPole3D->m_isInvisible = false;
	in_rEditParam.CreateParamBool(&spIronPole3D->m_isInvisible, "IsInvisible");
}

HOOK(bool, __fastcall, IronPole3D_AddRenderable, 0xF494D0, IronPole3D* This, void* Edx, int a2, int a3)
{
	if (This->m_isInvisible)
	{
		return true;
	}
	else
	{
		return originalIronPole3D_AddRenderable(This, Edx, a2, a3);
	}
}

void IronPole3D::applyPatches()
{
	// increase alloc size
	WRITE_MEMORY(0xF49A40, uint32_t, c_size + 4); // 3D

	// hooks
	INSTALL_HOOK(IronPole3D_InitializeEditParam);
	INSTALL_HOOK(IronPole3D_AddRenderable);

	// immediately quit external control
	WRITE_NOP(0xFFDF96, 6);

	// change PoleSpinJumpStart to JumpSpring
	WRITE_MEMORY(0xFFDB81, uint32_t, 0x1A4CA10);

	// change finish external control state to EChangeState::FALL
	WRITE_MEMORY(0xFFE09E, uint32_t, 0);
}
