#include "stdafx.h"
#include "UIScriptWindow.h"
#include "UIScriptWindowWrapper.h"
#include "../Widgets/UIDialogWnd.h"
#include "../Widgets/UITabControl.h"
#include "../Widgets/UIScrollView.h"
#include "../Widgets/UI3tButton.h"
#include <luabind/luabind.hpp>

using namespace luabind;

UI_API CDialogHolder* CurrentDialogHolder();

namespace
{
	CDialogHolder* GetCurrentDialogHolder_script()
	{
		return CurrentDialogHolder();
	}
}

#pragma optimize("s",on)
void CUIScriptWindow::script_register(lua_State *L)
{
	module(L)
	[
		class_<CUIScriptWindow, CUIDialogWnd, CUIScriptWindowWrap>("CUIScriptWindow")
			.def(							constructor<>())
			.def("InitFromXml",				&CUIScriptWindow::InitFromXml)
			.def("SetXmlSubfolder",		&CUIScriptWindow::SetXmlSubfolder)
			.def("SetMinSize",				&CUIScriptWindow::SetMinSize)
			.def("SetMaxSize",				&CUIScriptWindow::SetMaxSize)
			.def("SetSizeRelative",			&CUIScriptWindow::SetSizeRelative)
			.def("SetAnchor",				&CUIScriptWindow::SetAnchor_script)
			.def("SetInitialPos",			&CUIScriptWindow::SetInitialPos)
			.def("Center",					&CUIScriptWindow::Center)
			.def("SetDraggable",			&CUIScriptWindow::SetDraggable)
			.def("IsDraggable",			&CUIScriptWindow::IsDraggable)
			.def("SetResizable",			&CUIScriptWindow::SetResizable)
			.def("IsResizable",			&CUIScriptWindow::IsResizable)
			.def("GetMinSize",			&CUIScriptWindow::GetMinSize)
			.def("GetMaxSize",			&CUIScriptWindow::GetMaxSize)
			.def("IsModelShown",		&CUIScriptWindow::IsModelShown)
			.def("IsDescriptionShown",	&CUIScriptWindow::IsDescriptionShown)
			.def("GetModelRect",		&CUIScriptWindow::GetModelRect)
			.def("GetDescriptionRect",	&CUIScriptWindow::GetDescriptionRect)
			.def("SetTitle",				&CUIScriptWindow::SetTitle)
			.def("SetModel",				&CUIScriptWindow::SetModel)
			.def("SetModelRotation",		&CUIScriptWindow::SetModelRotation)
			.def("SetDescription",			&CUIScriptWindow::SetDescription)
			.def("SetCloseOnBack",			&CUIScriptWindow::SetCloseOnBack)
			.def("SetModelRect",			&CUIScriptWindow::SetModelRect)
			.def("SetDescriptionRect",	&CUIScriptWindow::SetDescriptionRect)
			.def("ShowModel",			&CUIScriptWindow::ShowModel)
			.def("ShowDescription",		&CUIScriptWindow::ShowDescription)
			.def("AddButton",				&CUIScriptWindow::AddButton)
			.def("RemoveButton",			&CUIScriptWindow::RemoveButton)
			.def("AddTab",					&CUIScriptWindow::AddTab)
			.def("RemoveTab",				&CUIScriptWindow::RemoveTab)
			.def("RenameTab",				&CUIScriptWindow::RenameTab)
			.def("GetTabContent",			&CUIScriptWindow::GetTabContent)
			.def("GetTabScrollView",		&CUIScriptWindow::GetTabScrollView)
			.def("SetActiveTab",			&CUIScriptWindow::SetActiveTab)
			.def("AddCallback",				(void (CUIScriptWindow::*)(const char*, s16, const luabind::functor<void>&)) &CUIScriptWindow::AddCallback_script)
			.def("AddCallback",				(void (CUIScriptWindow::*)(const char*, s16, const luabind::functor<void>&, const luabind::object&)) &CUIScriptWindow::AddCallback_script)
			.def("ClearCallbacks",			&CUIScriptWindow::ClearCallbacks_script)
			.def("RemoveCallback",			(void (CUIScriptWindow::*)(const char*, s16)) &CUIScriptWindow::RemoveCallback_script)
			.def("RemoveCallback",			(void (CUIScriptWindow::*)(const char*, s16, const luabind::functor<void>&)) &CUIScriptWindow::RemoveCallback_script)
			.def("RemoveCallback",			(void (CUIScriptWindow::*)(const char*, s16, const luabind::functor<void>&, const luabind::object&)) &CUIScriptWindow::RemoveCallback_script)
			.def("RemoveCallbacks",		&CUIScriptWindow::RemoveCallbacks_script)
			.def("SetWndSize",				(void (CUIScriptWindow::*)(const Fvector2&)) &CUIScriptWindow::SetWndSize_script)
			.def("SetWndSize",				(void (CUIScriptWindow::*)(float, float)) &CUIScriptWindow::SetWndSize_script)
			.def("SetWndRect",				(void (CUIScriptWindow::*)(Frect)) &CUIScriptWindow::SetWndRect_script)
			.def("SetWndRect",				(void (CUIScriptWindow::*)(float, float, float, float)) &CUIScriptWindow::SetWndRect_script)
			.def("SetWidth",				&CUIScriptWindow::SetWidth)
			.def("SetHeight",				&CUIScriptWindow::SetHeight)
			.def("OnKeyboard",				&CUIScriptWindow::OnKeyboardAction, &CUIScriptWindowWrap::OnKeyboard_static)
			.def("Update",					&CUIScriptWindow::Update, &CUIScriptWindowWrap::Update_static)
			.def("Dispatch",				&CUIScriptWindow::Dispatch, &CUIScriptWindowWrap::Dispatch_static),

		class_<enum_exporter<EWindowAnchor>>("ui_anchor")
			.enum_("anchor")
			[
				value("NONE",		int(EWindowAnchor::waNone)),
				value("LEFT",		int(EWindowAnchor::waLeft)),
				value("RIGHT",		int(EWindowAnchor::waRight)),
				value("TOP",		int(EWindowAnchor::waTop)),
				value("BOTTOM",		int(EWindowAnchor::waBottom)),
				value("CENTER",		int(EWindowAnchor::waCenter)),
				value("STRETCH",		int(EWindowAnchor::waStretch)),
				value("STRETCH_X",	int(EWindowAnchor::waStretchX)),
				value("STRETCH_Y",	int(EWindowAnchor::waStretchY))
			],

		def("GetHolder", &GetCurrentDialogHolder_script)
	];
}
