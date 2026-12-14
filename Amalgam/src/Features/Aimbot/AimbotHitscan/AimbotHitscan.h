#pragma once
#include "../../../SDK/SDK.h"

#include "../AimbotGlobal/AimbotGlobal.h"

struct HitscanHitbox_t
{
	const mstudiobbox_t* m_pBox = nullptr; // bone
	std::optional<Vec3> m_vPos = std::nullopt; // custom position
	// otherwise use entity transform

	int m_iHitbox = 0;
};

struct WranglerPoint_t
{
	Vec3 m_vPos = {}; // spot on the target the sentry sees
	Vec3 m_vDot = {}; // where the laser dot goes so the sentry lines up on it
};

class CAimbotHitscan
{
private:
	bool GetWranglerDot(CTFPlayer* pLocal, const Vec3& vFrom, const Vec3& vPoint, float flMaxBehind, bool bDirect, Vec3& vDot);
	const std::vector<WranglerPoint_t>& GetWranglerPoints(CTFPlayer* pLocal, CBaseEntity* pTarget);
	std::unordered_map<int, std::vector<WranglerPoint_t>> m_mWranglerPoints; // per target, per tick

	std::vector<HitscanHitbox_t> GetHitboxes(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CBaseEntity* pTarget);
	int GetHitboxPriority(int nHitbox, CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CBaseEntity* pTarget);
	void GetHitboxInfo(HitscanHitbox_t& tHitbox, CBaseEntity* pTarget, matrix3x4* aBones = nullptr, const matrix3x4** pTransform = nullptr, Vec3* pMins = nullptr, Vec3* pMaxs = nullptr);
	void GetHullInfo(CBaseEntity* pTarget, TickRecord* pRecord = nullptr, const matrix3x4** pTransform = nullptr, Vec3* pMins = nullptr, Vec3* pMaxs = nullptr, float* pModelScale = nullptr);
	std::vector<Vec3> GetHitboxPoints(CBaseEntity* pTarget, CTFWeaponBase* pWeapon, const Vec3& vMins, const Vec3& vMaxs, int nHitbox = 0);
	int CanHit(Target_t& tTarget, CTFPlayer* pLocal, CTFWeaponBase* pWeapon);
	int WranglerRocket(CTFPlayer* pLocal, Target_t& tTarget, Vec3& vAngle);

	bool Aim(const Vec3& vCurAngle, Vec3 vToAngle, Vec3& vOut, int iMethod = Vars::Aimbot::General::AimType.Value);
	void Aim(CUserCmd* pCmd, Vec3& vAngles, int iMethod = Vars::Aimbot::General::AimType.Value);
	bool ShouldFire(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd, const Target_t& tTarget);

	Vec3 m_vEyePos = {};

	int m_iSentryIndex = 0; // our sentry, to notice when it fires a rocket
	int m_iLastRockets = 0;
	double m_dLastRocketFire = 0.0;
	int m_iRocketHold = 0; // ticks the laser has been on the rocket spot (letting the turret turn)

	matrix3x4 m_mMatrix = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } };
	matrix3x4 m_mHullMatrix = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } };

public:
	void Run(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd);
	void RunTriggerbot(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd);
	void TrackSentryRockets(CTFPlayer* pLocal); // every tick, wrangler out or not: notice when our sentry fires a rocket
};

ADD_FEATURE(CAimbotHitscan, AimbotHitscan);