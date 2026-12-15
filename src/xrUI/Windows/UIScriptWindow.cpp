#include "stdafx.h"
#include "UIScriptWindow.h"
#include "../Widgets/UIFrameWindow.h"
#include "../Widgets/UIStatic.h"
#include "../Widgets/UI3dStatic.h"
#include "../Widgets/UI3tButton.h"
#include "../Widgets/UITabControl.h"
#include "../Widgets/UITabButton.h"
#include "../Widgets/UIScrollView.h"
#include "../../xrEngine/xr_level_controller.h"
#include "../../xrEngine/xr_input.h"
#include "../../xrEngine/GameFont.h"
#include "../UIXmlInit.h"
#include "../UICursor.h"
#include "../ui_base.h"

namespace
{
	enum EResizeEdge
	{
		eResizeLeft		= 1u << 0,
		eResizeRight	= 1u << 1,
		eResizeTop		= 1u << 2,
		eResizeBottom	= 1u << 3
	};

	struct SResizeEventData
	{
		u32			m_Edges;
		Fvector2	m_Cursor;
	};

	bool LoadWindowXml(CUIXml& xml, const char* relativeFile, const char* subfolder)
	{
		if (!relativeFile || !relativeFile[0])
			return false;

		string_path file;
		if (subfolder && subfolder[0])
		{
			xr_sprintf(file, "windows\\%s\\%s", subfolder, relativeFile);
			if (xml.Load(CONFIG_PATH, UI_PATH, file))
				return true;
		}

		xr_sprintf(file, "windows\\%s", relativeFile);
		return xml.Load(CONFIG_PATH, UI_PATH, file);
	}

	EUICursorShape CursorShapeFromEdges(u32 edges)
	{
		const bool left = (edges & eResizeLeft) != 0;
		const bool right = (edges & eResizeRight) != 0;
		const bool top = (edges & eResizeTop) != 0;
		const bool bottom = (edges & eResizeBottom) != 0;

		if ((left || right) && (top || bottom))
		{
			if ((left && top) || (right && bottom))
				return EUICursorShape::ResizeNWSE;
			return EUICursorShape::ResizeNESW;
		}
		if (left || right)
			return EUICursorShape::ResizeH;
		if (top || bottom)
			return EUICursorShape::ResizeV;
		return EUICursorShape::Default;
	}

	bool InitButtonFromTemplate(const char* templateRef, const char* defaultNode, CUI3tButton* pButton, const char* subfolder)
	{
		if (!templateRef || !templateRef[0] || !pButton)
			return false;

		string_path file;
		string_path node;
		const char* separator = strchr(templateRef, ':');
		if (separator)
		{
			const size_t fileLength = size_t(separator - templateRef);
			if (fileLength == 0 || fileLength >= sizeof(file))
				return false;
			if (xr_strlen(templateRef) >= sizeof(file))
				return false;
			xr_strcpy(file, templateRef);
			file[fileLength] = 0;
			if (xr_strlen(separator + 1) >= sizeof(node))
				return false;
			xr_strcpy(node, separator + 1);
		}
		else
		{
			if (xr_strlen(templateRef) >= sizeof(file))
				return false;
			xr_strcpy(file, templateRef);
			xr_strcpy(node, defaultNode ? defaultNode : "");
		}

		if (!node[0])
			return false;

		CUIXml xml;
		if (!LoadWindowXml(xml, file, subfolder))
			return false;
		if (!xml.NavigateToNode(node, 0))
			return false;

		return CUIXmlInit::Init3tButton(xml, node, 0, pButton, false);
	}

	bool HasWindowAnchor(EWindowAnchor anchor, EWindowAnchor flag)
	{
		return (static_cast<u32>(anchor) & static_cast<u32>(flag)) != 0;
	}

	EWindowAnchor ParseButtonAnchor(const char* text)
	{
		if (!text || !text[0])
			return EWindowAnchor::waNone;

		char lower[256];
		size_t length = xr_strlen(text);
		if (length >= sizeof(lower))
			length = sizeof(lower) - 1;
		for (size_t i = 0; i < length; ++i)
		{
			char c = text[i];
			if (c >= 'A' && c <= 'Z')
				c = char(c - 'A' + 'a');
			lower[i] = c;
		}
		lower[length] = 0;

		u32 mask = 0;
		if (strstr(lower, "left")) mask |= static_cast<u32>(EWindowAnchor::waLeft);
		if (strstr(lower, "right")) mask |= static_cast<u32>(EWindowAnchor::waRight);
		if (strstr(lower, "top")) mask |= static_cast<u32>(EWindowAnchor::waTop);
		if (strstr(lower, "bottom")) mask |= static_cast<u32>(EWindowAnchor::waBottom);
		if (strstr(lower, "center")) mask |= static_cast<u32>(EWindowAnchor::waCenter);

		const bool stretchX = strstr(lower, "stretch_x") != nullptr;
		const bool stretchY = strstr(lower, "stretch_y") != nullptr;
		if (stretchX) mask |= static_cast<u32>(EWindowAnchor::waStretchX);
		if (stretchY) mask |= static_cast<u32>(EWindowAnchor::waStretchY);
		if (strstr(lower, "stretch") && !stretchX && !stretchY)
			mask |= static_cast<u32>(EWindowAnchor::waStretchX) | static_cast<u32>(EWindowAnchor::waStretchY);

		return static_cast<EWindowAnchor>(mask);
	}

	EWindowAnchor ReadButtonTemplateAnchor(const char* templateRef, const char* subfolder)
	{
		if (!templateRef || !templateRef[0])
			return EWindowAnchor::waNone;

		string_path file;
		string_path node;
		const char* separator = strchr(templateRef, ':');
		if (separator)
		{
			const size_t fileLength = size_t(separator - templateRef);
			if (fileLength == 0 || fileLength >= sizeof(file) || xr_strlen(templateRef) >= sizeof(file))
				return EWindowAnchor::waNone;
			xr_strcpy(file, templateRef);
			file[fileLength] = 0;
			if (xr_strlen(separator + 1) >= sizeof(node))
				return EWindowAnchor::waNone;
			xr_strcpy(node, separator + 1);
		}
		else
		{
			if (xr_strlen(templateRef) >= sizeof(file))
				return EWindowAnchor::waNone;
			xr_strcpy(file, templateRef);
			xr_strcpy(node, "button");
		}
		if (!node[0])
			return EWindowAnchor::waNone;

		CUIXml xml;
		if (!LoadWindowXml(xml, file, subfolder))
			return EWindowAnchor::waNone;
		if (!xml.NavigateToNode(node, 0))
			return EWindowAnchor::waNone;
		return ParseButtonAnchor(xml.ReadAttrib(node, 0, "anchor", nullptr));
	}

	class CUIScriptTitleBar : public CUIStatic
	{
		typedef CUIStatic inherited;
	public:
		virtual bool OnMouseAction(float x, float y, EUIMessages mouse_action)
		{
			switch (mouse_action)
			{
			case WINDOW_LBUTTON_DOWN:
			case WINDOW_MOUSE_MOVE:
			case WINDOW_LBUTTON_UP:
				if (GetMessageTarget() != nullptr)
				{
					GetMessageTarget()->SendMessage(this, static_cast<s16>(mouse_action), nullptr);
					return true;
				}
				break;
			default:
				break;
			}
			return inherited::OnMouseAction(x, y, mouse_action);
		}

		virtual void SendMessage(CUIWindow* pWnd, s16 msg, void* pData)
		{
			if (msg == WINDOW_MOUSE_CAPTURE_LOST && GetMessageTarget() != nullptr)
			{
				GetMessageTarget()->SendMessage(this, msg, pData);
				return;
			}
			inherited::SendMessage(pWnd, msg, pData);
		}
	};

	class CUIScriptTabPage : public CUIWindow
	{
		typedef CUIWindow inherited;
	public:
		CUIScriptTabPage(CUIWindow* pOwner, CUIScrollView* pScroll)
			: m_pOwner(pOwner), m_pScroll(pScroll) {}

		virtual void AttachChild(CUIWindow* pChild)
		{
			if (!pChild)
				return;

			if (m_pScroll && pChild != m_pScroll)
			{
				m_pScroll->AddWindow(pChild, false);
				if (m_pOwner)
					pChild->SetMessageTarget(m_pOwner);
				return;
			}

			inherited::AttachChild(pChild);
		}

	private:
		CUIWindow*		m_pOwner;
		CUIScrollView*	m_pScroll;
	};

	void RemoveWindowCallbacks(CUIWndCallback* pCallback, CUIWindow* pWnd)
	{
		if (!pCallback || !pWnd)
			return;

		if (pWnd->WindowName().size() > 0)
			pCallback->RemoveCallbacks(pWnd->WindowName().c_str());

		for (CUIWindow* pChild : pWnd->GetChildWndList())
			RemoveWindowCallbacks(pCallback, pChild);
	}
}

