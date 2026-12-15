#include "stdafx.h"
#include "UIWindowLayout.h"
#include "../ui_base.h"
#include "../Widgets/UIWindow.h"

namespace
{
	bool HasAnchorFlag(EWindowAnchor anchor, EWindowAnchor flag)
	{
		return (static_cast<u32>(anchor) & static_cast<u32>(flag)) != 0;
	}
}

CUIWindowLayout::CUIWindowLayout()
{
	m_MinSize.set			(0.0f, 0.0f);
	m_MaxSize.set			(0.0f, 0.0f);
	m_RelativeSize.set		(0.0f, 0.0f);
	m_LastScreenSize.set	(0.0f, 0.0f);
	m_Anchor				= EWindowAnchor::waNone;
	m_fAnchorMargin			= 0.0f;
	m_bSizeRelative			= false;
	m_bCentered				= false;
	m_bDirty				= false;
	m_bScreenSizeValid		= false;
}

CUIWindowLayout::~CUIWindowLayout()
{}

void CUIWindowLayout::SetMinSize(float width, float height)
{
	m_MinSize.set	(std::max(0.0f, width), std::max(0.0f, height));
	m_bDirty		= true;
}

void CUIWindowLayout::SetMaxSize(float width, float height)
{
	m_MaxSize.set	(std::max(0.0f, width), std::max(0.0f, height));
	m_bDirty		= true;
}

Fvector2 CUIWindowLayout::ClampSize(const Fvector2& size) const
{
	Fvector2 result;
	result.x = std::max(size.x, m_MinSize.x);
	result.y = std::max(size.y, m_MinSize.y);

	if (m_MaxSize.x > 0.0f)
		result.x = std::min(result.x, std::max(m_MaxSize.x, m_MinSize.x));
	if (m_MaxSize.y > 0.0f)
		result.y = std::min(result.y, std::max(m_MaxSize.y, m_MinSize.y));

	return result;
}

void CUIWindowLayout::SetSizeRelative(float widthFactor, float heightFactor)
{
	m_RelativeSize.set	(std::max(0.0f, widthFactor), std::max(0.0f, heightFactor));
	m_bSizeRelative		= true;
	m_bDirty			= true;
}

void CUIWindowLayout::SetAnchor(EWindowAnchor anchor, float margin)
{
	m_Anchor		= anchor;
	m_fAnchorMargin	= margin;
	m_bDirty		= true;
}

void CUIWindowLayout::SetCentered(bool centered)
{
	m_bCentered	= centered;
	m_bDirty	= true;
}

void CUIWindowLayout::GetScreenSize(Fvector2& size)
{
	if (DevicePtr == nullptr || m_pUI_core == nullptr)
	{
		size.set(UI_BASE_WIDTH, UI_BASE_HEIGHT);
		return;
	}

	float width	= float(Device.TargetWidth);
	float height = float(Device.TargetHeight);

	if (width <= 0.0f || height <= 0.0f)
	{
		size.set(UI_BASE_WIDTH, UI_BASE_HEIGHT);
		return;
	}

	UI().ClientToScreenScaledWidth(width);
	UI().ClientToScreenScaledHeight(height);

	if (width <= 0.0f || height <= 0.0f)
	{
		size.set(UI_BASE_WIDTH, UI_BASE_HEIGHT);
		return;
	}

	size.set(width, height);
}

bool CUIWindowLayout::Apply(CUIWindow* pWnd)
{
	if (!pWnd)
		return false;

	Fvector2 screen;
	GetScreenSize(screen);

	const bool screenChanged = !m_bScreenSizeValid ||
		screen.x != m_LastScreenSize.x || screen.y != m_LastScreenSize.y;

	if (!m_bDirty && !screenChanged)
		return false;

	m_LastScreenSize	= screen;
	m_bScreenSizeValid	= true;
	m_bDirty			= false;

	Fvector2 size = pWnd->GetWndSize();
	Fvector2 pos = pWnd->GetWndPos();

	const bool left		= HasAnchorFlag(m_Anchor, EWindowAnchor::waLeft);
	const bool right	= HasAnchorFlag(m_Anchor, EWindowAnchor::waRight);
	const bool top		= HasAnchorFlag(m_Anchor, EWindowAnchor::waTop);
	const bool bottom	= HasAnchorFlag(m_Anchor, EWindowAnchor::waBottom);
	const bool center	= HasAnchorFlag(m_Anchor, EWindowAnchor::waCenter);
	const bool stretchX = HasAnchorFlag(m_Anchor, EWindowAnchor::waStretchX) || (left && right);
	const bool stretchY = HasAnchorFlag(m_Anchor, EWindowAnchor::waStretchY) || (top && bottom);

	if (m_bSizeRelative)
	{
		size.x = screen.x * m_RelativeSize.x;
		size.y = screen.y * m_RelativeSize.y;
	}

	if (stretchX)
		size.x = screen.x - 2.0f * m_fAnchorMargin;

	if (stretchY)
		size.y = screen.y - 2.0f * m_fAnchorMargin;

	size = ClampSize(size);

	if (m_Anchor != EWindowAnchor::waNone)
	{
		if (stretchX || (left && !right))
			pos.x = m_fAnchorMargin;
		else if (right && !left)
			pos.x = screen.x - size.x - m_fAnchorMargin;
		else if (center)
			pos.x = (screen.x - size.x) * 0.5f;

		if (stretchY || (top && !bottom))
			pos.y = m_fAnchorMargin;
		else if (bottom && !top)
			pos.y = screen.y - size.y - m_fAnchorMargin;
		else if (center)
			pos.y = (screen.y - size.y) * 0.5f;
	}
	else if (m_bCentered)
	{
		pos.x = (screen.x - size.x) * 0.5f;
		pos.y = (screen.y - size.y) * 0.5f;
	}

	pWnd->SetWndSize(size);
	pWnd->SetWndPos(pos);
	return true;
}
