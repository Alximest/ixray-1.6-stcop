#pragma once

#include <luabind/luabind_api.h>

namespace luabind
{
	template<typename Ret>
	class functor;
	class LUABIND_API object;
}

struct SCallbackInfo;
class CUIWindow;

class UI_API CUIWndCallback
{
public:
	typedef xr_delegate<void(CUIWindow*,void*)> void_function;

private:
	typedef xr_vector<SCallbackInfo*>	CALLBACKS;
	typedef CALLBACKS::iterator			CALLBACK_IT;

private:
			CALLBACKS			m_callbacks;
			SCallbackInfo*		NewCallback			();


public:
	virtual						~CUIWndCallback		();
	void						ClearCallbacks		();
	virtual void				OnEvent				(CUIWindow* pWnd, s16 msg, void* pData = NULL);
			void				Register			(CUIWindow* pChild);
			void				AddCallback			(CUIWindow* pWnd, s16 evt, const void_function &f);
			void				AddCallbackStr		(const shared_str& control_id, s16 evt, const void_function &f);
			void				AddCallback			(const char* control_id, s16 evt, const luabind::functor<void>& functor);
			void				AddCallback			(const char* control_id, s16 evt, const luabind::functor<void>& functor, const luabind::object& object);
			void				RemoveCallback		(const char* control_id, s16 evt);
			void				RemoveCallback		(const char* control_id, s16 evt, const luabind::functor<void>& functor);
			void				RemoveCallback		(const char* control_id, s16 evt, const luabind::functor<void>& functor, const luabind::object& object);
			void				RemoveCallback		(CUIWindow* pWnd, s16 evt);
			void				RemoveCallbacks		(const char* control_id);

	virtual CUIWindow* ui_cast_window() { return nullptr; }
};