class CUIScriptResizeOverlay : public CUIWindow
{
	typedef CUIWindow inherited;
public:
	CUIScriptResizeOverlay()
		: m_fBorder(5.0f), m_fCorner(12.0f), m_bResizing(false), m_bHasExcludeRect(false) {}

	void SetResizeConfig(float border, float corner)
	{
		m_fBorder = std::max(1.0f, border);
		m_fCorner = std::max(1.0f, corner);
	}

	bool IsResizing() const { return m_bResizing; }
	void CancelResize() { m_bResizing = false; }
	u32 GetEdgesAt(float x, float y) const { return HitTest(x, y); }
	void SetExcludeRect(const Frect& rect) { m_ExcludeRect = rect; m_bHasExcludeRect = true; }

	virtual void SendMessage(CUIWindow* pWnd, s16 msg, void* pData)
	{
		if (msg == WINDOW_MOUSE_CAPTURE_LOST && GetMessageTarget() != nullptr)
		{
			GetMessageTarget()->SendMessage(this, msg, pData);
			return;
		}
		inherited::SendMessage(pWnd, msg, pData);
	}

	virtual bool OnMouseAction(float x, float y, EUIMessages mouse_action)
	{
		if (mouse_action == WINDOW_MOUSE_MOVE && m_bResizing)
		{
			if (GetMessageTarget() != nullptr)
				GetMessageTarget()->SendMessage(this, static_cast<s16>(WINDOW_MOUSE_MOVE), nullptr);
			return true;
		}

		if (mouse_action == WINDOW_LBUTTON_UP && m_bResizing)
		{
			m_bResizing = false;
			if (GetMessageTarget() != nullptr)
				GetMessageTarget()->SendMessage(this, static_cast<s16>(WINDOW_LBUTTON_UP), nullptr);
			return true;
		}

		if (mouse_action == WINDOW_LBUTTON_DOWN)
		{
			const u32 edges = HitTest(x, y);
			if (edges != 0 && GetMessageTarget() != nullptr)
			{
				SResizeEventData data;
				data.m_Edges = edges;
				data.m_Cursor = GetUICursor().GetCursorPosition();
				m_bResizing = true;
				GetMessageTarget()->SendMessage(this, static_cast<s16>(WINDOW_LBUTTON_DOWN), &data);
				return true;
			}
		}

		return inherited::OnMouseAction(x, y, mouse_action);
	}

private:
	u32 HitTest(float x, float y) const
	{
		const Fvector2 size = GetWndSize();
		if (size.x <= 0.0f || size.y <= 0.0f)
			return 0;
		if (x < 0.0f || y < 0.0f || x > size.x || y > size.y)
			return 0;

		if (m_bHasExcludeRect)
		{
			Fvector2 pt;
			pt.set(x, y);
			if (m_ExcludeRect.in(pt))
				return 0;
		}

		bool left	= (x <= m_fBorder);
		bool right	= (x >= size.x - m_fBorder);
		bool top	= (y <= m_fBorder);
		bool bottom	= (y >= size.y - m_fBorder);

		if (y <= m_fCorner && x <= m_fCorner)
		{
			left = true;
			top = true;
		}
		else if (y <= m_fCorner && x >= size.x - m_fCorner)
		{
			right = true;
			top = true;
		}
		else if (y >= size.y - m_fCorner && x <= m_fCorner)
		{
			left = true;
			bottom = true;
		}
		else if (y >= size.y - m_fCorner && x >= size.x - m_fCorner)
		{
			right = true;
			bottom = true;
		}

		if (left && right)
		{
			if (x < size.x * 0.5f)
				right = false;
			else
				left = false;
		}
		if (top && bottom)
		{
			if (y < size.y * 0.5f)
				bottom = false;
			else
				top = false;
		}

		u32 edges = 0;
		if (left) edges |= eResizeLeft;
		if (right) edges |= eResizeRight;
		if (top) edges |= eResizeTop;
		if (bottom) edges |= eResizeBottom;
		return edges;
	}

	float	m_fBorder;
	float	m_fCorner;
	bool	m_bResizing;
	Frect	m_ExcludeRect;
	bool	m_bHasExcludeRect;
};

CUIScriptWindow::CUIScriptWindow()
	: m_pFrame(nullptr),
	  m_pTitleBar(nullptr),
	  m_pCloseButton(nullptr),
	  m_pTabControl(nullptr),
	  m_pResizeGrip(nullptr),
	  m_pResizeOverlay(nullptr),
	  m_pModel(nullptr),
	  m_pDescription(nullptr),
	  m_pDescriptionText(nullptr),
	  m_fTitleRightMargin(8.0f),
	  m_fCloseRightMargin(8.0f),
	  m_fTabRightMargin(8.0f),
	  m_fTabSpacing(2.0f),
	  m_fTabButtonPadding(12.0f),
	  m_fTabButtonMinWidth(0.0f),
	  m_fTabButtonMaxWidth(0.0f),
	  m_fContentRightMargin(8.0f),
	  m_fContentBottomMargin(8.0f),
	  m_fGripRightMargin(8.0f),
	  m_fGripBottomMargin(8.0f),
	  m_fDescriptionRightMargin(8.0f),
	  m_fDescriptionBottomMargin(8.0f),
	  m_bDraggable(true),
	  m_bResizable(true),
	  m_bDragging(false),
	  m_bResizing(false),
	  m_bChildrenDirty(true),
	  m_bCloseOnBack(false),
	  m_bModelUseContentRect(false),
	  m_bMinSizeOverridden(false),
	  m_bMaxSizeOverridden(false),
	  m_bModelRectOverridden(false),
	  m_bDescriptionRectOverridden(false),
	  m_bDescriptionUseContentRect(true),
	  m_bDescriptionInitialized(false),
	  m_bHasResizeGrip(false)
{
	m_TitlePos.set			(8.0f, 8.0f);
	m_TitleSize.set			(200.0f, 24.0f);
	m_ClosePos.set			(456.0f, 8.0f);
	m_CloseSize.set			(24.0f, 24.0f);
	m_TabPos.set			(8.0f, 36.0f);
	m_TabSize.set			(300.0f, 28.0f);
	m_TabButtonSize.set		(120.0f, 28.0f);
	m_ContentPos.set		(8.0f, 68.0f);
	m_ContentSize.set		(300.0f, 200.0f);
	m_GripSize.set			(16.0f, 16.0f);
	m_ModelPos.set			(0.0f, 0.0f);
	m_ModelSize.set			(0.0f, 0.0f);
	m_DescriptionPos.set	(0.0f, 0.0f);
	m_DragOffset.set		(0.0f, 0.0f);
	m_ResizeStartCursor.set	(0.0f, 0.0f);
	m_ResizeStartPos.set	(0.0f, 0.0f);
	m_ResizeStartSize.set	(0.0f, 0.0f);
	m_ResizeEdges			= 0;
	m_fResizeBorder			= 5.0f;
	m_fResizeCorner			= 12.0f;
	m_fMediaGap				= 8.0f;

	m_pFrame = new CUIFrameWindow();
	m_pFrame->SetAutoDelete(true);
	m_pFrame->SetWindowName("frame");
	AttachChild(m_pFrame);
	Register(m_pFrame);

	m_pTitleBar = new CUIScriptTitleBar();
	m_pTitleBar->SetAutoDelete(true);
	m_pTitleBar->SetWindowName("title_bar");
	AttachChild(m_pTitleBar);
	Register(m_pTitleBar);

	m_pCloseButton = new CUI3tButton();
	m_pCloseButton->SetAutoDelete(true);
	m_pCloseButton->SetWindowName("btn_close");
	AttachChild(m_pCloseButton);
	Register(m_pCloseButton);

	m_pTabControl = new CUITabControl();
	m_pTabControl->SetAutoDelete(true);
	m_pTabControl->SetWindowName("tabs");
	AttachChild(m_pTabControl);
	Register(m_pTabControl);

	m_pResizeGrip = new CUIStatic();
	m_pResizeGrip->SetAutoDelete(true);
	m_pResizeGrip->SetWindowName("resize_grip");
	AttachChild(m_pResizeGrip);
	Register(m_pResizeGrip);

	m_pResizeOverlay = new CUIScriptResizeOverlay();
	m_pResizeOverlay->SetAutoDelete(true);
	m_pResizeOverlay->SetWindowName("resize_overlay");
	m_pResizeOverlay->SetResizeConfig(m_fResizeBorder, m_fResizeCorner);
	AttachChild(m_pResizeOverlay);
	Register(m_pResizeOverlay);

	SetResizable(m_bResizable);
	SetWndSize(Fvector2().set(480.0f, 360.0f));
}

