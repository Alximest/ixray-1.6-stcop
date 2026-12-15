#pragma once

#include <luabind/luabind.hpp>
#include "UIScriptWindow.h"

template <typename T>
struct CUIScriptWindowWrapper : public T, public luabind::wrap_base
{
	typedef T inherited;
	typedef CUIScriptWindowWrapper<T> self_type;

	virtual bool OnKeyboardAction(int dik, EUIMessages keyboard_action)
	{
		return call_member<bool>(this, "OnKeyboard", dik, keyboard_action);
	}
	static bool OnKeyboard_static(inherited* ptr, int dik, EUIMessages keyboard_action)
	{
		return ptr->self_type::inherited::OnKeyboardAction(dik, keyboard_action);
	}

	virtual void Update()
	{
		call_member<void>(this, "Update");
	}
	static void Update_static(inherited* ptr)
	{
		ptr->self_type::inherited::Update();
	}

	virtual bool Dispatch(int cmd, int param)
	{
		return call_member<bool>(this, "Dispatch", cmd, param);
	}
	static bool Dispatch_static(inherited* ptr, int cmd, int param)
	{
		return ptr->self_type::inherited::Dispatch(cmd, param);
	}
};

typedef CUIScriptWindowWrapper<CUIScriptWindow> CUIScriptWindowWrap;
