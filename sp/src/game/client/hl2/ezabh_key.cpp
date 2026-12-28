#include "cbase.h"
#include "c_baseplayer.h"
#include "igamesystem.h"

#include "tier0/memdbgon.h"

ConVar cl_ezabh_flick_time( "cl_ezabh_flick_time", "0.25", FCVAR_ARCHIVE, "Easy ABH: seconds the 180 view flick takes.", true, 0.05f, true, 0.5f );
ConVar cl_ezabh_flick_left( "cl_ezabh_flick_left", "0", FCVAR_ARCHIVE, "Easy ABH: flick to the left instead of the right." );

class CEzAbhKey : public CAutoGameSystemPerFrame
{
public:
	CEzAbhKey();

	virtual void Update( float frametime );
	virtual void LevelShutdownPreEntity( void );

	void Press( void );
	void Release( void );

private:
	enum State_t
	{
		STATE_IDLE,
		STATE_RUNUP,
		STATE_HOPPING,
		STATE_RECOVERING,
	};

	void StartFlick( float flTargetYaw );
	void UpdateFlick( float frametime );

	State_t m_State;
	bool m_bFlicking;
	float m_flFlickElapsed;
	float m_flFlickTotal;
	float m_flFlickDone;
};

static CEzAbhKey g_EzAbhKey;

static const float EZABH_MIN_START_SPEED = 220.0f;
static const float EZABH_STALL_SPEED = 215.0f;
static const float EZABH_RECOVERED_SPEED = 270.0f;

CEzAbhKey::CEzAbhKey() : CAutoGameSystemPerFrame( "EzAbhKey" )
{
	m_State = STATE_IDLE;
	m_bFlicking = false;
	m_flFlickElapsed = 0.0f;
	m_flFlickTotal = 0.0f;
	m_flFlickDone = 0.0f;
}

void CEzAbhKey::Press( void )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( m_State != STATE_IDLE || !pPlayer || !pPlayer->IsAlive() || pPlayer->IsInAVehicle() )
		return;

	m_State = STATE_RUNUP;
	engine->ClientCmd_Unrestricted( "+jump" );
}

void CEzAbhKey::Release( void )
{
	if ( m_State == STATE_IDLE )
		return;

	const bool bWasBackwards = m_State != STATE_RUNUP;
	m_State = STATE_IDLE;
	engine->ClientCmd_Unrestricted( bWasBackwards ? "-jump;-duck;-back" : "-jump" );

	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !bWasBackwards || !pPlayer || !pPlayer->IsAlive() )
		return;

	const Vector vecVelocity = pPlayer->GetLocalVelocity();
	QAngle angView;
	engine->GetViewAngles( angView );
	StartFlick( vecVelocity.Length2D() > EZABH_STALL_SPEED ? UTIL_VecToYaw( vecVelocity ) : angView.y + 180.0f );
}

void CEzAbhKey::LevelShutdownPreEntity( void )
{
	if ( m_State != STATE_IDLE )
		engine->ClientCmd_Unrestricted( "-jump;-duck;-back" );

	m_State = STATE_IDLE;
	m_bFlicking = false;
}

void CEzAbhKey::StartFlick( float flTargetYaw )
{
	QAngle angView;
	engine->GetViewAngles( angView );

	float flTotal = AngleNormalize( flTargetYaw - angView.y );
	if ( fabsf( flTotal ) > 135.0f )
	{
		const bool bLeft = cl_ezabh_flick_left.GetBool();
		if ( bLeft && flTotal < 0.0f )
			flTotal += 360.0f;
		else if ( !bLeft && flTotal > 0.0f )
			flTotal -= 360.0f;
	}

	m_bFlicking = true;
	m_flFlickElapsed = 0.0f;
	m_flFlickDone = 0.0f;
	m_flFlickTotal = flTotal;
}

void CEzAbhKey::UpdateFlick( float frametime )
{
	if ( !m_bFlicking )
		return;

	m_flFlickElapsed += frametime;
	const float t = clamp( m_flFlickElapsed / cl_ezabh_flick_time.GetFloat(), 0.0f, 1.0f );
	const float flCurve = t * t * t * ( 10.0f + t * ( 6.0f * t - 15.0f ) );
	const float flWanted = m_flFlickTotal * flCurve;

	QAngle angView;
	engine->GetViewAngles( angView );
	angView.y = AngleNormalize( angView.y + flWanted - m_flFlickDone );
	engine->SetViewAngles( angView );

	m_flFlickDone = flWanted;
	m_bFlicking = t < 1.0f;
}

void CEzAbhKey::Update( float frametime )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return;

	if ( !pPlayer->IsAlive() || pPlayer->IsInAVehicle() )
	{
		if ( m_State != STATE_IDLE )
			engine->ClientCmd_Unrestricted( "-jump;-duck;-back" );

		m_State = STATE_IDLE;
		m_bFlicking = false;
		return;
	}

	UpdateFlick( frametime );

	const Vector vecVelocity = pPlayer->GetLocalVelocity();
	const float flSpeed = vecVelocity.Length2D();
	const bool bAirborne = ( pPlayer->GetFlags() & FL_ONGROUND ) == 0;

	switch ( m_State )
	{
	case STATE_RUNUP:
		if ( bAirborne && flSpeed >= EZABH_MIN_START_SPEED )
		{
			m_State = STATE_HOPPING;
			engine->ClientCmd_Unrestricted( "-forward;-back;-moveleft;-moveright;-speed;+duck" );
			StartFlick( UTIL_VecToYaw( vecVelocity ) + 180.0f );
		}
		break;

	case STATE_HOPPING:
		if ( !m_bFlicking && flSpeed < EZABH_STALL_SPEED )
		{
			m_State = STATE_RECOVERING;
			engine->ClientCmd_Unrestricted( "-duck;+back" );
		}
		break;

	case STATE_RECOVERING:
		if ( flSpeed > EZABH_RECOVERED_SPEED )
		{
			m_State = STATE_HOPPING;
			engine->ClientCmd_Unrestricted( "-back;+duck" );
		}
		break;

	default:
		break;
	}
}

static void EzAbhKeyDown( void )
{
	g_EzAbhKey.Press();
}

static void EzAbhKeyUp( void )
{
	g_EzAbhKey.Release();
}

static ConCommand startezabh( "+ezabh", EzAbhKeyDown, "Easy ABH: hold while running to jump, flick 180 and hop backwards." );
static ConCommand endezabh( "-ezabh", EzAbhKeyUp, "Easy ABH: stop hopping and turn back round." );