CUIScriptWindow::~CUIScriptWindow()
{}

void CUIScriptWindow::Update()
{
	if ((m_bDragging || m_bResizing) && pInput != nullptr && !pInput->LeftMouseButtonPressed())
	{
		if (m_bDragging)
			EndDrag();
		if (m_bResizing)
			EndResize();
	}

	ApplyWindowLayout();
	inherited::Update();
}

void CUIScriptWindow::Show(bool status)
{
	if (!status)
	{
		if (m_bDragging)
			EndDrag();
		if (m_bResizing)
			EndResize();
		GetUICursor().SetCursorShape(EUICursorShape::Default);
	}
	inherited::Show(status);
}

bool CUIScriptWindow::OnMouseAction(float x, float y, EUIMessages mouse_action)
{
	if (m_bDragging)
	{
		if (mouse_action == WINDOW_MOUSE_MOVE)
		{
			UpdateDrag();
			return true;
		}
		if (mouse_action == WINDOW_LBUTTON_UP)
		{
			EndDrag();
			return true;
		}
	}

	if (m_bResizing)
	{
		if (mouse_action == WINDOW_MOUSE_MOVE)
		{
			UpdateResize();
			return true;
		}
		if (mouse_action == WINDOW_LBUTTON_UP)
		{
			EndResize();
			return true;
		}
	}

	if (mouse_action == WINDOW_MOUSE_MOVE && m_pResizeOverlay && m_bResizable)
	{
		const Fvector2 wndPos = GetWndPos();
		const Fvector2 wndSize = GetWndSize();
		const float localX = x - wndPos.x;
		const float localY = y - wndPos.y;
		u32 edges = 0;
		if (localX >= 0.0f && localY >= 0.0f && localX <= wndSize.x && localY <= wndSize.y)
			edges = m_pResizeOverlay->GetEdgesAt(localX, localY);
		GetUICursor().SetCursorShape(CursorShapeFromEdges(edges));
	}

	return inherited::OnMouseAction(x, y, mouse_action);
}

void CUIScriptWindow::SendMessage(CUIWindow* pWnd, s16 msg, void* pData)
{
	if (msg == WINDOW_MOUSE_CAPTURE_LOST)
	{
		if (pWnd == m_pTitleBar && m_bDragging)
			m_bDragging = false;
		if (pWnd == m_pResizeOverlay && m_bResizing)
		{
			m_bResizing = false;
			m_ResizeEdges = 0;
			m_pResizeOverlay->CancelResize();
		}
	}

	if (pWnd == m_pCloseButton && msg == BUTTON_CLICKED)
	{
		CUIWndCallback::OnEvent(pWnd, msg, pData);
		HideDialog();
		return;
	}

	if (pWnd == m_pTabControl && msg == TAB_CHANGED)
	{
		OnTabChanged();
	}
	else if (pWnd == m_pTitleBar)
	{
		if (msg == WINDOW_LBUTTON_DOWN)
		{
			if (m_bDraggable)
				BeginDrag();
		}
		else if (msg == WINDOW_MOUSE_MOVE)
		{
			if (m_bDragging)
				UpdateDrag();
		}
		else if (msg == WINDOW_LBUTTON_UP)
		{
			if (m_bDragging)
				EndDrag();
		}
	}
	else if (pWnd == m_pResizeOverlay)
	{
		if (msg == WINDOW_LBUTTON_DOWN && m_bResizable && pData)
		{
			const SResizeEventData* pResizeData = static_cast<const SResizeEventData*>(pData);
			BeginResize(pResizeData->m_Edges, pResizeData->m_Cursor);
		}
		else if (msg == WINDOW_MOUSE_MOVE && m_bResizing)
		{
			UpdateResize();
		}
		else if (msg == WINDOW_LBUTTON_UP && m_bResizing)
		{
			EndResize();
		}
	}

	CUIWndCallback::OnEvent(pWnd, msg, pData);
}

void CUIScriptWindow::AttachChild(CUIWindow* pChild)
{
	inherited::AttachChild(pChild);
	if (pChild)
		pChild->SetMessageTarget(this);
}

void CUIScriptWindow::SetWndSize(const Fvector2& size)
{
	inherited::SetWndSize(m_Layout.ClampSize(size));
	m_bChildrenDirty = true;
}

void CUIScriptWindow::SetWndRect(const Frect& rect)
{
	SetWndPos(Fvector2().set(rect.x1, rect.y1));
	SetWndSize(Fvector2().set(rect.x2 - rect.x1, rect.y2 - rect.y1));
}

void CUIScriptWindow::SetWidth(float width)
{
	Fvector2 size = GetWndSize();
	size.x = width;
	SetWndSize(size);
}

void CUIScriptWindow::SetHeight(float height)
{
	Fvector2 size = GetWndSize();
	size.y = height;
	SetWndSize(size);
}

bool CUIScriptWindow::OnKeyboardAction(int dik, EUIMessages keyboard_action)
{
	if (m_bCloseOnBack && keyboard_action == WINDOW_KEY_PRESSED &&
		(is_binded(kUI_BACK, dik) || is_binded(kQUIT, dik)))
	{
		HideDialog();
		return true;
	}

	return inherited::OnKeyboardAction(dik, keyboard_action);
}

bool CUIScriptWindow::OnGamepadKeyAction(int id, EUIMessages gamepad_action)
{
	if (m_bCloseOnBack && gamepad_action == WINDOW_KEY_PRESSED &&
		(is_binded(kUI_BACK, id) || is_binded(kUI_HINT, id)))
	{
		HideDialog();
		return true;
	}

	return inherited::OnGamepadKeyAction(id, gamepad_action);
}

bool CUIScriptWindow::Dispatch(int cmd, int param)
{
	return inherited::Dispatch(cmd, param);
}

