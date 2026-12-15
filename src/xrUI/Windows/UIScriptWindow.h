#pragma once

#include "../Widgets/UIDialogWnd.h"
#include "../Widgets/UIWndCallback.h"
#include "UIWindowLayout.h"

class CUIFrameWindow;
class CUI3dStatic;
class CUIStatic;
class CUI3tButton;
class CUITabControl;
class CUITabButton;
class CUIScrollView;
class CUIScriptResizeOverlay;

class UI_API CUIScriptWindow :
	public CUIDialogWnd,
	public CUIWndCallback
{
	typedef CUIDialogWnd inherited;

	struct STabPage
	{
		shared_str		m_sId;
		CUIWindow*		m_pPage;
		CUIScrollView*	m_pScroll;
		CUITabButton*	m_pButton;
	};

	struct SButtonLayout
	{
		CUI3tButton*	m_pButton;
		EWindowAnchor	m_Anchor;
		Fvector2		m_MarginMin;
		Fvector2		m_MarginMax;
		Fvector2		m_Size;
	};

public:
						CUIScriptWindow				();
	virtual				~CUIScriptWindow			();

	virtual void		Update					();
	virtual void		Show					(bool status);
	virtual void		SendMessage				(CUIWindow* pWnd, s16 msg, void* pData = NULL);
	virtual bool		OnMouseAction			(float x, float y, EUIMessages mouse_action);
	virtual void		AttachChild				(CUIWindow* pChild);
	virtual void		SetWndSize				(const Fvector2& size);
	virtual void		SetWndRect				(const Frect& rect);
	virtual void		SetWidth				(float width);
	virtual void		SetHeight				(float height);
	virtual bool		OnKeyboardAction		(int dik, EUIMessages keyboard_action);
	virtual bool		OnGamepadKeyAction		(int id, EUIMessages gamepad_action);
	virtual bool		Dispatch				(int cmd, int param);
	virtual CUIWindow*	ui_cast_window			()								{ return this; }

			bool		InitFromXml				(const char* xmlFile, const char* node);
			void		SetXmlSubfolder			(const char* subfolder);

			void		SetMinSize				(float width, float height);
			void		SetMaxSize				(float width, float height);
			void		SetSizeRelative			(float widthFactor, float heightFactor);
			void		SetAnchor				(EWindowAnchor anchor, float margin);
			void		SetAnchor_script		(u32 anchor, float margin)			{ SetAnchor(static_cast<EWindowAnchor>(anchor), margin); }
			void		SetInitialPos			(float x, float y);
			void		Center					();
			void		SetDraggable			(bool draggable);
			bool		IsDraggable				() const							{ return m_bDraggable; }
			void		SetResizable			(bool resizable);
			bool		IsResizable				() const							{ return m_bResizable; }
			Fvector2	GetMinSize				() const							{ return m_Layout.GetMinSize(); }
			Fvector2	GetMaxSize				() const							{ return m_Layout.GetMaxSize(); }
			bool		IsModelShown			() const;
			bool		IsDescriptionShown		() const;
			Frect		GetModelRect			() const;
			Frect		GetDescriptionRect		() const;
			void		SetTitle				(const char* text);
			void		SetModel				(const char* visualName);
			void		SetModelRotation		(const Fvector& rotation);
			void		SetDescription			(const char* text);
			void		SetCloseOnBack			(bool enabled);
			void		ShowModel				(bool show);
			void		ShowDescription			(bool show);

			bool		AddTab					(const char* id, const char* caption);
			bool		RemoveTab				(const char* id);
			bool		RenameTab				(const char* id, const char* caption);
			CUIWindow*	GetTabContent			(const char* id) const;
			CUIScrollView* GetTabScrollView		(const char* id) const;
			void		SetActiveTab			(const char* id);
			void		SetModelRect			(float x, float y, float width, float height);
			void		SetDescriptionRect		(float x, float y, float width, float height);
			CUI3tButton* AddButton				(const char* templateRef, const char* id, const char* caption);
			bool		RemoveButton			(const char* id);

			void		AddCallback_script		(const char* control_id, s16 evt, const luabind::functor<void>& functor);
			void		AddCallback_script		(const char* control_id, s16 evt, const luabind::functor<void>& functor, const luabind::object& object);
			void		ClearCallbacks_script	();
			void		RemoveCallback_script	(const char* control_id, s16 evt);
			void		RemoveCallback_script	(const char* control_id, s16 evt, const luabind::functor<void>& functor);
			void		RemoveCallback_script	(const char* control_id, s16 evt, const luabind::functor<void>& functor, const luabind::object& object);
			void		RemoveCallbacks_script	(const char* control_id);

			void		SetWndSize_script		(const Fvector2& size)				{ SetWndSize(size); }
			void		SetWndSize_script		(float width, float height)			{ SetWndSize(Fvector2().set(width, height)); }
			void		SetWndRect_script		(Frect rect)						{ SetWndRect(rect); }
			void		SetWndRect_script		(float x, float y, float width, float height)
			{
				Frect rect;
				rect.set(x, y, x + width, y + height);
				SetWndRect(rect);
			}

private:
	STabPage*		FindTab					(const char* id);
	const STabPage*	FindTab					(const char* id) const;
			void		ApplyWindowLayout		();
			void		LayoutChildren			();
			void		LayoutTabButtons		();
			void		OnTabChanged			();
			void		BeginDrag				();
			void		UpdateDrag				();
			void		EndDrag					();
			void		BeginResize				(u32 edges, const Fvector2& cursor);
			void		UpdateResize			();
			void		EndResize				();
			void		BringResizeHandlesToFront	();
			void		EnsureModelWidget		();
			void		EnsureDescriptionWidget	();
			void		EnsureDescriptionText	();
			void		InitDescriptionFallback	();
			void		ReinitScrollBarSafe		(CUIScrollView* pScroll);

	CUIWindowLayout		m_Layout;
	CUIFrameWindow*		m_pFrame;
	CUIStatic*			m_pTitleBar;
	CUI3tButton*		m_pCloseButton;
	CUITabControl*		m_pTabControl;
	CUIStatic*			m_pResizeGrip;
	CUIScriptResizeOverlay*	m_pResizeOverlay;
	CUI3dStatic*		m_pModel;
	CUIScrollView*		m_pDescription;
	CUIStatic*			m_pDescriptionText;
	xr_vector<STabPage>	m_Tabs;
	xr_vector<SButtonLayout> m_Buttons;

	shared_str			m_sXmlFile;
	shared_str			m_sXmlNode;
	shared_str			m_sXmlSubfolder;
	shared_str			m_sTabButtonTemplate;

	Fvector2			m_TitlePos;
	Fvector2			m_TitleSize;
	float				m_fTitleRightMargin;
	Fvector2			m_ClosePos;
	Fvector2			m_CloseSize;
	float				m_fCloseRightMargin;
	Fvector2			m_TabPos;
	Fvector2			m_TabSize;
	float				m_fTabRightMargin;
	Fvector2			m_TabButtonSize;
	float				m_fTabSpacing;
	float				m_fTabButtonPadding;
	float				m_fTabButtonMinWidth;
	float				m_fTabButtonMaxWidth;
	Fvector2			m_ContentPos;
	Fvector2			m_ContentSize;
	float				m_fContentRightMargin;
	float				m_fContentBottomMargin;
	Fvector2			m_GripSize;
	float				m_fGripRightMargin;
	float				m_fGripBottomMargin;
	Fvector2			m_ModelPos;
	Fvector2			m_ModelSize;
	Fvector2			m_DescriptionPos;
	float				m_fDescriptionRightMargin;
	float				m_fDescriptionBottomMargin;

	Fvector2			m_DragOffset;
	Fvector2			m_ResizeStartCursor;
	Fvector2			m_ResizeStartPos;
	Fvector2			m_ResizeStartSize;
	u32					m_ResizeEdges;
	float				m_fResizeBorder;
	float				m_fResizeCorner;
	float				m_fMediaGap;

	bool				m_bDraggable;
	bool				m_bResizable;
	bool				m_bDragging;
	bool				m_bResizing;
	bool				m_bChildrenDirty;
	bool				m_bCloseOnBack;
	bool				m_bModelUseContentRect;
	bool				m_bMinSizeOverridden;
	bool				m_bMaxSizeOverridden;
	bool				m_bModelRectOverridden;
	bool				m_bDescriptionRectOverridden;
	bool				m_bDescriptionUseContentRect;
	bool				m_bDescriptionInitialized;
	bool				m_bHasResizeGrip;

	DECLARE_SCRIPT_REGISTER_FUNCTION
};
