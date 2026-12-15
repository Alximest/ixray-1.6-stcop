#include "stdafx.h"
#include <luabind/luabind.hpp>
#include "UIWndCallback.h"
#include "UIWindow.h"
#include "../xrServerEntities/object_broker.h"
#include "../xrGame/callback_info.h"

bool event_comparer::operator ()(SCallbackInfo* i)
{
	if(i->m_event==evt)
	{
		return (i->m_control_ptr)?(i->m_control_ptr==pWnd) : (i->m_control_name==pWnd->WindowName());
	}else
		return false;
}

CUIWndCallback::~CUIWndCallback()
{
	delete_data(m_callbacks);
}

void CUIWndCallback::ClearCallbacks()
{
	delete_data(m_callbacks);
}

void CUIWndCallback::Register(CUIWindow* pChild)
{
	pChild->SetMessageTarget(ui_cast_window());
}

void CUIWndCallback::OnEvent(CUIWindow* pWnd, s16 msg, void* pData)
{
	if(!pWnd) return;
	event_comparer ec(pWnd, msg);

	xr_vector<SCallbackInfo> matched;
	matched.reserve(m_callbacks.size());
	for (CALLBACK_IT it = m_callbacks.begin(); it != m_callbacks.end(); ++it)
	{
		if (ec(*it))
			matched.push_back(**it);
	}

	for (SCallbackInfo& callback : matched)
	{
		callback.m_callback();
		if (callback.m_cpp_callback)
			callback.m_cpp_callback(pWnd, pData);
	}
}

SCallbackInfo*	CUIWndCallback::NewCallback ()
{
	m_callbacks.push_back( new SCallbackInfo() );
	return m_callbacks.back();
}

void CUIWndCallback::AddCallback(CUIWindow* pWnd, s16 evt, const void_function &f)
{
	SCallbackInfo* c	= NewCallback ();
	c->m_cpp_callback	= f;
	c->m_control_ptr	= pWnd;
	c->m_control_name	= "noname";
	c->m_event			= evt;
}

void CUIWndCallback::AddCallbackStr(const shared_str& control_id, s16 evt, const void_function &f)
{
	SCallbackInfo* c	= NewCallback ();
	c->m_cpp_callback	= f;
	c->m_control_ptr	= nullptr;
	c->m_control_name	= control_id;
	c->m_event			= evt;
}

void CUIWndCallback::AddCallback(const char* control_id, s16 evt, const luabind::functor<void>& functor)
{
	SCallbackInfo* c	= NewCallback ();
	c->m_callback.set	(functor);
	c->m_control_ptr	= nullptr;
	c->m_control_name	= control_id;
	c->m_event			= evt;
}

void CUIWndCallback::AddCallback(const char* control_id, s16 evt, const luabind::functor<void>& functor, const luabind::object& object)
{
	SCallbackInfo* c	= NewCallback ();
	c->m_callback.set	(functor, object);
	c->m_control_ptr	= nullptr;
	c->m_control_name	= control_id;
	c->m_event			= evt;
}

void CUIWndCallback::RemoveCallback(const char* control_id, s16 evt)
{
	if (!control_id)
		return;

	for (CALLBACK_IT it = m_callbacks.begin(); it != m_callbacks.end(); )
	{
		SCallbackInfo* c = *it;
		if (c && !c->m_control_ptr && c->m_event == evt && xr_strcmp(c->m_control_name.c_str(), control_id) == 0)
		{
			delete c;
			it = m_callbacks.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void CUIWndCallback::RemoveCallbacks(const char* control_id)
{
	if (!control_id)
		return;

	for (CALLBACK_IT it = m_callbacks.begin(); it != m_callbacks.end(); )
	{
		SCallbackInfo* c = *it;
		if (c && !c->m_control_ptr && xr_strcmp(c->m_control_name.c_str(), control_id) == 0)
		{
			delete c;
			it = m_callbacks.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void CUIWndCallback::RemoveCallback(CUIWindow* pWnd, s16 evt)
{
	if (!pWnd)
		return;

	for (CALLBACK_IT it = m_callbacks.begin(); it != m_callbacks.end(); )
	{
		SCallbackInfo* c = *it;
		if (c && c->m_control_ptr == pWnd && c->m_event == evt)
		{
			delete c;
			it = m_callbacks.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void CUIWndCallback::RemoveCallback(const char* control_id, s16 evt, const luabind::functor<void>& functor)
{
	if (!control_id)
		return;

	CScriptCallbackEx<void> target;
	target.set(functor);

	for (CALLBACK_IT it = m_callbacks.begin(); it != m_callbacks.end(); ++it)
	{
		SCallbackInfo* c = *it;
		if (c && !c->m_control_ptr && c->m_event == evt &&
			xr_strcmp(c->m_control_name.c_str(), control_id) == 0 && c->m_callback == target)
		{
			delete c;
			m_callbacks.erase(it);
			return;
		}
	}
}

void CUIWndCallback::RemoveCallback(const char* control_id, s16 evt, const luabind::functor<void>& functor, const luabind::object& object)
{
	if (!control_id)
		return;

	CScriptCallbackEx<void> target;
	target.set(functor, object);

	for (CALLBACK_IT it = m_callbacks.begin(); it != m_callbacks.end(); ++it)
	{
		SCallbackInfo* c = *it;
		if (c && !c->m_control_ptr && c->m_event == evt &&
			xr_strcmp(c->m_control_name.c_str(), control_id) == 0 && c->m_callback == target)
		{
			delete c;
			m_callbacks.erase(it);
			return;
		}
	}
}