bool CUIScriptWindow::InitFromXml(const char* xmlFile, const char* node)
{
	if (!xmlFile || !xmlFile[0] || !node || !node[0])
		return false;

	CUIXml xml;
	if (!LoadWindowXml(xml, xmlFile, m_sXmlSubfolder.c_str()))
		return false;

	if (!xml.NavigateToNode(node, 0))
		return false;

	m_sXmlFile = xmlFile;
	m_sXmlNode = node;

	CUIXmlInit::InitWindow(xml, node, 0, this);
	if (GetWidth() <= 0.0f || GetHeight() <= 0.0f)
		SetWndSize(Fvector2().set(480.0f, 360.0f));

	if (!m_bMinSizeOverridden)
	{
		const float minWidth = xml.ReadAttribFlt(node, 0, "min_width", 0.0f);
		const float minHeight = xml.ReadAttribFlt(node, 0, "min_height", 0.0f);
		m_Layout.SetMinSize(minWidth, minHeight);
	}
	if (!m_bMaxSizeOverridden)
	{
		const float maxWidth = xml.ReadAttribFlt(node, 0, "max_width", 0.0f);
		const float maxHeight = xml.ReadAttribFlt(node, 0, "max_height", 0.0f);
		m_Layout.SetMaxSize(maxWidth, maxHeight);
	}
	m_fMediaGap = std::max(0.0f, xml.ReadAttribFlt(node, 0, "media_gap", m_fMediaGap));

	string256 path;
	bool hasTitle = false;
	bool hasClose = false;
	bool hasTabs = false;
	bool hasContent = false;
	bool hasGrip = false;

	xr_strconcat(path, node, ":frame");
	if (xml.NavigateToNode(path, 0))
		CUIXmlInit::InitFrameWindow(xml, path, 0, m_pFrame, false);

	xr_strconcat(path, node, ":title");
	if (xml.NavigateToNode(path, 0))
	{
		hasTitle = CUIXmlInit::InitStatic(xml, path, 0, m_pTitleBar, false);
		if (m_pTitleBar->WindowName().size() == 0)
			m_pTitleBar->SetWindowName("title_bar");
	}

	xr_strconcat(path, node, ":close");
	bool closeStyled = false;
	if (xml.NavigateToNode(path, 0))
	{
		const char* closeTemplate = xml.ReadAttrib(path, 0, "template", nullptr);
		if (closeTemplate && closeTemplate[0])
		{
			closeStyled = InitButtonFromTemplate(closeTemplate, "close", m_pCloseButton, m_sXmlSubfolder.c_str());
			if (closeStyled)
			{
				Fvector2 pos = m_pCloseButton->GetWndPos();
				Fvector2 size = m_pCloseButton->GetWndSize();
				pos.x = xml.ReadAttribFlt(path, 0, "x", pos.x);
				pos.y = xml.ReadAttribFlt(path, 0, "y", pos.y);
				size.x = xml.ReadAttribFlt(path, 0, "width", size.x);
				size.y = xml.ReadAttribFlt(path, 0, "height", size.y);
				m_pCloseButton->SetWndPos(pos);
				m_pCloseButton->SetWndSize(size);
				hasClose = true;
			}
		}
		if (!closeStyled)
		{
			closeStyled = CUIXmlInit::Init3tButton(xml, path, 0, m_pCloseButton, false);
			hasClose = closeStyled;
		}
	}
	else
	{
		Msg("! [UI] CUIScriptWindow: node <%s:close> not found in [%s], using default close template", node, xmlFile);
		closeStyled = InitButtonFromTemplate("templates\\buttons.xml:close", "close", m_pCloseButton, m_sXmlSubfolder.c_str());
		if (closeStyled)
			m_CloseSize = m_pCloseButton->GetWndSize();
	}
	m_pCloseButton->SetWindowName("btn_close");
	if (!closeStyled)
		m_pCloseButton->SetText("X");

	xr_strconcat(path, node, ":tabs");
	if (xml.NavigateToNode(path, 0))
	{
		hasTabs = CUIXmlInit::InitTabControl(xml, path, 0, m_pTabControl);
		if (m_pTabControl->WindowName().size() == 0)
			m_pTabControl->SetWindowName("tabs");
		m_fTabSpacing = xml.ReadAttribFlt(path, 0, "spacing", m_fTabSpacing);
	}
	else
	{
		m_pTabControl->SetWindowName("tabs");
	}

	xr_strconcat(path, node, ":tab_button");
	m_sTabButtonTemplate = "";
	if (xml.NavigateToNode(path, 0))
	{
		Fvector2 buttonSize;
		buttonSize.set(xml.ReadAttribFlt(path, 0, "width", m_TabButtonSize.x),
			xml.ReadAttribFlt(path, 0, "height", m_TabButtonSize.y));
		if (buttonSize.x > 0.0f && buttonSize.y > 0.0f)
			m_TabButtonSize = buttonSize;
		m_fTabButtonPadding = std::max(0.0f, xml.ReadAttribFlt(path, 0, "padding", m_fTabButtonPadding));
		m_fTabButtonMinWidth = std::max(0.0f, xml.ReadAttribFlt(path, 0, "min_width", m_fTabButtonMinWidth));
		m_fTabButtonMaxWidth = std::max(0.0f, xml.ReadAttribFlt(path, 0, "max_width", m_fTabButtonMaxWidth));
		const char* tabButtonTemplate = xml.ReadAttrib(path, 0, "template", nullptr);
		if (tabButtonTemplate && tabButtonTemplate[0])
			m_sTabButtonTemplate = tabButtonTemplate;
	}
	else
	{
		Msg("! [UI] CUIScriptWindow: node <%s:tab_button> not found in [%s], using default tab style", node, xmlFile);
	}

	xr_strconcat(path, node, ":content");
	if (xml.NavigateToNode(path, 0))
	{
		Frect rect = CUIXmlInit::GetFRect(xml, path, 0);
		if (rect.width() > 0.0f && rect.height() > 0.0f)
		{
			hasContent = true;
			m_ContentPos.set(rect.x1, rect.y1);
			m_ContentSize.set(rect.width(), rect.height());
			m_fContentRightMargin = std::max(0.0f, GetWidth() - rect.x2);
			m_fContentBottomMargin = std::max(0.0f, GetHeight() - rect.y2);
		}
	}

	xr_strconcat(path, node, ":grip");
	if (xml.NavigateToNode(path, 0))
	{
		hasGrip = CUIXmlInit::InitStatic(xml, path, 0, m_pResizeGrip, false);
		if (m_pResizeGrip->WindowName().size() == 0)
			m_pResizeGrip->SetWindowName("resize_grip");
	}
	m_bHasResizeGrip = hasGrip;

	xr_strconcat(path, node, ":resize");
	if (xml.NavigateToNode(path, 0))
	{
		m_fResizeBorder = std::max(1.0f, xml.ReadAttribFlt(path, 0, "border", m_fResizeBorder));
		m_fResizeCorner = std::max(1.0f, xml.ReadAttribFlt(path, 0, "corner", m_fResizeCorner));
	}
	if (m_pResizeOverlay)
		m_pResizeOverlay->SetResizeConfig(m_fResizeBorder, m_fResizeCorner);

	const float wndWidth = GetWidth();
	const float wndHeight = GetHeight();

	if (hasTitle)
	{
		m_TitlePos = m_pTitleBar->GetWndPos();
		m_TitleSize = m_pTitleBar->GetWndSize();
		m_fTitleRightMargin = std::max(0.0f, wndWidth - (m_TitlePos.x + m_TitleSize.x));
	}

	if (hasClose)
	{
		m_ClosePos = m_pCloseButton->GetWndPos();
		m_CloseSize = m_pCloseButton->GetWndSize();
		m_fCloseRightMargin = std::max(0.0f, wndWidth - (m_ClosePos.x + m_CloseSize.x));
	}

	if (hasTabs)
	{
		m_TabPos = m_pTabControl->GetWndPos();
		m_TabSize = m_pTabControl->GetWndSize();
		m_fTabRightMargin = std::max(0.0f, wndWidth - (m_TabPos.x + m_TabSize.x));
	}

	if (hasGrip)
	{
		const Fvector2 gripPos = m_pResizeGrip->GetWndPos();
		m_GripSize = m_pResizeGrip->GetWndSize();
		m_fGripRightMargin = std::max(0.0f, wndWidth - (gripPos.x + m_GripSize.x));
		m_fGripBottomMargin = std::max(0.0f, wndHeight - (gripPos.y + m_GripSize.y));
	}

	if (!hasContent)
	{
		m_ContentPos.set(m_TabPos.x, m_TabPos.y + m_TabSize.y);
	}

	xr_strconcat(path, node, ":model");
	if (xml.NavigateToNode(path, 0))
	{
		EnsureModelWidget();
		CUIXmlInit::InitStatic(xml, path, 0, m_pModel, false);
		m_pModel->TextureOff();
		m_pModel->Show(true);
		if (!m_bModelRectOverridden)
		{
			m_bModelUseContentRect = false;
			m_ModelPos = m_pModel->GetWndPos();
			m_ModelSize = m_pModel->GetWndSize();
		}
	}
	else
	{
		Msg("! [UI] CUIScriptWindow: node <%s:model> not found in [%s], using fallback geometry", node, xmlFile);
		if (m_pModel)
			m_pModel->Show(false);
	}

	xr_strconcat(path, node, ":description");
	if (xml.NavigateToNode(path, 0))
	{
		EnsureDescriptionWidget();
		m_bDescriptionInitialized = CUIXmlInit::InitScrollView(xml, path, 0, m_pDescription, false);
		m_pDescription->Show(true);
		EnsureDescriptionText();

		string256 fontPath;
		xr_strconcat(fontPath, path, ":font");
		u32 color = 0;
		CGameFont* font = nullptr;
		if (CUIXmlInit::InitFont(xml, fontPath, 0, color, font) && font)
		{
			m_pDescriptionText->SetFont(font);
			m_pDescriptionText->SetTextColor(color);
		}

		const Fvector2 descriptionPos = m_pDescription->GetWndPos();
		const Fvector2 descriptionSize = m_pDescription->GetWndSize();
		if (!m_bDescriptionRectOverridden)
		{
			m_bDescriptionUseContentRect = false;
			m_DescriptionPos = descriptionPos;
			m_fDescriptionRightMargin = std::max(0.0f, wndWidth - (descriptionPos.x + descriptionSize.x));
			m_fDescriptionBottomMargin = std::max(0.0f, wndHeight - (descriptionPos.y + descriptionSize.y));
		}
	}
	else
	{
		Msg("! [UI] CUIScriptWindow: node <%s:description> not found in [%s], using fallback geometry", node, xmlFile);
		if (m_pDescription)
			m_pDescription->Show(false);
	}

	m_bChildrenDirty = true;
	SetResizable(m_bResizable);
	BringResizeHandlesToFront();
	m_Layout.MarkDirty();
	ApplyWindowLayout();
	return true;
}

void CUIScriptWindow::SetXmlSubfolder(const char* subfolder)
{
	if (!subfolder || !subfolder[0])
	{
		m_sXmlSubfolder = "";
		return;
	}

	char normalized[256];
	size_t out = 0;
	for (size_t i = 0; subfolder[i] && out + 1 < sizeof(normalized); ++i)
	{
		char c = subfolder[i];
		if (c == '/')
			c = '\\';
		if (out == 0 && c == '\\')
			continue;
		normalized[out++] = c;
	}
	while (out > 0 && normalized[out - 1] == '\\')
		--out;
	normalized[out] = 0;
	m_sXmlSubfolder = normalized;
}

void CUIScriptWindow::SetMinSize(float width, float height)
{
	m_bMinSizeOverridden = true;
	m_Layout.SetMinSize(width, height);
	ApplyWindowLayout();
}

