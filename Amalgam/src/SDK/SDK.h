#pragma once

#include "Vars.h"
#include "Globals.h"
#include "Helpers/ConVars/ConVars.h"
#include "Helpers/Entities/Entities.h"
#include "Helpers/Draw/Draw.h"
#include "Helpers/TraceFilters/TraceFilters.h"
#include "Helpers/Particles/Particles.h"
#include "Definitions/Types.h"
#include "Definitions/Interfaces.h"
#include "Definitions/Classes.h"
#include "../Utils/Signatures/Signatures.h"
#include "../Utils/Interfaces/Interfaces.h"
#include "../Utils/Hooks/Hooks.h"
#include "../Utils/Memory/Memory.h"
#include "../Utils/KeyHandler/KeyHandler.h"
#include "../Utils/Hash/FNV1A.h"
#include "../Utils/Math/Math.h"
#include "../Utils/Timer/Timer.h"
#include "../Utils/Macros/Macros.h"
#include "../Features/ImGui/Fonts/MaterialDesign/IconDefinitions.h"
#include <intrin.h>
#include <random>

#define no_inline __declspec(noinline)

#define VK_0				0x30
#define VK_1				0x31
#define VK_2				0x32
#define VK_3				0x33
#define VK_4				0x34
#define VK_5				0x35
#define VK_6				0x36
#define VK_7				0x37
#define VK_8				0x38
#define VK_9				0x39
#define VK_A				0x41
#define VK_B				0x42
#define VK_C				0x43
#define VK_D				0x44
#define VK_E				0x45
#define VK_F				0x46
#define VK_G				0x47
#define VK_H				0x48
#define VK_I				0x49
#define VK_J				0x4A
#define VK_K				0x4B
#define VK_L				0x4C
#define VK_M				0x4D
#define VK_N				0x4E
#define VK_O				0x4F
#define VK_P				0x50
#define VK_Q				0x51
#define VK_R				0x52
#define VK_S				0x53
#define VK_T				0x54
#define VK_U				0x55
#define VK_V				0x56
#define VK_W				0x57
#define VK_X				0x58
#define VK_Y				0x59
#define VK_Z				0x5A

#define OUTPUT_NONE			0
#define OUTPUT_CONSOLE		1 << 0
#define OUTPUT_DEBUG		1 << 1
#define OUTPUT_TOAST		1 << 2
#define OUTPUT_MENU			1 << 3
#define OUTPUT_CHAT			1 << 4
#define OUTPUT_PARTY		1 << 5

#define MB_NONE				-1

#define DEFAULT_COLOR		Color_t(175, 150, 255, 255)
#define ALTERNATE_COLOR		Color_t(175, 150, 255, 127)
#define SUCCESS_COLOR		Color_t(50, 255, 100, 255)
#define WARNING_COLOR		Color_t(255, 200, 0, 255)
#define ERROR_COLOR			Color_t(255, 50, 50, 255)
#define INFO_COLOR			Color_t(50, 150, 255, 255)

namespace SDK
{
	void Output(const char* sFunction, const char* sLog = nullptr, Color_t tColor = { 255, 255, 255, 255 },
		int iTo = OUTPUT_CONSOLE, const char* sIcon = nullptr, int iMessageBox = MB_NONE,
		const char* sLeft = "[", const char* sRight = "]");

	void SetClipboard(const std::string& sString);
	std::string GetClipboard();

	std::string GetDate();
	std::string GetTime();

	std::wstring ConvertUtf8ToWide(const std::string& sSource);
	std::string ConvertWideToUTF8(const std::wstring& sSource);

	std::string GetProcessName();
	std::string GetProcessName(DWORD dwProcessID);

	HWND GetProcessWindow();
	HWND GetProcessWindow(DWORD dwProcessID);
	bool IsWindowFocused();
	bool IsWindowFocused(HWND hWindow);

	inline std::default_random_engine Random = {};
	bool StdRandomBool();
	int StdRandomInt(int iMin = 0, int iMax = VALVE_RAND_MAX);
	float StdRandomFloat(float flMin = 0.f, float flMax = 1.f);

