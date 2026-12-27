#include "cbase.h"
#include "hudelement.h"
#include "iclientmode.h"
#include "c_baseplayer.h"
#include <vgui/IScheme.h>
#include <vgui/ISurface.h>
#include <vgui_controls/Panel.h>

#include "tier0/memdbgon.h"

ConVar cl_ezabh_speed( "cl_ezabh_speed", "1", FCVAR_ARCHIVE, "Easy ABH: show current and best speed." );

class CHudEzAbhSpeed : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudEzAbhSpeed, vgui::Panel );

public:
	CHudEzAbhSpeed( const char *pElementName );

	virtual void VidInit( void );
	virtual void LevelInit( void );
	virtual bool ShouldDraw( void );
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void Paint( void );

private:
	void Place( void );
	void DrawCentered( int y, const wchar_t *pText );

	vgui::HFont m_hFont;
	float m_flBest;
};

DECLARE_HUDELEMENT( CHudEzAbhSpeed );

CHudEzAbhSpeed::CHudEzAbhSpeed( const char *pElementName ) : CHudElement( pElementName ), BaseClass( NULL, "HudEzAbhSpeed" )
{
	SetParent( g_pClientMode->GetViewport() );
	SetHiddenBits( HIDEHUD_PLAYERDEAD );
	SetPaintBackgroundEnabled( false );
	SetPaintBorderEnabled( false );
	m_hFont = 0;
	m_flBest = 0.0f;
}

void CHudEzAbhSpeed::Place( void )
{
	SetBounds( ScreenWidth() / 2 - 100, ScreenHeight() * 3 / 4, 200, 60 );
}

void CHudEzAbhSpeed::VidInit( void )
{
	Place();
}

void CHudEzAbhSpeed::LevelInit( void )
{
	m_flBest = 0.0f;
}

bool CHudEzAbhSpeed::ShouldDraw( void )
{
	return cl_ezabh_speed.GetBool() && C_BasePlayer::GetLocalPlayer() && CHudElement::ShouldDraw();
}

void CHudEzAbhSpeed::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	m_hFont = pScheme->GetFont( "Trebuchet24" );
	SetPaintBackgroundEnabled( false );
	SetPaintBorderEnabled( false );
	Place();
}

void CHudEzAbhSpeed::DrawCentered( int y, const wchar_t *pText )
{
	int wide, tall;
	vgui::surface()->GetTextSize( m_hFont, pText, wide, tall );
	int x = ( GetWide() - wide ) / 2;

	vgui::surface()->DrawSetTextFont( m_hFont );
	vgui::surface()->DrawSetTextColor( 0, 0, 0, 255 );
	vgui::surface()->DrawSetTextPos( x + 1, y + 1 );
	vgui::surface()->DrawPrintText( pText, Q_wcslen( pText ) );
	vgui::surface()->DrawSetTextColor( 255, 255, 255, 255 );
	vgui::surface()->DrawSetTextPos( x, y );
	vgui::surface()->DrawPrintText( pText, Q_wcslen( pText ) );
}

void CHudEzAbhSpeed::Paint( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return;

	float flSpeed = pPlayer->IsInAVehicle() ? 0.0f : pPlayer->GetLocalVelocity().Length2D();
	m_flBest = MAX( m_flBest, flSpeed );

	wchar_t szText[32];
	V_snwprintf( szText, ARRAYSIZE( szText ), L"%d", RoundFloatToInt( flSpeed ) );
	DrawCentered( 0, szText );
	V_snwprintf( szText, ARRAYSIZE( szText ), L"best %d", RoundFloatToInt( m_flBest ) );
	DrawCentered( vgui::surface()->GetFontTall( m_hFont ), szText );
}