void CUIScriptWindow::SetMaxSize(float width, float height)
{
	m_bMaxSizeOverridden = true;
	m_Layout.SetMaxSize(width, height);
	ApplyWindowLayout();
}

void CUIScriptWindow::SetSizeRelative(float widthFactor, float heightFactor)
{
	m_Layout.SetSizeRelative(widthFactor, heightFactor);
	ApplyWindowLayout();
}

void CUIScriptWindow::SetAnchor(EWindowAnchor anchor, float margin)
{
	m_Layout.SetCentered(false);
	m_Layout.SetAnchor(anchor, margin);
	ApplyWindowLayout();
}

void CUIScriptWindow::SetInitialPos(float x, float y)
{
	m_Layout.SetAnchor(EWindowAnchor::waNone, 0.0f);
	m_Layout.SetCentered(false);
	SetWndPos(Fvector2().set(x, y));
	ApplyWindowLayout();
}

void CUIScriptWindow::Center()
{
	m_Layout.SetAnchor(EWindowAnchor::waNone, 0.0f);
	m_Layout.SetCentered(true);
	ApplyWindowLayout();
}

void CUIScriptWindow::SetDraggable(bool draggable)
{
	m_bDraggable = draggable;
	if (!draggable && m_bDragging)
		EndDrag();
}

void CUIScriptWindow::SetResizable(bool resizable)
{
	m_bResizable = resizable;
	if (!resizable && m_bResizing)
		EndResize();
	if (!resizable)
		GetUICursor().SetCursorShape(EUICursorShape::Default);
	if (m_pResizeGrip)
		m_pResizeGrip->Show(resizable && m_bHasResizeGrip);
	if (m_pResizeOverlay)
	{
		if (!resizable)
			m_pResizeOverlay->CancelResize();
		m_pResizeOverlay->Show(resizable);
	}
}

void CUIScriptWindow::SetTitle(const char* text)
{
	if (m_pTitleBar)
		m_pTitleBar->SetText(text ? text : "");
}

void CUIScriptWindow::EnsureModelWidget()
{
	if (m_pModel)
		return;

	m_pModel = new CUI3dStatic();
	m_pModel->SetAutoDelete(true);
	m_pModel->SetWindowName("item_model");
	m_pModel->TextureOff();
	AttachChild(m_pModel);
	m_pModel->Show(false);
	if (!m_bModelRectOverridden)
	{
		m_bModelUseContentRect = true;
		m_ModelPos = m_ContentPos;
	}
	BringResizeHandlesToFront();
}

void CUIScriptWindow::EnsureDescriptionWidget()
{
	if (m_pDescription)
		return;

	m_pDescription = new CUIScrollView();
	m_pDescription->SetAutoDelete(true);
	m_pDescription->SetWindowName("item_description");
	AttachChild(m_pDescription);
	BringResizeHandlesToFront();
}

void CUIScriptWindow::EnsureDescriptionText()
{
	if (!m_pDescription || m_pDescriptionText)
		return;

	m_pDescriptionText = new CUIStatic();
	m_pDescriptionText->SetTextComplexMode(true);
	m_pDescriptionText->SetWindowName("item_description_text");
	m_pDescription->AddWindow(m_pDescriptionText, true);
}

void CUIScriptWindow::InitDescriptionFallback()
{
	if (!m_pDescription)
		EnsureDescriptionWidget();
	if (!m_pDescription)
		return;

	if (m_bDescriptionUseContentRect)
	{
		m_DescriptionPos = m_ContentPos;
		m_fDescriptionRightMargin = m_fContentRightMargin;
		m_fDescriptionBottomMargin = m_fContentBottomMargin;
	}

	if (!m_bDescriptionInitialized)
	{
		const Fvector2 wndSize = GetWndSize();
		Fvector2 descriptionSize;
		descriptionSize.set(
			std::max(0.0f, wndSize.x - m_DescriptionPos.x - m_fDescriptionRightMargin),
			std::max(0.0f, wndSize.y - m_DescriptionPos.y - m_fDescriptionBottomMargin));
		m_pDescription->SetWndPos(m_DescriptionPos);
		m_pDescription->SetWndSize(descriptionSize);
		m_pDescription->SetFixedScrollBar(true);
		m_pDescription->SetScrollBarProfile("default");
		m_pDescription->InitScrollView();
		m_bDescriptionInitialized = true;
	}

	EnsureDescriptionText();
	if (m_pDescriptionText && m_pDescriptionText->TextItemControl()->GetFont() == nullptr && UI().Font().pFontSystem16)
	{
		m_pDescriptionText->SetFont(UI().Font().pFontSystem16);
		m_pDescriptionText->SetTextColor(0xFFFFFFFF);
	}
}

void CUIScriptWindow::ReinitScrollBarSafe(CUIScrollView* pScroll)
{
	if (!pScroll || !pScroll->HasPad() || pScroll->GetWndSize().y <= 0.0f)
		return;
	pScroll->ReinitScrollBar();
}

Frect CUIScriptWindow::GetModelRect() const
{
	if (m_pModel)
		return m_pModel->GetWndRect();

	const Fvector2 wndSize = GetWndSize();
	Fvector2 modelPos = m_ModelPos;
	Fvector2 modelSize = m_ModelSize;
	if (m_bModelUseContentRect)
	{
		modelPos = m_ContentPos;
		modelSize.set(
			std::max(0.0f, wndSize.x - m_ContentPos.x - m_fContentRightMargin),
			std::max(0.0f, wndSize.y - m_ContentPos.y - m_fContentBottomMargin));
		if (m_pDescription && m_pDescription->GetVisible() && m_bDescriptionUseContentRect)
		{
			const float available = std::max(0.0f, modelSize.x - m_fMediaGap);
			modelSize.x = available * 0.5f;
		}
	}

	Frect rect;
	rect.set(modelPos.x, modelPos.y, modelPos.x + modelSize.x, modelPos.y + modelSize.y);
	return rect;
}

Frect CUIScriptWindow::GetDescriptionRect() const
{
	if (m_pDescription)
		return m_pDescription->GetWndRect();

	const Fvector2 wndSize = GetWndSize();
	Fvector2 descriptionPos = m_DescriptionPos;
	Fvector2 descriptionSize;
	if (m_bDescriptionUseContentRect)
	{
		descriptionPos = m_ContentPos;
		descriptionSize.set(
			std::max(0.0f, wndSize.x - m_ContentPos.x - m_fContentRightMargin),
			std::max(0.0f, wndSize.y - m_ContentPos.y - m_fContentBottomMargin));
		if (m_pModel && m_pModel->GetVisible() && m_bModelUseContentRect)
		{
			const float available = std::max(0.0f, descriptionSize.x - m_fMediaGap);
			const float modelWidth = available * 0.5f;
			descriptionPos.x = m_ContentPos.x + modelWidth + m_fMediaGap;
			descriptionSize.x = available - modelWidth;
		}
	}
	else
	{
		descriptionSize.set(
			std::max(0.0f, wndSize.x - m_DescriptionPos.x - m_fDescriptionRightMargin),
			std::max(0.0f, wndSize.y - m_DescriptionPos.y - m_fDescriptionBottomMargin));
	}

	Frect rect;
	rect.set(descriptionPos.x, descriptionPos.y,
		descriptionPos.x + descriptionSize.x, descriptionPos.y + descriptionSize.y);
	return rect;
}

void CUIScriptWindow::SetModelRect(float x, float y, float width, float height)
{
	m_bModelRectOverridden = true;
	m_bModelUseContentRect = false;
	m_ModelPos.set(x, y);
	m_ModelSize.set(std::max(0.0f, width), std::max(0.0f, height));
	if (!m_pModel)
		EnsureModelWidget();
	m_bChildrenDirty = true;
	ApplyWindowLayout();
}

void CUIScriptWindow::SetDescriptionRect(float x, float y, float width, float height)
{
	m_bDescriptionRectOverridden = true;
	m_bDescriptionUseContentRect = false;
	m_DescriptionPos.set(x, y);
	const Fvector2 wndSize = GetWndSize();
	m_fDescriptionRightMargin = std::max(0.0f, wndSize.x - (x + width));
	m_fDescriptionBottomMargin = std::max(0.0f, wndSize.y - (y + height));
	if (m_pDescription)
	{
		m_pDescription->SetWndPos(m_DescriptionPos);
		m_pDescription->SetWndSize(Fvector2().set(std::max(0.0f, width), std::max(0.0f, height)));
		if (!m_bResizing)
			ReinitScrollBarSafe(m_pDescription);
	}
	m_bChildrenDirty = true;
	ApplyWindowLayout();
}