	int SeedFileLineHash(int iSeed, const char* sName, int iAdditionalSeed);
	int SharedRandomInt(unsigned iSeed, const char* sName, int iMinVal, int iMaxVal, int iAdditionalSeed);
	void RandomSeed(int iSeed);
	int RandomInt(int iMinVal = 0, int iMaxVal = VALVE_RAND_MAX);
	float RandomFloat(float flMinVal = 0.f, float flMaxVal = 1.f);
	double PlatFloatTime();

	bool W2S(const Vec3& vOrigin, Vec3& vScreen, bool bAlways = false);
	bool IsOnScreen(CBaseEntity* pEntity, const matrix3x4& mTransform, float* pLeft = nullptr, float* pRight = nullptr, float* pTop = nullptr, float* pBottom = nullptr, bool bAll = false);
	bool IsOnScreen(CBaseEntity* pEntity, const Vec3& vOrigin, bool bAll = false);
	bool IsOnScreen(CBaseEntity* pEntity, bool bShouldGetOwner = true);

	void Trace(const Vec3& vStart, const Vec3& vEnd, unsigned int nMask, ITraceFilter* pFilter, CGameTrace* pTrace);
	void TraceHull(const Vec3& vStart, const Vec3& vEnd, const Vec3& vHullMin, const Vec3& vHullMax, unsigned int nMask, ITraceFilter* pFilter, CGameTrace* pTrace);

	bool VisPos(CBaseEntity* pSkip, const CBaseEntity* pEntity, const Vec3& vFrom, const Vec3& vTo, unsigned int nMask = MASK_SHOT | CONTENTS_GRATE);
	bool VisPosCollideable(CBaseEntity* pSkip, const CBaseEntity* pEntity, const Vec3& vFrom, const Vec3& vTo, unsigned int nMask = MASK_SHOT | CONTENTS_GRATE);
	bool VisPosWorld(CBaseEntity* pSkip, const CBaseEntity* pEntity, const Vec3& vFrom, const Vec3& vTo, unsigned int nMask = MASK_SHOT | CONTENTS_GRATE);

	Vec3 PredictOrigin(const Vec3& vOrigin, const Vec3& vVelocity, float flLatency, bool bTrace = true, const Vec3& vMins = {}, const Vec3& vMaxs = {}, unsigned int nMask = MASK_SOLID, float flNormal = 0.f);
	bool PredictOrigin(Vec3& vOut, const Vec3& vOrigin, const Vec3& vVelocity, float flLatency, bool bTrace = true, const Vec3& vMins = {}, const Vec3& vMaxs = {}, unsigned int nMask = MASK_SOLID, float flNormal = 0.f);

	float GetGravity();
	bool FriendlyFire();
	bool IsLoopback();
	int GetRoundState();
	int GetWinningTeam();

	const char* GetClassByIndex(const int nClass, bool bLower = true);
	float AttribHookValue(float value, const char* name, void* econent, void* buffer = nullptr, bool isGlobalConstString = true);
	float MaxSpeed(CTFPlayer* pPlayer, bool bIncludeCrouch = false, bool bIgnoreSpecialAbility = false);

	EWeaponType GetWeaponType(CTFWeaponBase* pWeapon, EWeaponType* pSecondaryType = nullptr);
	void CanAttack(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, const CUserCmd* pCmd, bool& bPrimary, bool& bSecondary, bool& bReloading);
	int IsAttacking(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, const CUserCmd* pCmd, bool bTickBase = false);

	void FixMovement(CUserCmd* pCmd, const Vec3& vCurAngle, const Vec3& vTargetAngle);
	void FixMovement(CUserCmd* pCmd, const Vec3& vTargetAngle);
	bool StopMovement(CTFPlayer* pLocal, CUserCmd* pCmd);

	Vec3 ComputeMove(const CUserCmd* pCmd, CTFPlayer* pLocal, const Vec3& vFrom, const Vec3& vTo);
	void WalkTo(CUserCmd* pCmd, CTFPlayer* pLocal, const Vec3& vFrom, const Vec3& vTo, float flScale = 1.f);
	void WalkTo(CUserCmd* pCmd, CTFPlayer* pLocal, const Vec3& vTo, float flScale = 1.f);

	void GetProjectileFireSetup(CTFPlayer* pPlayer, const Vec3& vAngIn, Vec3 vOffset, Vec3& vPosOut, Vec3& vAngOut, float flForward = 0.f, float flCutoff = 0.1f, bool bInterp = false, bool bAllowFlip = true);

	bool CleanScreenshot();
}