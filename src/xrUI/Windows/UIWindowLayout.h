#pragma once

#include "../uiabstract.h"

enum class EWindowAnchor : u32
{
	waNone		= 0,
	waLeft		= 1u << 0,
	waRight		= 1u << 1,
	waTop		= 1u << 2,
	waBottom	= 1u << 3,
	waCenter	= 1u << 4,
	waStretchX	= 1u << 5,
	waStretchY	= 1u << 6,
	waStretch	= (1u << 5) | (1u << 6)
};

class CUIWindow;

class UI_API CUIWindowLayout
{
public:
						CUIWindowLayout					();
						~CUIWindowLayout				();

			void		SetMinSize					(float width, float height);
	const	Fvector2&	GetMinSize					() const						{ return m_MinSize; }
			void		SetMaxSize					(float width, float height);
	const	Fvector2&	GetMaxSize					() const						{ return m_MaxSize; }
			Fvector2	ClampSize					(const Fvector2& size) const;

			void		SetSizeRelative				(float widthFactor, float heightFactor);
			bool		IsSizeRelative				() const						{ return m_bSizeRelative; }

			void		SetAnchor					(EWindowAnchor anchor, float margin);
			EWindowAnchor GetAnchor				() const						{ return m_Anchor; }
			float		GetAnchorMargin				() const						{ return m_fAnchorMargin; }

			void		SetCentered					(bool centered);
			bool		IsCentered					() const						{ return m_bCentered; }

			void		MarkDirty					()								{ m_bDirty = true; }
			void		OnScreenResolutionChanged	()								{ m_bScreenSizeValid = false; m_bDirty = true; }

			bool		Apply						(CUIWindow* pWnd);

	static	void		GetScreenSize				(Fvector2& size);

private:
	Fvector2		m_MinSize;
	Fvector2		m_MaxSize;
	Fvector2		m_RelativeSize;
	Fvector2		m_LastScreenSize;
	EWindowAnchor	m_Anchor;
	float			m_fAnchorMargin;
	bool			m_bSizeRelative;
	bool			m_bCentered;
	bool			m_bDirty;
	bool			m_bScreenSizeValid;
};