void CUIScriptWindow::SetModel(const char* visualName)
{
	if (!m_pModel)
		EnsureModelWidget();

	if (visualName && visualName[0])
	{
		m_pModel->SetVisual(shared_str(visualName));
		m_pModel->Show(true);
	}
	else
	{
		m_pModel->SetVisual(shared_str());
		m_pModel->Show(false);
	}
	m_bChildrenDirty = true;
	ApplyWindowLayout();
}

void CUIScriptWindow::SetModelRotation(const Fvector& rotation)
{
	if (!m_pModel)
	{
		EnsureModelWidget();
		m_bChildrenDirty = true;
		ApplyWindowLayout();
	}

	Fvector rotate = rotation;
	m_pModel->SetXYZ(rotate);
}

void CUIScriptWindow::SetDescription(const char* text)
{
	if (!m_pDescription || !m_bDescriptionInitialized)
		InitDescriptionFallback();

	if (!m_pDescription || !m_pDescriptionText)
		return;

	m_pDescription->Show(true);
	m_bChildrenDirty = true;
	ApplyWindowLayout();

	m_pDescriptionText->SetText(text ? text : "");
	m_pDescriptionText->SetWidth(m_pDescription->GetDesiredChildWidth());
	m_pDescriptionText->AdjustHeightToText();
	m_pDescription->ScrollToBegin();
}

void CUIScriptWindow::SetCloseOnBack(bool enabled)
{
	m_bCloseOnBack = enabled;
}

void CUIScriptWindow::ShowModel(bool show)
{
	if (show)
	{
		if (!m_pModel)
			EnsureModelWidget();
		if (m_pModel)
			m_pModel->Show(true);
	}
	else if (m_pModel)
	{
		m_pModel->Show(false);
	}
	m_bChildrenDirty = true;
	ApplyWindowLayout();
}

void CUIScriptWindow::ShowDescription(bool show)
{
	if (show)
	{
		if (!m_pDescription || !m_bDescriptionInitialized)
			InitDescriptionFallback();
		if (m_pDescription)
			m_pDescription->Show(true);
	}
	else if (m_pDescription)
	{
		m_pDescription->Show(false);
	}
	m_bChildrenDirty = true;
	ApplyWindowLayout();
}

bool CUIScriptWindow::IsModelShown() const
{
	return m_pModel && m_pModel->GetVisible();
}

bool CUIScriptWindow::IsDescriptionShown() const
{
	return m_pDescription && m_pDescription->GetVisible();
}

bool CUIScriptWindow::AddTab(const char* id, const char* caption)
{
	if (!id || !id[0] || !m_pTabControl)
		return false;

	if (FindTab(id) != nullptr)
		return false;

	CUITabButton* pButton = new CUITabButton();
	pButton->SetAutoDelete(true);

	bool styled = false;
	if (m_sTabButtonTemplate.size() > 0)
		styled = InitButtonFromTemplate(m_sTabButtonTemplate.c_str(), "tab_button", pButton, m_sXmlSubfolder.c_str());
	if (!styled && m_sXmlFile.size() > 0 && m_sXmlNode.size() > 0)
	{
		CUIXml xml;
		if (LoadWindowXml(xml, m_sXmlFile.c_str(), m_sXmlSubfolder.c_str()))
		{
			string256 tabButtonPath;
			xr_sprintf(tabButtonPath, "%s:tab_button", m_sXmlNode.c_str());
			if (xml.NavigateToNode(tabButtonPath, 0))
				styled = CUIXmlInit::Init3tButton(xml, tabButtonPath, 0, pButton, false);
		}
	}

	if (!styled)
		pButton->InitButton(Fvector2().set(0.0f, 0.0f), m_TabButtonSize);

	pButton->m_btn_id = id;
	pButton->SetText(caption && caption[0] ? caption : id);

	CUIScrollView* pScroll = new CUIScrollView();
	pScroll->SetAutoDelete(true);
	pScroll->SetWindowName("scroll_view");

	bool scrollInitialized = false;
	if (m_sXmlFile.size() > 0 && m_sXmlNode.size() > 0)
	{
		CUIXml xml;
		if (LoadWindowXml(xml, m_sXmlFile.c_str(), m_sXmlSubfolder.c_str()))
		{
			string256 scrollPath;
			xr_sprintf(scrollPath, "%s:content:scroll_view", m_sXmlNode.c_str());
			if (xml.NavigateToNode(scrollPath, 0))
				scrollInitialized = CUIXmlInit::InitScrollView(xml, scrollPath, 0, pScroll, false);
		}
	}

	if (!scrollInitialized)
	{
		pScroll->SetFixedScrollBar(true);
		pScroll->SetScrollBarProfile("default");
		pScroll->InitScrollView();
	}

	pScroll->SetWndPos(Fvector2().set(0.0f, 0.0f));
	pScroll->SetWndSize(m_ContentSize);

	CUIScriptTabPage* pPage = new CUIScriptTabPage(this, pScroll);
	pPage->SetAutoDelete(true);
	pPage->SetWindowName(id);
	pPage->AttachChild(pScroll);
	pPage->Show(false);

	AttachChild(pPage);
	BringResizeHandlesToFront();

	STabPage tab;
	tab.m_sId = id;
	tab.m_pPage = pPage;
	tab.m_pScroll = pScroll;
	tab.m_pButton = pButton;
	m_Tabs.push_back(tab);

	m_pTabControl->AddItem(pButton);
	m_bChildrenDirty = true;
	ApplyWindowLayout();

	if (m_pTabControl->GetTabsCount() == 1)
		SetActiveTab(id);

	return true;
}

CUI3tButton* CUIScriptWindow::AddButton(const char* templateRef, const char* id, const char* caption)
{
	CUI3tButton* pButton = new CUI3tButton();
	pButton->SetAutoDelete(true);

	bool styled = false;
	EWindowAnchor anchor = EWindowAnchor::waNone;
	if (templateRef && templateRef[0])
	{
		styled = InitButtonFromTemplate(templateRef, "button", pButton, m_sXmlSubfolder.c_str());
		anchor = ReadButtonTemplateAnchor(templateRef, m_sXmlSubfolder.c_str());
	}

	if (!styled)
	{
		Msg("! [UI] CUIScriptWindow: button template [%s] not found, using default", templateRef ? templateRef : "");
		pButton->InitButton(Fvector2().set(0.0f, 0.0f), m_TabButtonSize);
	}

	if (id && id[0])
		pButton->SetWindowName(id);
	pButton->SetText(caption ? caption : (id ? id : ""));

	if (anchor != EWindowAnchor::waNone)
	{
		const Fvector2 wndSize = GetWndSize();
		const Fvector2 pos = pButton->GetWndPos();
		const Fvector2 size = pButton->GetWndSize();
		SButtonLayout layout;
		layout.m_pButton = pButton;
		layout.m_Anchor = anchor;
		layout.m_MarginMin.set(pos.x, pos.y);
		layout.m_MarginMax.set(
			std::max(0.0f, wndSize.x - (pos.x + size.x)),
			std::max(0.0f, wndSize.y - (pos.y + size.y)));
		layout.m_Size = size;
		m_Buttons.push_back(layout);
	}

	AttachChild(pButton);
	BringResizeHandlesToFront();
	m_bChildrenDirty = true;
	ApplyWindowLayout();
	return pButton;
}

bool CUIScriptWindow::RemoveButton(const char* id)
{
	if (!id || !id[0])
		return false;

	CUI3tButton* pButton = nullptr;
	for (CUIWindow* pChild : GetChildWndList())
	{
		CUI3tButton* pCandidate = dynamic_cast<CUI3tButton*>(pChild);
		if (!pCandidate || pCandidate == m_pCloseButton)
			continue;
		if (xr_strcmp(pCandidate->WindowName().c_str(), id) == 0)
		{
			pButton = pCandidate;
			break;
		}
	}

	if (!pButton)
		return false;

	for (xr_vector<SButtonLayout>::iterator it = m_Buttons.begin(); it != m_Buttons.end(); )
	{
		if (it->m_pButton == pButton)
			it = m_Buttons.erase(it);
		else
			++it;
	}

	RemoveWindowCallbacks(this, pButton);
	DetachChild(pButton);
	m_bChildrenDirty = true;
	ApplyWindowLayout();
	return true;
}

