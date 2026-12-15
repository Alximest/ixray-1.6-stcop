#pragma once
#include "ui_base.h"

class UI_API CUIStatic;
class UI_API CUI3dStatic;

enum class EUICursorShape : u32
{
	Default,
	ResizeH,
	ResizeV,
	ResizeNWSE,
	ResizeNESW
};

class UI_API CUICursor :
	public pureRender,
	public pureScreenResolutionChanged
{
	bool			bVisible;
	Fvector2		vPos;
	Fvector2		vPrevPos;
    CUI3dStatic*    m_3dstatic;
	void			InitInternal				();
public:
					CUICursor					();
	virtual			~CUICursor					();
	virtual void	OnRender					();
	
	Fvector2		GetCursorPositionDelta		();

	Fvector2		GetCursorPosition			();
	void			SetUICursorPosition			(Fvector2 pos);
	void			UpdateCursorPosition		(int _dx, int _dy);
	virtual void	OnScreenResolutionChanged	();
	void			SetCursorShape				(EUICursorShape shape);

	bool			IsVisible					() {return bVisible;}
	void			Show();
	void			Hide						();
	CUIStatic*		m_static_text;
	CUIStatic*		m_static;
	float			m_width_initial = 0.0f;
	CUIStatic*		m_resize_static;
	EUICursorShape	m_shape;
};
