#include "PointMarker.h"

HOOK(void, __fastcall, PointMarker_InitializeEditParam, 0x10334C0, uint32_t This, void* Edx, Sonic::CEditParam& in_rEditParam)
{
	originalPointMarker_InitializeEditParam(This, Edx, in_rEditParam);

	PointMarker* spPointMarker = (PointMarker*)(This - sizeof(Sonic::CObjectBase));
	spPointMarker->m_isInvisible = false;
	in_rEditParam.CreateParamBool(&spPointMarker->m_isInvisible, "IsInvisible");
}

HOOK(bool, __fastcall, PointMarker_AddRenderable, 0x1033320, PointMarker* This, void* Edx, int a2, int a3)
{
	bool result = originalPointMarker_AddRenderable(This, Edx, a2, a3);
	if (This->m_isInvisible)
	{
		This->SendMessageSelfImm(Sonic::Message::MsgSetVisible(false));
	}
	return result;
}

void __declspec(naked) PointMarker_SetSFX()
{
	static uint32_t returnAddress = 0x103291B;
	__asm
	{
		cmp     byte ptr[ebx + 1F8h], 1
		je		invisible

		push    3D0CECh
		jmp		[returnAddress]

		invisible:
		push    0h
		jmp		[returnAddress]
	}
}

void __declspec(naked) PointMarker_SetPFX_Center()
{
	static uint32_t returnAddress = 0x103295B;
	__asm
	{
		cmp     byte ptr[ebx + 1F8h], 1
		je		invisible

		push    1672160h
		jmp		[returnAddress]

		invisible:
		push    167217Ch
		jmp		[returnAddress]
	}
}

void __declspec(naked) PointMarker_SetPFX_Pole()
{
	static uint32_t returnAddress = 0x1032ABB;
	__asm
	{
		mov     eax, [ebp + 8h]
		cmp     byte ptr[eax + 1F8h], 1
		je		invisible

		push    1672180h
		jmp		[returnAddress]

		invisible:
		push    167217Ch
		jmp		[returnAddress]
	}
}

void PointMarker::applyPatches()
{
	// increase alloc size
	WRITE_MEMORY(0x1033D96, uint32_t, c_size + 4);

	// hooks
	INSTALL_HOOK(PointMarker_InitializeEditParam);
	INSTALL_HOOK(PointMarker_AddRenderable);
	WRITE_JUMP(0x1032916, PointMarker_SetSFX);
	WRITE_JUMP(0x1032956, PointMarker_SetPFX_Center);
	WRITE_JUMP(0x1032AB6, PointMarker_SetPFX_Pole);
}