bool CUIScriptWindow::RemoveTab(const char* id)
{
	if (!m_pTabControl || !id || !id[0])
		return false;

	STabPage* pTab = FindTab(id);
	if (!pTab)
		return false;

	const shared_str activeId = m_pTabControl->GetActiveId();
	const bool wasActive = xr_strcmp(activeId.c_str(), id) == 0;
	const u32 index = u32(pTab - &m_Tabs[0]);
	CUIWindow* pPage = pTab->m_pPage;

	m_pTabControl->RemoveItemById_script(id);
	m_Tabs.erase(m_Tabs.begin() + index);
	if (pPage)
	{
		RemoveWindowCallbacks(this, pPage);
		DetachChild(pPage);
	}

	if (m_Tabs.empty())
	{
		m_pTabControl->ResetTab();
		OnTabChanged();
	}
	else
	{
		shared_str newActive;
		if (wasActive)
			newActive = m_Tabs[std::min(index, u32(m_Tabs.size() - 1))].m_sId;
		else
			newActive = activeId;

		m_pTabControl->ResetTab();
		SetActiveTab(newActive.c_str());
	}

	m_bChildrenDirty = true;
	ApplyWindowLayout();
	return true;
}

bool CUIScriptWindow::RenameTab(const char* id, const char* caption)
{
	if (!id || !id[0])
		return false;

	STabPage* pTab = FindTab(id);
	if (!pTab || !pTab->m_pButton)
		return false;

	pTab->m_pButton->SetText(caption && caption[0] ? caption : id);
	m_bChildrenDirty = true;
	ApplyWindowLayout();
	return true;
}

CUIWindow* CUIScriptWindow::GetTabContent(const char* id) const
{
	const STabPage* pTab = FindTab(id);
	return pTab ? pTab->m_pPage : nullptr;
}

CUIScrollView* CUIScriptWindow::GetTabScrollView(const char* id) const
{
	const STabPage* pTab = FindTab(id);
	return pTab ? pTab->m_pScroll : nullptr;
}

void CUIScriptWindow::SetActiveTab(const char* id)
{
	if (!m_pTabControl || !id || !id[0])
		return;
	if (m_pTabControl->GetButtonById_script(id) == nullptr)
		return;
	m_pTabControl->SetActiveTab_script(id);
}

void CUIScriptWindow::AddCallback_script(const char* control_id, s16 evt, const luabind::functor<void>& functor)
{
	CUIWndCallback::AddCallback(control_id, evt, functor);
}

void CUIScriptWindow::AddCallback_script(const char* control_id, s16 evt, const luabind::functor<void>& functor, const luabind::object& object)
{
	CUIWndCallback::AddCallback(control_id, evt, functor, object);
}

void CUIScriptWindow::ClearCallbacks_script()
{
	CUIWndCallback::ClearCallbacks();
}

void CUIScriptWindow::RemoveCallback_script(const char* control_id, s16 evt)
{
	CUIWndCallback::RemoveCallback(control_id, evt);
}

void CUIScriptWindow::RemoveCallback_script(const char* control_id, s16 evt, const luabind::functor<void>& functor)
{
	CUIWndCallback::RemoveCallback(control_id, evt, functor);
}

void CUIScriptWindow::RemoveCallback_script(const char* control_id, s16 evt, const luabind::functor<void>& functor, const luabind::object& object)
{
	CUIWndCallback::RemoveCallback(control_id, evt, functor, object);
}

void CUIScriptWindow::RemoveCallbacks_script(const char* control_id)
{
	CUIWndCallback::RemoveCallbacks(control_id);
}

CUIScriptWindow::STabPage* CUIScriptWindow::FindTab(const char* id)
{
	if (!id || !id[0])
		return nullptr;

	for (STabPage& tab : m_Tabs)
	{
		if (xr_strcmp(tab.m_sId.c_str(), id) == 0)
			return &tab;
	}
	return nullptr;
}

const CUIScriptWindow::STabPage* CUIScriptWindow::FindTab(const char* id) const
{
	if (!id || !id[0])
		return nullptr;

	for (const STabPage& tab : m_Tabs)
	{
		if (xr_strcmp(tab.m_sId.c_str(), id) == 0)
			return &tab;
	}
	return nullptr;
}

void CUIScriptWindow::ApplyWindowLayout()
{
	const bool applied = m_Layout.Apply(this);
	if (applied || m_bChildrenDirty)
	{
		LayoutChildren();
		m_bChildrenDirty = false;
	}
}

void CUIScriptWindow::LayoutChildren()
{
	const Fvector2 wndSize = GetWndSize();

	if (m_pFrame)
	{
		m_pFrame->SetWndPos(Fvector2().set(0.0f, 0.0f));
		m_pFrame->SetWndSize(wndSize);
	}

	if (m_pTitleBar)
	{
		Fvector2 titleSize;
		titleSize.set(std::max(0.0f, wndSize.x - m_TitlePos.x - m_fTitleRightMargin), m_TitleSize.y);
		m_pTitleBar->SetWndPos(m_TitlePos);
		m_pTitleBar->SetWndSize(titleSize);
		m_pTitleBar->SetEllipsis_script(true);
	}

	if (m_pCloseButton)
	{
		Fvector2 closePos;
		closePos.set(wndSize.x - m_fCloseRightMargin - m_CloseSize.x, m_ClosePos.y);
		m_pCloseButton->SetWndPos(closePos);
		m_pCloseButton->SetWndSize(m_CloseSize);
	}

	if (m_pTabControl)
	{
		Fvector2 tabSize;
		tabSize.set(std::max(0.0f, wndSize.x - m_TabPos.x - m_fTabRightMargin), m_TabSize.y);
		m_pTabControl->SetWndPos(m_TabPos);
		m_pTabControl->SetWndSize(tabSize);
		LayoutTabButtons();
	}

	Fvector2 contentSize;
	contentSize.set(std::max(0.0f, wndSize.x - m_ContentPos.x - m_fContentRightMargin),
		std::max(0.0f, wndSize.y - m_ContentPos.y - m_fContentBottomMargin));

	for (STabPage& tab : m_Tabs)
	{
		if (tab.m_pPage)
		{
			tab.m_pPage->SetWndPos(m_ContentPos);
			tab.m_pPage->SetWndSize(contentSize);
		}
		if (tab.m_pScroll)
		{
			const Fvector2 oldSize = tab.m_pScroll->GetWndSize();
			tab.m_pScroll->SetWndPos(Fvector2().set(0.0f, 0.0f));
			tab.m_pScroll->SetWndSize(contentSize);
			if (!m_bResizing && (oldSize.x != contentSize.x || oldSize.y != contentSize.y))
				ReinitScrollBarSafe(tab.m_pScroll);
		}
	}

	if (m_pModel)
	{
		if (m_bModelUseContentRect)
		{
			Fvector2 modelSize = contentSize;
			if (m_pDescription && m_pDescription->IsShown() && m_bDescriptionUseContentRect)
			{
				const float gap = m_fMediaGap;
				const float available = std::max(0.0f, contentSize.x - gap);
				modelSize.x = available * 0.5f;
			}
			m_pModel->SetWndPos(m_ContentPos);
			m_pModel->SetWndSize(modelSize);
		}
		else
		{
			m_pModel->SetWndPos(m_ModelPos);
			m_pModel->SetWndSize(m_ModelSize);
		}
	}

	if (m_pDescription)
	{
		Fvector2 descriptionPos = m_DescriptionPos;
		Fvector2 descriptionSize;
		if (m_bDescriptionUseContentRect)
		{
			descriptionPos = m_ContentPos;
			descriptionSize = contentSize;
			if (m_pModel && m_pModel->IsShown() && m_bModelUseContentRect)
			{
				const float gap = m_fMediaGap;
				const float available = std::max(0.0f, contentSize.x - gap);
				const float modelWidth = available * 0.5f;
				descriptionPos.x = m_ContentPos.x + modelWidth + gap;
				descriptionSize.x = available - modelWidth;
			}
		}
		else
		{
			descriptionSize.set(
				std::max(0.0f, wndSize.x - m_DescriptionPos.x - m_fDescriptionRightMargin),
				std::max(0.0f, wndSize.y - m_DescriptionPos.y - m_fDescriptionBottomMargin));
		}
		const Fvector2 oldSize = m_pDescription->GetWndSize();
		m_pDescription->SetWndPos(descriptionPos);
		m_pDescription->SetWndSize(descriptionSize);
		if (!m_bResizing && (oldSize.x != descriptionSize.x || oldSize.y != descriptionSize.y))
			ReinitScrollBarSafe(m_pDescription);
	}

	for (SButtonLayout& layout : m_Buttons)
	{
		if (!layout.m_pButton)
			continue;

		const bool left = HasWindowAnchor(layout.m_Anchor, EWindowAnchor::waLeft);
		const bool right = HasWindowAnchor(layout.m_Anchor, EWindowAnchor::waRight);
		const bool top = HasWindowAnchor(layout.m_Anchor, EWindowAnchor::waTop);
		const bool bottom = HasWindowAnchor(layout.m_Anchor, EWindowAnchor::waBottom);
		const bool center = HasWindowAnchor(layout.m_Anchor, EWindowAnchor::waCenter);
		const bool stretchX = HasWindowAnchor(layout.m_Anchor, EWindowAnchor::waStretchX);
		const bool stretchY = HasWindowAnchor(layout.m_Anchor, EWindowAnchor::waStretchY);

		Fvector2 size = layout.m_Size;
		if (stretchX)
			size.x = std::max(0.0f, wndSize.x - layout.m_MarginMin.x - layout.m_MarginMax.x);
		if (stretchY)
			size.y = std::max(0.0f, wndSize.y - layout.m_MarginMin.y - layout.m_MarginMax.y);

		Fvector2 pos = layout.m_MarginMin;
		if (stretchX || (left && !right))
			pos.x = layout.m_MarginMin.x;
		else if (right && !left)
			pos.x = wndSize.x - size.x - layout.m_MarginMax.x;
		else if (center)
			pos.x = (wndSize.x - size.x) * 0.5f;

		if (stretchY || (top && !bottom))
			pos.y = layout.m_MarginMin.y;
		else if (bottom && !top)
			pos.y = wndSize.y - size.y - layout.m_MarginMax.y;
		else if (center)
			pos.y = (wndSize.y - size.y) * 0.5f;

		layout.m_pButton->SetWndPos(pos);
		layout.m_pButton->SetWndSize(size);
	}

	if (m_pResizeGrip)
	{
		Fvector2 gripPos;
		gripPos.set(wndSize.x - m_fGripRightMargin - m_GripSize.x,
			wndSize.y - m_fGripBottomMargin - m_GripSize.y);
		m_pResizeGrip->SetWndPos(gripPos);
		m_pResizeGrip->SetWndSize(m_GripSize);
	}

	if (m_pResizeOverlay)
	{
		if (m_pCloseButton)
		{
			Frect closeRect = m_pCloseButton->GetWndRect();
			m_pResizeOverlay->SetExcludeRect(closeRect);
		}
		m_pResizeOverlay->SetWndPos(Fvector2().set(0.0f, 0.0f));
		m_pResizeOverlay->SetWndSize(wndSize);
	}
}

void CUIScriptWindow::LayoutTabButtons()
{
	if (!m_pTabControl)
		return;

	const u32 count = m_pTabControl->GetTabsCount();
	if (count == 0)
		return;

	xr_vector<float> widths;
	widths.reserve(count);
	float totalWidth = 0.0f;
	for (u32 i = 0; i < count; ++i)
	{
		CUITabButton* pButton = m_pTabControl->GetButtonByIndex(i);
		float width = m_TabButtonSize.x;
		if (pButton)
		{
			width = m_fTabButtonMinWidth;
			const char* text = pButton->TextItemControl() ? pButton->TextItemControl()->GetText() : nullptr;
			CGameFont* pFont = pButton->TextItemControl() ? pButton->TextItemControl()->GetFont() : nullptr;
			if (text && pFont)
			{
				float textWidth = pFont->SizeOf_(text);
				UI().ClientToScreenScaledWidth(textWidth);
				width = std::max(width, textWidth + 2.0f * m_fTabButtonPadding);
			}
			else
			{
				width = std::max(width, m_TabButtonSize.x);
			}
			if (m_fTabButtonMaxWidth > 0.0f)
				width = std::min(width, std::max(m_fTabButtonMaxWidth, m_fTabButtonMinWidth));
		}
		widths.push_back(width);
		totalWidth += width;
	}

	float spacing = m_fTabSpacing;
	const float available = m_pTabControl->GetWidth();
	float spacingTotal = spacing * float(count > 1 ? count - 1 : 0);
	if (count > 1 && spacingTotal >= available)
	{
		spacing = 0.0f;
		spacingTotal = 0.0f;
	}
	if (available > 0.0f && totalWidth + spacingTotal > available)
	{
		const float availableForButtons = std::max(0.0f, available - spacingTotal);
		if (totalWidth > 0.0f)
		{
			const float scale = availableForButtons / totalWidth;
			for (u32 i = 0; i < count; ++i)
				widths[i] *= scale;
		}
		else
		{
			for (u32 i = 0; i < count; ++i)
				widths[i] = availableForButtons / float(count);
		}
	}

	float x = 0.0f;
	for (u32 i = 0; i < count; ++i)
	{
		CUITabButton* pButton = m_pTabControl->GetButtonByIndex(i);
		if (!pButton)
			continue;

		pButton->SetEllipsis_script(true);
		pButton->SetWndPos(Fvector2().set(x, 0.0f));
		pButton->SetWndSize(Fvector2().set(widths[i], m_TabButtonSize.y));
		x += widths[i] + spacing;
	}
}

void CUIScriptWindow::OnTabChanged()
{
	if (!m_pTabControl)
		return;

	const shared_str activeId = m_pTabControl->GetActiveId();
	for (STabPage& tab : m_Tabs)
	{
		if (tab.m_pPage)
			tab.m_pPage->Show(xr_strcmp(tab.m_sId.c_str(), activeId.c_str()) == 0);
	}
}

void CUIScriptWindow::BeginDrag()
{
	if (!m_pTitleBar)
		return;

	const Fvector2 cursor = GetUICursor().GetCursorPosition();
	const Fvector2 pos = GetWndPos();
	m_DragOffset.set(cursor.x - pos.x, cursor.y - pos.y);
	m_bDragging = true;
	GetUICursor().SetCursorShape(EUICursorShape::Default);
	SetCapture(m_pTitleBar, true);
}

void CUIScriptWindow::UpdateDrag()
{
	const Fvector2 cursor = GetUICursor().GetCursorPosition();
	Fvector2 target;
	target.set(cursor.x - m_DragOffset.x, cursor.y - m_DragOffset.y);
	Fvector2 delta;
	delta.set(target.x - GetWndPos().x, target.y - GetWndPos().y);
	MoveWndDelta(delta);
}

void CUIScriptWindow::EndDrag()
{
	m_bDragging = false;
	if (m_pTitleBar)
		SetCapture(m_pTitleBar, false);
}

void CUIScriptWindow::BeginResize(u32 edges, const Fvector2& cursor)
{
	if (!m_pResizeOverlay || edges == 0)
		return;

	m_ResizeEdges = edges;
	m_ResizeStartCursor = cursor;
	m_ResizeStartPos = GetWndPos();
	m_ResizeStartSize = GetWndSize();
	m_bResizing = true;
	GetUICursor().SetCursorShape(CursorShapeFromEdges(edges));
	SetCapture(m_pResizeOverlay, true);
}

void CUIScriptWindow::UpdateResize()
{
	const Fvector2 cursor = GetUICursor().GetCursorPosition();
	Fvector2 delta;
	delta.set(cursor.x - m_ResizeStartCursor.x, cursor.y - m_ResizeStartCursor.y);

	Fvector2 newPos = m_ResizeStartPos;
	Fvector2 newSize = m_ResizeStartSize;

	if (m_ResizeEdges & eResizeLeft)
		newSize.x = m_ResizeStartSize.x - delta.x;
	else if (m_ResizeEdges & eResizeRight)
		newSize.x = m_ResizeStartSize.x + delta.x;

	if (m_ResizeEdges & eResizeTop)
		newSize.y = m_ResizeStartSize.y - delta.y;
	else if (m_ResizeEdges & eResizeBottom)
		newSize.y = m_ResizeStartSize.y + delta.y;

	newSize = m_Layout.ClampSize(newSize);

	if (m_ResizeEdges & eResizeLeft)
		newPos.x = m_ResizeStartPos.x + (m_ResizeStartSize.x - newSize.x);
	if (m_ResizeEdges & eResizeTop)
		newPos.y = m_ResizeStartPos.y + (m_ResizeStartSize.y - newSize.y);

	SetWndPos(newPos);
	SetWndSize(newSize);
	ApplyWindowLayout();
}

void CUIScriptWindow::EndResize()
{
	m_bResizing = false;
	m_ResizeEdges = 0;
	GetUICursor().SetCursorShape(EUICursorShape::Default);
	if (m_pResizeOverlay)
	{
		m_pResizeOverlay->CancelResize();
		SetCapture(m_pResizeOverlay, false);
	}
	m_bChildrenDirty = true;
	ApplyWindowLayout();
}

void CUIScriptWindow::BringResizeHandlesToFront()
{
	if (!m_pResizeGrip && !m_pResizeOverlay)
		return;

	WINDOW_LIST& children = GetChildWndList();
	xrCriticalSectionGuard guard(csUi);

	CUIWindow* handles[2] = { m_pResizeGrip, m_pResizeOverlay };
	for (int i = 0; i < 2; ++i)
	{
		CUIWindow* pWnd = handles[i];
		if (!pWnd)
			continue;

		WINDOW_LIST_it it = std::find(children.begin(), children.end(), pWnd);
		if (it != children.end())
		{
			children.erase(it);
			children.push_back(pWnd);
		}
	}
}
