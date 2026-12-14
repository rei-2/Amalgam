#include "AimbotHitscan.h"

#include "../Aimbot.h"
#include "../../Ticks/Ticks.h"
#include "../../Resolver/Resolver.h"
#include "../../NoSpread/NoSpread.h"
#include "../../Simulation/MovementSimulation/MovementSimulation.h"
#include "../../Visuals/Visuals.h"
#include "../../AntiCheatCompatibility/AntiCheatCompatibility.h"
#include "../../Players/PlayerUtils.h"
#include "../../Output/Output.h"

static inline std::vector<Target_t> GetTargets(CTFPlayer* pLocal, CTFWeaponBase* pWeapon)
{
	std::vector<Target_t> vTargets;

	Vec3 vLocalPos = F::Ticks.GetShootPos();
	Vec3 vLocalAngles = I::EngineClient->GetViewAngles();

	{
		auto eGroup = EntityEnum::Invalid;
		if (Vars::Aimbot::General::Target.Value & Vars::Aimbot::General::TargetEnum::Players)
		{
			eGroup = !SDK::FriendlyFire() || Vars::Aimbot::General::Ignore.Value & Vars::Aimbot::General::IgnoreEnum::Team ? EntityEnum::PlayerEnemy : EntityEnum::PlayerAll;
			if (Vars::Aimbot::Hitscan::Modifiers.Value & Vars::Aimbot::Hitscan::ModifiersEnum::ExtinguishTeam &&
				!SDK::FriendlyFire() && SDK::AttribHookValue(0, "jarate_duration", pWeapon) > 0)
				eGroup = EntityEnum::PlayerAll;
		}
		if (pWeapon->GetWeaponID() == TF_WEAPON_MEDIGUN)
			eGroup = Vars::Aimbot::Healing::AutoHeal.Value ? EntityEnum::PlayerTeam : EntityEnum::Invalid;
		bool bHeal = pWeapon->GetWeaponID() == TF_WEAPON_MEDIGUN;

		for (auto pEntity : H::Entities.GetGroup(eGroup))
		{
			if (F::AimbotGlobal.ShouldIgnore(pEntity, pLocal, pWeapon))
				continue;

			bool bTeam = pEntity->m_iTeamNum() == pLocal->m_iTeamNum();
			if (bTeam)
			{
				if (bHeal)
				{
					if (pEntity->As<CTFPlayer>()->InCond(TF_COND_STEALTHED)
						|| Vars::Aimbot::Healing::HealPriority.Value == Vars::Aimbot::Healing::HealPriorityEnum::FriendsOnly
						&& !H::Entities.IsFriend(pEntity->entindex()) && !H::Entities.InParty(pEntity->entindex()))
						continue;
				}
				if (!SDK::FriendlyFire() && SDK::AttribHookValue(0, "jarate_duration", pWeapon) > 0)
				{
					// jarate is only applied on scoped hits, so unscoped shots can't extinguish
					if (!pEntity->As<CTFPlayer>()->InCond(TF_COND_BURNING) || !pLocal->InCond(TF_COND_ZOOMED))
						continue;
				}
			}

			float flFOVTo; Vec3 vPos, vAngleTo;
			if (!F::AimbotGlobal.PlayerBoneInFOV(pEntity->As<CTFPlayer>(), vLocalPos, vLocalAngles, flFOVTo, vPos, vAngleTo, Vars::Aimbot::Hitscan::Hitboxes.Value))
				continue;

			float flDistTo = vLocalPos.DistToSqr(vPos);
			int iPriority = F::AimbotGlobal.GetPriority(pEntity->entindex());
			if (bTeam && !bHeal && !SDK::FriendlyFire() && SDK::AttribHookValue(0, "jarate_duration", pWeapon) > 0) // burning teammate to extinguish, same priority as cheaters
				iPriority = F::PlayerUtils.m_vTags[F::PlayerUtils.TagToIndex(CHEATER_TAG)].m_iPriority;
			if (bTeam && bHeal)
			{
				iPriority = 0;
				switch (Vars::Aimbot::Healing::HealPriority.Value)
				{
				case Vars::Aimbot::Healing::HealPriorityEnum::PrioritizeFriends:
					if (H::Entities.IsFriend(pEntity->entindex()) || H::Entities.InParty(pEntity->entindex()))
						iPriority = std::numeric_limits<int>::max();
					break;
				case Vars::Aimbot::Healing::HealPriorityEnum::PrioritizeTeam:
					iPriority = std::numeric_limits<int>::max();
				}
			}
			vTargets.emplace_back(pEntity, TargetEnum::Player, vPos, vAngleTo, flFOVTo, flDistTo, iPriority);
		}

		if (pWeapon->GetWeaponID() == TF_WEAPON_MEDIGUN)
			return vTargets;
	}

	if (Vars::Aimbot::General::Target.Value & Vars::Aimbot::General::TargetEnum::Building)
	{
		for (auto pEntity : H::Entities.GetGroup(EntityEnum::BuildingEnemy))
		{
			if (F::AimbotGlobal.ShouldIgnore(pEntity, pLocal, pWeapon))
				continue;

			float flFOVTo; Vec3 vPos, vAngleTo;
			if (!F::AimbotGlobal.EntityCenterInFOV(pEntity, vLocalPos, vLocalAngles, flFOVTo, vPos, vAngleTo))
				continue;

			float flDistTo = vLocalPos.DistToSqr(vPos);
			vTargets.emplace_back(pEntity, pEntity->IsSentrygun() ? TargetEnum::Sentry : pEntity->IsDispenser() ? TargetEnum::Dispenser : TargetEnum::Teleporter, vPos, vAngleTo, flFOVTo, flDistTo);
		}
	}

	if (Vars::Aimbot::General::Target.Value & Vars::Aimbot::General::TargetEnum::Stickies)
	{
		for (auto pEntity : H::Entities.GetGroup(EntityEnum::WorldProjectile))
		{
			if (F::AimbotGlobal.ShouldIgnore(pEntity, pLocal, pWeapon))
				continue;

			float flFOVTo; Vec3 vPos, vAngleTo;
			if (!F::AimbotGlobal.EntityCenterInFOV(pEntity, vLocalPos, vLocalAngles, flFOVTo, vPos, vAngleTo))
				continue;

			float flDistTo = vLocalPos.DistToSqr(vPos);
			vTargets.emplace_back(pEntity, TargetEnum::Sticky, vPos, vAngleTo, flFOVTo, flDistTo);
		}
	}

	if (Vars::Aimbot::General::Target.Value & Vars::Aimbot::General::TargetEnum::NPCs)
	{
		for (auto pEntity : H::Entities.GetGroup(EntityEnum::WorldNPC))
		{
			if (F::AimbotGlobal.ShouldIgnore(pEntity, pLocal, pWeapon))
				continue;

			float flFOVTo; Vec3 vPos, vAngleTo;
			if (!F::AimbotGlobal.EntityCenterInFOV(pEntity, vLocalPos, vLocalAngles, flFOVTo, vPos, vAngleTo))
				continue;

			float flDistTo = vLocalPos.DistToSqr(vPos);
			vTargets.emplace_back(pEntity, TargetEnum::NPC, vPos, vAngleTo, flFOVTo, flDistTo);
		}
	}

	if (Vars::Aimbot::General::Target.Value & Vars::Aimbot::General::TargetEnum::Bombs)
	{
		for (auto pEntity : H::Entities.GetGroup(EntityEnum::WorldBomb))
		{
			if (F::AimbotGlobal.ShouldIgnore(pEntity, pLocal, pWeapon))
				continue;

			float flFOVTo; Vec3 vPos, vAngleTo;
			if (!F::AimbotGlobal.EntityCenterInFOV(pEntity, vLocalPos, vLocalAngles, flFOVTo, vPos, vAngleTo))
				continue;

			float flDistTo = vLocalPos.DistToSqr(vPos);
			vTargets.emplace_back(pEntity, TargetEnum::Bomb, vPos, vAngleTo, flFOVTo, flDistTo);
		}
	}

	return vTargets;
}



static inline CObjectSentrygun* GetOwnSentry(CTFPlayer* pLocal)
{
	for (auto pEntity : H::Entities.GetGroup(EntityEnum::BuildingTeam))
	{
		if (pEntity->IsSentrygun() && pEntity->As<CBaseObject>()->m_hBuilder().GetEntryIndex() == pLocal->entindex())
			return pEntity->As<CObjectSentrygun>();
	}
	return nullptr;
}

// wrangler: where the laser dot has to land so the sentry (which turns toward the dot and shoots from itself)
// fires along a line that crosses vPoint. the dot is placed by our eyes, so it needs a surface we can see:
// the point itself when bDirect and we see it, otherwise the first surface behind it on the sentry's line
bool CAimbotHitscan::GetWranglerDot(CTFPlayer* pLocal, const Vec3& vFrom, const Vec3& vPoint, float flMaxBehind, bool bDirect, Vec3& vDot)
{
	const Vec3 vEye = pLocal->GetShootPos();
	CTraceFilterWorldAndPropsOnly filter = {};
	CGameTrace trace = {};

	if (bDirect)
	{
		SDK::Trace(vEye, vPoint, MASK_SHOT, &filter, &trace);
		if (trace.endpos.DistTo(vPoint) < 16.f)
		{
			vDot = vPoint;
			return true;
		}
	}

	if (vFrom.DistTo(vPoint) < 1.f)
		return false;
	const Vec3 vDir = (vPoint - vFrom).Normalized();
	SDK::Trace(vPoint - vDir * 4.f, vPoint + vDir * flMaxBehind, MASK_SHOT, &filter, &trace);
	if (trace.fraction == 1.f)
		return false;

	const Vec3 vSurface = trace.endpos;
	SDK::Trace(vEye, vSurface, MASK_SHOT, &filter, &trace);
	if (trace.endpos.DistTo(vSurface) > 16.f)
		return false;

	vDot = vSurface;
	return true;
}

// wrangler: every spot on the target (center, head, feet) that the sentry sees, with the dot that lines the sentry up on it
// cached per target for the tick, Run clears it
const std::vector<WranglerPoint_t>& CAimbotHitscan::GetWranglerPoints(CTFPlayer* pLocal, CBaseEntity* pTarget)
{
	auto itCache = m_mWranglerPoints.find(pTarget->entindex());
	if (itCache != m_mWranglerPoints.end())
		return itCache->second;

	std::vector<WranglerPoint_t> vPoints = {};
	if (auto pSentry = GetOwnSentry(pLocal))
	{
		const Vec3 vSentry = pSentry->m_vecOrigin() + pSentry->GetOffset() / 2 * pSentry->m_flModelScale();
		const bool bPlayer = pTarget->IsPlayer();

		Vec3 vOrigin = pTarget->m_vecOrigin();
		if (bPlayer)
		{
			MoveStorage tMoveStorage; // run movesim based on ping
			F::MoveSim.Initialize(pTarget, tMoveStorage);
			if (!tMoveStorage.m_bFailed)
			{
				for (int i = 1 - TIME_TO_TICKS(F::Backtrack.GetReal()); i <= 0; i++)
				{
					F::MoveSim.RunTick(tMoveStorage);
					vOrigin = tMoveStorage.m_vPredictedOrigin;
				}
			}
			F::MoveSim.Restore(tMoveStorage);
		}

		std::vector<Vec3> vCandidates = { vOrigin + pTarget->GetOffset() / 2 };
		if (bPlayer)
		{
			vCandidates.push_back(vOrigin + Vec3(0.f, 0.f, pTarget->m_vecMaxs().z * 0.9f)); // head
			vCandidates.push_back(vOrigin + Vec3(0.f, 0.f, pTarget->m_vecMins().z + 6.f)); // feet
		}

		for (auto& vPoint : vCandidates)
		{
			if (vSentry.DistToSqr(vPoint) > powf(8192.f, 2.f)
				|| !SDK::VisPosWorld(nullptr, pTarget, vSentry, vPoint))
				continue;

			Vec3 vDot;
			if (GetWranglerDot(pLocal, vSentry, vPoint, 1024.f, true, vDot))
				vPoints.push_back({ vPoint, vDot });
		}
	}

	return m_mWranglerPoints.emplace(pTarget->entindex(), std::move(vPoints)).first->second;
}

std::vector<HitscanHitbox_t> CAimbotHitscan::GetHitboxes(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CBaseEntity* pTarget)
{
	std::vector<HitscanHitbox_t> vHitboxes = {};

	if (!pTarget->IsPlayer())
	{
		vHitboxes.emplace_back();
		return vHitboxes;
	}

	if (auto pSet = pTarget->As<CBaseAnimating>()->GetHitboxSet())
	{
		std::vector<std::tuple<const mstudiobbox_t*, int, int>> vBones;
		for (int nHitbox = 0; nHitbox < pSet->numhitboxes; nHitbox++)
		{
			int iPriority = GetHitboxPriority(nHitbox, pLocal, pWeapon, pTarget);
			if (iPriority == -1)
				continue;

			auto pBox = pSet->pHitbox(nHitbox);
			if (!pBox)
				continue;

			vBones.emplace_back(pBox, nHitbox, iPriority);
		}
		std::sort(vBones.begin(), vBones.end(), [&](const auto& a, const auto& b) -> bool
		{
			return std::get<2>(a) < std::get<2>(b);
		});
		vHitboxes.reserve(vBones.size());
		for (auto& [pBox, nHitbox, _] : vBones)
			vHitboxes.emplace_back(pBox, std::nullopt, nHitbox);
	}

	return vHitboxes;
}

int CAimbotHitscan::GetHitboxPriority(int nHitbox, CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CBaseEntity* pTarget)
{
	if (!F::AimbotGlobal.IsHitboxValid(pTarget, nHitbox, Vars::Aimbot::Hitscan::Hitboxes.Value))
		return -1;

	bool bHeadshot = false;
	switch (pWeapon->GetWeaponID())
	{
	case TF_WEAPON_SNIPERRIFLE:
	case TF_WEAPON_SNIPERRIFLE_DECAP:
	case TF_WEAPON_SNIPERRIFLE_CLASSIC:
	{
		auto pSniperRifle = pWeapon->As<CTFSniperRifle>();

		if (G::CanHeadshot
			|| pLocal->InCond(TF_COND_AIMING) && (pSniperRifle->GetRifleType() == RIFLE_JARATE && SDK::AttribHookValue(0, "jarate_duration", pWeapon) > 0 || Vars::Aimbot::Hitscan::Modifiers.Value & Vars::Aimbot::Hitscan::ModifiersEnum::WaitForHeadshot))
			bHeadshot = true;
		break;
	}
	case TF_WEAPON_REVOLVER:
	{
		if (SDK::AttribHookValue(0, "set_weapon_mode", pWeapon) == 1 && (pWeapon->AmbassadorCanHeadshot() || Vars::Aimbot::Hitscan::Modifiers.Value & Vars::Aimbot::Hitscan::ModifiersEnum::WaitForHeadshot))
			bHeadshot = true;
	}
	}

	if (Vars::Aimbot::Hitscan::Hitboxes.Value & Vars::Aimbot::Hitscan::HitboxesEnum::BodyaimIfLethal && bHeadshot)
	{
		auto pPlayer = pTarget->As<CTFPlayer>();

		switch (pWeapon->GetWeaponID())
		{
		case TF_WEAPON_SNIPERRIFLE:
		case TF_WEAPON_SNIPERRIFLE_DECAP:
		case TF_WEAPON_SNIPERRIFLE_CLASSIC:
		{
			auto pSniperRifle = pWeapon->As<CTFSniperRifle>();

			int iDamage = ceilf(std::max(pSniperRifle->m_flChargedDamage(), 50.f) * pSniperRifle->GetBodyshotMult(pPlayer));
			if (pPlayer->m_iHealth() <= iDamage)
				bHeadshot = false;
			break;
		}
		case TF_WEAPON_REVOLVER:
		{
			if (SDK::AttribHookValue(0, "set_weapon_mode", pWeapon) == 1)
			{
				float flDistTo = pTarget->m_vecOrigin().DistTo(pLocal->m_vecOrigin());

				float flMult = SDK::AttribHookValue(1, "mult_dmg", pWeapon);
				int iDamage = ceilf(Math::RemapVal(flDistTo, 90.f, 900.f, 60.f, 21.f) * flMult);
				if (pPlayer->m_iHealth() <= iDamage)
					bHeadshot = false;
			}
		}
		}
	}
	
	bool bHeadOnly = bHeadshot && Vars::Aimbot::Hitscan::Hitboxes.Value & Vars::Aimbot::Hitscan::HitboxesEnum::HeadshotOnly;

	int iHeadPriority = bHeadshot ? 0 : 1;
	int iBodyPriority = bHeadOnly ? -1 : bHeadshot ? 1 : 0;
	int iMiscPriority = bHeadOnly ? -1 : 2;
	int iLimbPriority = bHeadOnly ? -1 : 3;

	switch (pTarget->GetHitboxToBase(nHitbox))
	{
	case HITBOX_HEAD: return iHeadPriority;
	case HITBOX_SPINE0:
	case HITBOX_SPINE1:
	case HITBOX_SPINE2:
	case HITBOX_SPINE3: return iBodyPriority;
	case HITBOX_PELVIS: return iMiscPriority;
	}

	return iLimbPriority;
};

void CAimbotHitscan::GetHitboxInfo(HitscanHitbox_t& tHitbox, CBaseEntity* pTarget, matrix3x4* aBones, const matrix3x4** pTransform, Vec3* pMins, Vec3* pMaxs)
{
	if (pMins && pMaxs)
	{
		if (tHitbox.m_pBox)
		{
			*pMins = tHitbox.m_pBox->bbmin;
			*pMaxs = tHitbox.m_pBox->bbmax;
		}
		else if (pTarget)
		{
			*pMins = pTarget->m_vecMins();
			*pMaxs = pTarget->m_vecMaxs();
		}
	}

	if (pTransform)
	{
		if (aBones && tHitbox.m_pBox)
			*pTransform = &aBones[tHitbox.m_pBox->bone];
		else if (tHitbox.m_vPos)
			*pTransform = &m_mMatrix, Math::MatrixInitialize(m_mMatrix, *tHitbox.m_vPos, false);
		else if (pTarget)
			*pTransform = &pTarget->m_Collision()->CollisionToWorldTransform();
	}
}

void CAimbotHitscan::GetHullInfo(CBaseEntity* pTarget, TickRecord* pRecord, const matrix3x4** pTransform, Vec3* pMins, Vec3* pMaxs, float* pModelScale)
{
	if (!pTarget->IsPlayer())
		return; // only really important for player targets to check that our trace will be in the bbox

	if (pModelScale)
		*pModelScale = pTarget->As<CBaseAnimating>()->m_flModelScale();

	if (pMins && pMaxs)
	{
		float flModelScale = pModelScale ? *pModelScale : 1.f;
		auto pGameRules = I::TFGameRules();
		auto pViewVectors = pGameRules ? pGameRules->GetViewVectors() : nullptr;
		*pMins = (pViewVectors ? pViewVectors->m_vHullMin : Vec3(-24, -24, 0)) * flModelScale;
		*pMaxs = (pViewVectors ? pViewVectors->m_vHullMax : Vec3(24, 24, 82)) * flModelScale;
	}

	if (pTransform && pRecord)
		*pTransform = &m_mHullMatrix, Math::MatrixInitialize(m_mHullMatrix, pRecord->m_vOrigin, false);
}

std::vector<Vec3> CAimbotHitscan::GetHitboxPoints(CBaseEntity* pTarget, CTFWeaponBase* pWeapon, const Vec3& vMins, const Vec3& vMaxs, int nHitbox)
{
	std::vector<Vec3> vPoints = { Vec3() };

	bool bPlayer = pTarget->IsPlayer();
	if (bPlayer && !F::AimbotGlobal.ShouldMultipoint(pTarget, nHitbox, Vars::Aimbot::Hitscan::MultipointHitboxes.Value)
		|| pWeapon->GetWeaponID() == TF_WEAPON_LASER_POINTER)
		return vPoints;

	switch (Vars::Aimbot::General::AimType.Value)
	{
	case Vars::Aimbot::General::AimTypeEnum::Smooth:
	case Vars::Aimbot::General::AimTypeEnum::Assistive:
		if (!Vars::Aimbot::General::AssistStrength.Value)
			return vPoints; // triggerbot
	}

	float flScale = !bPlayer ? 0.5f : Vars::Aimbot::Hitscan::MultipointScale.Value / 100;
	Vec3 vMinsS = (vMins - vMaxs) / 2 * flScale;
	Vec3 vMaxsS = (vMaxs - vMins) / 2 * flScale;

	vPoints = {
		Vec3(),
		Vec3(vMinsS.x, vMinsS.y, vMaxsS.z),
		Vec3(vMaxsS.x, vMinsS.y, vMaxsS.z),
		Vec3(vMinsS.x, vMaxsS.y, vMaxsS.z),
		Vec3(vMaxsS.x, vMaxsS.y, vMaxsS.z),
		Vec3(vMinsS.x, vMinsS.y, vMinsS.z),
		Vec3(vMaxsS.x, vMinsS.y, vMinsS.z),
		Vec3(vMinsS.x, vMaxsS.y, vMinsS.z),
		Vec3(vMaxsS.x, vMaxsS.y, vMinsS.z)
	};

	return vPoints;
}

int CAimbotHitscan::CanHit(Target_t& tTarget, CTFPlayer* pLocal, CTFWeaponBase* pWeapon)
{
	if (Vars::Aimbot::General::Ignore.Value & Vars::Aimbot::General::IgnoreEnum::Unsimulated && H::Entities.GetChoke(tTarget.m_pEntity->entindex()) > Vars::Aimbot::General::TickTolerance.Value)
		return false;

	m_vEyePos = pLocal->GetShootPos();

	// the wrangled sentry shoots from itself, not from us: range and sight are checked from the sentry,
	// on several points of the target, and our eyes only have to be able to put the laser dot on a surface
	if (pWeapon->GetWeaponID() == TF_WEAPON_LASER_POINTER)
	{
		int iReturn = false;
		for (auto& tPoint : GetWranglerPoints(pLocal, tTarget.m_pEntity))
		{
			Vec3 vAngles; bool bChanged = Aim(G::CurrentUserCmd->viewangles, Math::CalcAngle(m_vEyePos, tPoint.m_vDot), vAngles);
			if (!F::AimbotGlobal.ShouldAimAtAngle(vAngles))
				continue;

			if (!bChanged)
			{
				tTarget.m_vAngleTo = vAngles;
				tTarget.m_vPos = tPoint.m_vPos;
				return true;
			}
			if (iReturn != 2 || vAngles.DeltaAngle(G::CurrentUserCmd->viewangles).Length2DSqr() < tTarget.m_vAngleTo.DeltaAngle(G::CurrentUserCmd->viewangles).Length2DSqr())
				tTarget.m_vAngleTo = vAngles;
			iReturn = 2;
		}
		return iReturn;
	}

	bool bPlayer = tTarget.m_pEntity->IsPlayer();
	bool bWrangler = false;
	float flMaxRangeSqr = powf(pWeapon->GetRange(), 2.f);

	std::vector<TickRecord*> vRecords = {};
	if (F::Backtrack.GetRecords(tTarget.m_pEntity, vRecords) && !bWrangler)
	{
		vRecords = F::Backtrack.GetValidRecords(vRecords, pLocal);
		if (vRecords.empty())
			return false;
	}
	else
	{
		F::Backtrack.m_tRecord = { tTarget.m_pEntity->m_flSimulationTime(), tTarget.m_pEntity->m_vecOrigin(), Vec3(), Vec3() };
		if (!tTarget.m_pEntity->SetupBones(F::Backtrack.m_tRecord.m_aBones, MAXSTUDIOBONES, BONE_USED_BY_ANYTHING, tTarget.m_pEntity->m_flSimulationTime()))
			return false;

		vRecords = { &F::Backtrack.m_tRecord };
	}

	auto vHitboxes = GetHitboxes(pLocal, pWeapon, tTarget.m_pEntity);
	if (vHitboxes.empty())
		return false;

	int iReturn = false;

	std::optional<Vec3> vPeekPos = std::nullopt;
	if (Vars::Aimbot::Hitscan::PeekAmount.Value && pWeapon->GetWeaponSpread())
	{
		switch (Vars::Aimbot::Hitscan::PeekCheck.Value)
		{
		case Vars::Aimbot::Hitscan::PeekCheckEnum::DoubletapOnly:
			if (!F::Ticks.GetTicks(pWeapon))
				break;
			[[fallthrough]];
		case Vars::Aimbot::Hitscan::PeekCheckEnum::Always:
			vPeekPos = m_vEyePos - pLocal->m_vecVelocity() * TICKS_TO_TIME(Vars::Aimbot::Hitscan::PeekAmount.Value);
		}
	}

	// if we're doubletapping, we can't change viewangles so work around that
	static int iTargetBone = 0;
	Vec3* pHoldAngle = F::Ticks.GetShootAngle(); if (pHoldAngle && bPlayer && vRecords.size() > 1)
	{
		Vec3 vHoldAngle = *pHoldAngle - F::NoSpread.GetOffset();
		std::sort(vRecords.begin(), vRecords.end(), [&](const TickRecord* a, const TickRecord* b) -> bool
		{
			Vec3 vPosA = { a->m_aBones[iTargetBone][0][3], a->m_aBones[iTargetBone][1][3], a->m_aBones[iTargetBone][2][3] };
			Vec3 vPosB = { b->m_aBones[iTargetBone][0][3], b->m_aBones[iTargetBone][1][3], b->m_aBones[iTargetBone][2][3] };
			Vec3 vAnglesA = Math::CalcAngle(m_vEyePos, vPosA);
			Vec3 vAnglesB = Math::CalcAngle(m_vEyePos, vPosB);
			return vHoldAngle.DeltaAngle(vAnglesA).Length2DSqr() < vHoldAngle.DeltaAngle(vAnglesB).Length2DSqr();
		});
	}

	float flBoneScale = std::max(Vars::Aimbot::Hitscan::BoneSizeMinimumScale.Value, Vars::Aimbot::Hitscan::MultipointScale.Value / 100.f);
	float flBoneSubtract = Vars::Aimbot::Hitscan::BoneSizeSubtract.Value;
	float flModelScale = 1.f;
	Vec3 vMins, vMaxs, vHullMins, vHullMaxs;
	const matrix3x4* pTransform = &m_mMatrix, *pHullTransform = nullptr;

	GetHullInfo(tTarget.m_pEntity, nullptr, nullptr, &vHullMins, &vHullMaxs, &flModelScale);
	for (auto pRecord : vRecords)
	{
		bool bRunPeekCheck = vPeekPos.has_value();
		auto aBones = pRecord->m_aBones;

		GetHullInfo(tTarget.m_pEntity, bPlayer && !bWrangler ? pRecord : nullptr, &pHullTransform);
		for (auto& tHitbox : vHitboxes)
		{
			GetHitboxInfo(tHitbox, tTarget.m_pEntity, aBones, &pTransform, &vMins, &vMaxs);
			Vec3 vCheckMins = (vMins + flBoneSubtract / flModelScale) * flBoneScale;
			Vec3 vCheckMaxs = (vMaxs - flBoneSubtract / flModelScale) * flBoneScale;
			Vec3 vOrigin; Math::VectorTransform({}, *pTransform, vOrigin);
			Vec3 vCenter; Math::VectorTransform((vMins + vMaxs) / 2, *pTransform, vCenter);
			Vec3 vOffset = vCenter - vOrigin;

			std::vector<Vec3> vPoints = GetHitboxPoints(tTarget.m_pEntity, pWeapon, vMins, vMaxs, tHitbox.m_iHitbox);
			for (auto& vPoint : vPoints)
			{
				Math::VectorTransform(vPoint, *pTransform, vOrigin); vOrigin += vOffset;
				if (m_vEyePos.DistToSqr(vOrigin) > flMaxRangeSqr)
					continue;

				if (bRunPeekCheck)
				{
					bRunPeekCheck = false;
					if (!SDK::VisPos(pLocal, tTarget.m_pEntity, *vPeekPos, vOrigin))
						goto skip; // if we can't hit our primary hitbox, don't bother
				}

				Vec3 vAngles; bool bChanged = Aim(G::CurrentUserCmd->viewangles, Math::CalcAngle(m_vEyePos, vOrigin), vAngles);
				if (pHoldAngle) vAngles -= F::NoSpread.GetOffset(); // hold angle recorded with nospread, correct it
				if (!F::AimbotGlobal.ShouldAimAtAngle(vAngles) || !bChanged && !SDK::VisPos(pLocal, tTarget.m_pEntity, m_vEyePos, vOrigin))
					continue;

				// for the time being, no vischecks against other hitboxes
				Vec3 vForward; Math::AngleVectors(vAngles, &vForward);
				if ((!bChanged || Math::RayToOBB(m_vEyePos, vForward, vCheckMins, vCheckMaxs, *pTransform, flModelScale) && SDK::VisPos(pLocal, tTarget.m_pEntity, m_vEyePos, m_vEyePos + vForward * m_vEyePos.DistTo(vOrigin)))
					&& (!pHullTransform || Math::RayToOBB(m_vEyePos, vForward, vHullMins, vHullMaxs, *pHullTransform)))
				{
					tTarget.m_vAngleTo = vAngles;
					tTarget.m_pRecord = pRecord;
					tTarget.m_vPos = vOrigin;
					if (tHitbox.m_pBox)
					{
						tTarget.m_bBacktrack = true;
						tTarget.m_nAimedHitbox = tHitbox.m_iHitbox;
						iTargetBone = tHitbox.m_pBox->bone;
					}
					return true;
				}
				else if (bChanged && SDK::VisPos(pLocal, tTarget.m_pEntity, m_vEyePos, vOrigin))
				{
					if (iReturn != 2 || vAngles.DeltaAngle(G::CurrentUserCmd->viewangles).Length2DSqr() < tTarget.m_vAngleTo.DeltaAngle(G::CurrentUserCmd->viewangles).Length2DSqr())
						tTarget.m_vAngleTo = vAngles;
					iReturn = 2;
				}
			}
		}

		skip: continue;
	}

	return iReturn;
}



bool CAimbotHitscan::ShouldFire(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd, const Target_t& tTarget)
{
	if (!Vars::Aimbot::General::AutoShoot.Value)
		return false;

	// extinguishing a burning teammate doesn't need charge or a headshot
	if (tTarget.m_pEntity->IsPlayer() && tTarget.m_pEntity->m_iTeamNum() == pLocal->m_iTeamNum()
		&& !SDK::FriendlyFire() && SDK::AttribHookValue(0, "jarate_duration", pWeapon) > 0)
		return true;

	if (Vars::Aimbot::Hitscan::Modifiers.Value & Vars::Aimbot::Hitscan::ModifiersEnum::WaitForHeadshot
		&& tTarget.m_pEntity->IsPlayer())
	{
		switch (pWeapon->GetWeaponID())
		{
		case TF_WEAPON_SNIPERRIFLE:
		case TF_WEAPON_SNIPERRIFLE_DECAP:
			if (!G::CanHeadshot && pLocal->InCond(TF_COND_AIMING) && pWeapon->As<CTFSniperRifle>()->GetRifleType() != RIFLE_JARATE)
				return false;
			break;
		case TF_WEAPON_SNIPERRIFLE_CLASSIC:
			if (!G::CanHeadshot)
				return false;
			break;
		case TF_WEAPON_REVOLVER:
			if (SDK::AttribHookValue(0, "set_weapon_mode", pWeapon) == 1 && !pWeapon->AmbassadorCanHeadshot())
				return false;
		}
	}

	if (Vars::Aimbot::Hitscan::Modifiers.Value & Vars::Aimbot::Hitscan::ModifiersEnum::WaitForCharge)
	{
		switch (pWeapon->GetWeaponID())
		{
		case TF_WEAPON_SNIPERRIFLE:
		case TF_WEAPON_SNIPERRIFLE_DECAP:
		case TF_WEAPON_SNIPERRIFLE_CLASSIC:
		{
			auto pSniperRifle = pWeapon->As<CTFSniperRifle>();
			if (!pLocal->InCond(TF_COND_AIMING) || pSniperRifle->m_flChargedDamage() == 150.f)
				break;

			if (tTarget.m_pEntity->IsPlayer())
			{
				auto pPlayer = tTarget.m_pEntity->As<CTFPlayer>();
				if (tTarget.m_nAimedHitbox == HITBOX_HEAD && (pWeapon->GetWeaponID() != TF_WEAPON_SNIPERRIFLE_CLASSIC || pSniperRifle->m_flChargedDamage() == 150.f))
				{
					int iDamage = ceilf(std::max(pSniperRifle->m_flChargedDamage(), 50.f) * pSniperRifle->GetHeadshotMult(pPlayer));
					if (pPlayer->m_iHealth() <= iDamage && (G::CanHeadshot || pLocal->IsCritBoosted()))
						break;
				}
				else
				{
					int iDamage = ceilf(std::max(pSniperRifle->m_flChargedDamage(), 50.f) * pSniperRifle->GetBodyshotMult(pPlayer));
					if (pPlayer->m_iHealth() <= iDamage)
						break;
				}
			}
			else if (tTarget.m_pEntity->IsBuilding())
			{
				auto pBuilding = tTarget.m_pEntity->As<CBaseObject>();
				int iDamage = ceilf(std::max(pSniperRifle->m_flChargedDamage(), 50.f));
				if (pBuilding->m_iHealth() <= iDamage)
					break;
			}
			else
				break;
			
			return false;
		}
		}
	}

	return true;
}

bool CAimbotHitscan::Aim(const Vec3& vCurAngle, Vec3 vToAngle, Vec3& vOut, int iMethod)
{
	if (Vec3* pHoldAngle = F::Ticks.GetShootAngle())
	{
		vOut = *pHoldAngle;
		return true;
	}

	bool bReturn = false;
	if (auto pLocal = H::Entities.GetLocal())
		vToAngle -= pLocal->m_vecPunchAngle();
	switch (iMethod)
	{
	case Vars::Aimbot::General::AimTypeEnum::Plain:
	case Vars::Aimbot::General::AimTypeEnum::Silent:
	case Vars::Aimbot::General::AimTypeEnum::Locking:
		vOut = vToAngle;
		break;
	case Vars::Aimbot::General::AimTypeEnum::Smooth:
		vOut = vCurAngle.LerpAngle(vToAngle, Vars::Aimbot::General::AssistStrength.Value / 100.f);
		bReturn = true;
		break;
	case Vars::Aimbot::General::AimTypeEnum::Assistive:
		Vec3 vMouseDelta = G::CurrentUserCmd->viewangles.DeltaAngle(G::LastUserCmd->viewangles);
		Vec3 vTargetDelta = vToAngle.DeltaAngle(G::LastUserCmd->viewangles);
		float flMouseDelta = vMouseDelta.Length2DSqr(), flTargetDelta = vTargetDelta.Length2DSqr();
		vTargetDelta = vTargetDelta.Normalized() * sqrtf(std::min(flMouseDelta, flTargetDelta));
		vOut = vCurAngle - vMouseDelta + vMouseDelta.LerpAngle(vTargetDelta, Vars::Aimbot::General::AssistStrength.Value / 100.f);
		bReturn = true;
		break;
	}

	//if (iMethod != Vars::Aimbot::General::AimTypeEnum::Silent || F::AntiCheatCompatibility.Active())
		Math::ClampAngles(vOut);
	return bReturn;
}

// assume angle calculated outside with other overload
void CAimbotHitscan::Aim(CUserCmd* pCmd, Vec3& vAngles, int iMethod)
{
	bool bUnsure = F::Ticks.IsTimingUnsure();
	switch (iMethod)
	{
	case Vars::Aimbot::General::AimTypeEnum::Plain:
		if (G::Attacking != 1 && !bUnsure)
			break;
		[[fallthrough]];
	case Vars::Aimbot::General::AimTypeEnum::Smooth:
	case Vars::Aimbot::General::AimTypeEnum::Assistive:
		pCmd->viewangles = vAngles;
		I::EngineClient->SetViewAngles(vAngles);
		break;
	case Vars::Aimbot::General::AimTypeEnum::Silent:
		if (G::Attacking == 1 || bUnsure)
		{
			SDK::FixMovement(pCmd, vAngles);
			pCmd->viewangles = vAngles;
			G::SilentAngles = true;
		}
		break;
	case Vars::Aimbot::General::AimTypeEnum::Locking:
		SDK::FixMovement(pCmd, vAngles);
		pCmd->viewangles = vAngles;
		G::SilentAngles = true;
	}
}

static inline void DrawVisuals(CTFPlayer* pLocal, Target_t& tTarget, int nWeaponID)
{
	if (G::Attacking == 1)
	{
		G::AimTarget = { tTarget.m_pEntity->entindex(), I::GlobalVars->tickcount };
		G::AimPoint = { tTarget.m_vPos, I::GlobalVars->tickcount };
	}
	else
	{
		G::AimTarget = { tTarget.m_pEntity->entindex(), I::GlobalVars->tickcount, 0 };
		G::AimPoint = { tTarget.m_vPos, I::GlobalVars->tickcount, 0 };
	}

	if (G::Attacking == 1 && nWeaponID != TF_WEAPON_LASER_POINTER)
	{
		bool bLine = Vars::Visuals::Line::TracersEnabled.Value;
		bool bBoxes = Vars::Visuals::Hitbox::BonesEnabled.Value & Vars::Visuals::Hitbox::BonesEnabledEnum::OnShot;
		if (bLine || bBoxes)
		{
			G::LineStorage.clear();
			G::BoxStorage.clear();
			G::PathStorage.clear();

			if (bLine)
			{
				Vec3 vEyePos = pLocal->GetShootPos();
				float flDist = vEyePos.DistTo(tTarget.m_vPos);
				Vec3 vForward; Math::AngleVectors(tTarget.m_vAngleTo + pLocal->m_vecPunchAngle(), &vForward);

				if (Vars::Colors::LineIgnoreZ.Value.a)
					G::LineStorage.emplace_back(std::pair<Vec3, Vec3>(vEyePos, vEyePos + vForward * flDist), I::GlobalVars->curtime + Vars::Visuals::Line::DrawDuration.Value, Vars::Colors::LineIgnoreZ.Value);
				if (Vars::Colors::Line.Value.a)
					G::LineStorage.emplace_back(std::pair<Vec3, Vec3>(vEyePos, vEyePos + vForward * flDist), I::GlobalVars->curtime + Vars::Visuals::Line::DrawDuration.Value, Vars::Colors::Line.Value, true);
			}
			if (bBoxes)
			{
				auto vBoxes = F::Visuals.GetHitboxes(tTarget.m_pRecord->m_aBones, tTarget.m_pEntity->As<CBaseAnimating>(), {}, tTarget.m_nAimedHitbox);
				G::BoxStorage.insert(G::BoxStorage.end(), vBoxes.begin(), vBoxes.end());
			}
		}
	}
}

void CAimbotHitscan::TrackSentryRockets(CTFPlayer* pLocal)
{	// a rocket fired by hand or by the sentry itself also starts the 3 second refire
	auto pSentry = GetOwnSentry(pLocal);
	if (!pSentry)
	{
		m_iSentryIndex = m_iLastRockets = 0;
		return;
	}

	const int iRockets = pSentry->m_iAmmoRockets();
	if (pSentry->entindex() != m_iSentryIndex)
		m_iSentryIndex = pSentry->entindex(); // a different sentry, nothing fired yet
	else if (iRockets < m_iLastRockets)
		m_dLastRocketFire = SDK::PlatFloatTime(), m_iRocketHold = 0;
	m_iLastRockets = iRockets;
}

// wrangled sentry rockets: the rocket flies straight (1100 u/s, no gravity), so the intercept is exact:
// walk the target forward until the rocket would reach it. the sentry turns toward the laser dot, so the dot
// goes on the floor under a grounded target, or on the first surface behind an airborne one (within splash)
// returns 0 nothing, 1 aiming (letting the turret turn), 2 aiming and fire
int CAimbotHitscan::WranglerRocket(CTFPlayer* pLocal, Target_t& tTarget, Vec3& vAngle)
{
	auto pSentry = GetOwnSentry(pLocal);
	const double dTime = SDK::PlatFloatTime();
	if (!pSentry || pSentry->m_bMiniBuilding() || pSentry->m_iUpgradeLevel() < 3 || pSentry->m_bBuilding())
	{
		m_iRocketHold = 0;
		return 0;
	}

	// rockets have a 3 second refire (TrackSentryRockets notices every one that leaves)
	const int iRockets = pSentry->m_iAmmoRockets();
	if (!iRockets || dTime - m_dLastRocketFire < 2.85)
	{
		m_iRocketHold = 0;
		return 0;
	}

	constexpr float flRocketSpeed = 1100.f, flMaxDist = 3000.f;
	const Vec3 vRocketPos = pSentry->m_vecOrigin() + Vec3(0.f, 0.f, 50.f);
	const float flLatency = F::Backtrack.GetReal();

	Vec3 vFeet = tTarget.m_pEntity->m_vecOrigin();
	if (vRocketPos.DistTo(vFeet) > flMaxDist)
	{
		m_iRocketHold = 0;
		return 0;
	}
	if (tTarget.m_iTargetType == TargetEnum::Player)
	{	// walk them forward until the rocket would reach them
		MoveStorage tMoveStorage;
		F::MoveSim.Initialize(tTarget.m_pEntity, tMoveStorage);
		if (!tMoveStorage.m_bFailed)
		{
			for (int i = 1; i <= TIME_TO_TICKS(3.f); i++)
			{
				F::MoveSim.RunTick(tMoveStorage);
				vFeet = tMoveStorage.m_MoveData.m_vecAbsOrigin;
				if (TICKS_TO_TIME(i) >= flLatency + vRocketPos.DistTo(vFeet) / flRocketSpeed)
					break;
			}
		}
		F::MoveSim.Restore(tMoveStorage);
	}

	// grounded at arrival: aim at the floor under their feet. in the air: aim at the body
	CGameTrace trace = {};
	CTraceFilterWorldAndPropsOnly filter = {};
	const Vec3 vEyePos = pLocal->GetShootPos();
	Vec3 vAim = vFeet + tTarget.m_pEntity->GetOffset() / 2;
	bool bGrounded = false;
	SDK::Trace(vFeet + Vec3(0.f, 0.f, 8.f), vFeet - Vec3(0.f, 0.f, 32.f), MASK_SHOT, &filter, &trace);
	if (trace.fraction < 1.f && !trace.startsolid)
		vAim = trace.endpos + Vec3(0.f, 0.f, 1.f), bGrounded = true;

	// the sentry has to see that spot, and the rocket has to be able to get there
	SDK::Trace(vRocketPos, vAim, MASK_SHOT, &filter, &trace);
	Vec3 vDot;
	if (vRocketPos.DistTo(vAim) > flMaxDist || trace.endpos.DistTo(vAim) > 24.f
		|| !GetWranglerDot(pLocal, vRocketPos, vAim, bGrounded ? 24.f : 100.f, false, vDot))
	{
		m_iRocketHold = 0;
		return 0;
	}

	vAngle = Math::CalcAngle(vEyePos, vDot);
	return ++m_iRocketHold >= TIME_TO_TICKS(0.12f) ? 2 : 1; // give the turret a moment to turn before firing
}

void CAimbotHitscan::Run(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd)
{
	const int nWeaponID = pWeapon->GetWeaponID();

	// debug: the weapon data the game hands us, once per weapon. these all come out of the same
	// hardcoded struct layout, so a game update that shifts it shows up here as nonsense
	static int s_iLastWeapon = 0;
	if (const int iWeapon = pWeapon->entindex(); iWeapon != s_iLastWeapon
		&& Vars::Logging::Logs.Value & Vars::Logging::LogsEnum::Automation)
	{
		s_iLastWeapon = iWeapon;
		F::Output.Automation("Arma", std::format("rango {:.0f} dano {:.0f} balas {} cadencia {:.2f}s",
			pWeapon->GetRange(), pWeapon->GetDamage(), pWeapon->GetBulletsPerShot(), pWeapon->GetFireRate()));
	}

	// silent only turns on the shot tick, but the wrangled turret needs time to turn: keep sending the angle (locking)
	struct AimTypeRestore_t
	{
		int m_iValue = -1;
		~AimTypeRestore_t() { if (m_iValue != -1) Vars::Aimbot::General::AimType.Value = m_iValue; }
	} tRestore;
	if (nWeaponID == TF_WEAPON_LASER_POINTER && Vars::Aimbot::General::AimType.Value == Vars::Aimbot::General::AimTypeEnum::Silent)
	{
		tRestore.m_iValue = Vars::Aimbot::General::AimType.Value;
		Vars::Aimbot::General::AimType.Value = Vars::Aimbot::General::AimTypeEnum::Locking;
	}

	static int iStaticAimType = Vars::Aimbot::General::AimType.Value;
	const int iLastAimType = iStaticAimType;
	const int iRealAimType = Vars::Aimbot::General::AimType.Value;

	switch (nWeaponID)
	{
	case TF_WEAPON_SNIPERRIFLE_CLASSIC:
		if (G::Attacking && !iRealAimType && iLastAimType)
			Vars::Aimbot::General::AimType.Value = iLastAimType;
	}
	iStaticAimType = Vars::Aimbot::General::AimType.Value;

	if (F::AimbotGlobal.ShouldHoldAttack(pWeapon))
		pCmd->buttons |= IN_ATTACK;
	if (!Vars::Aimbot::General::AimType.Value
		|| !F::AimbotGlobal.ShouldAim() && (nWeaponID != TF_WEAPON_MINIGUN || pWeapon->As<CTFMinigun>()->m_iWeaponState() == AC_STATE_FIRING || pWeapon->As<CTFMinigun>()->m_iWeaponState() == AC_STATE_SPINNING))
		return;

	switch (nWeaponID)
	{
	case TF_WEAPON_MINIGUN:
		if (Vars::Aimbot::Hitscan::Modifiers.Value & Vars::Aimbot::Hitscan::ModifiersEnum::AutoRev)
			pCmd->buttons |= IN_ATTACK2;
		if (pWeapon->As<CTFMinigun>()->m_iWeaponState() != AC_STATE_FIRING && pWeapon->As<CTFMinigun>()->m_iWeaponState() != AC_STATE_SPINNING)
			return;
		break;
	}

	auto vTargets = F::AimbotGlobal.ManageTargets(GetTargets, pLocal, pWeapon);
	if (vTargets.empty())
		return;

	switch (nWeaponID)
	{
	case TF_WEAPON_SNIPERRIFLE:
	case TF_WEAPON_SNIPERRIFLE_DECAP:
	{
		bool bScoped = pLocal->InCond(TF_COND_ZOOMED);
		if (Vars::Aimbot::Hitscan::Modifiers.Value & Vars::Aimbot::Hitscan::ModifiersEnum::AutoScope && !bScoped)
		{
			pCmd->buttons |= IN_ATTACK2;
			return;
		}
		else if (Vars::Aimbot::Hitscan::Modifiers.Value & Vars::Aimbot::Hitscan::ModifiersEnum::ScopedOnly && !bScoped)
			return;
		else if (!bScoped && SDK::AttribHookValue(0, "sniper_only_fire_zoomed", pWeapon))
			return;
		break;
	}
	case TF_WEAPON_SNIPERRIFLE_CLASSIC:
		if (iRealAimType)
			pCmd->buttons |= IN_ATTACK;
	}

	if (nWeaponID == TF_WEAPON_LASER_POINTER)
	{	// within the same priority, the target the sentry can see in the most places goes first
		m_mWranglerPoints.clear();
		std::vector<std::pair<size_t, Target_t>> vScored = {};
		for (auto& tTarget : vTargets)
			vScored.emplace_back(GetWranglerPoints(pLocal, tTarget.m_pEntity).size(), tTarget);
		std::stable_sort(vScored.begin(), vScored.end(), [&](const auto& a, const auto& b) -> bool
		{
			if (F::AimbotGlobal.ComparePriority(a.second, b.second))
				return true;
			if (F::AimbotGlobal.ComparePriority(b.second, a.second))
				return false;
			return a.first > b.first;
		});
		for (size_t i = 0; i < vTargets.size(); i++)
			vTargets[i] = vScored[i].second;
	}

	if (!G::AimTarget.m_iEntIndex)
		G::AimTarget = { vTargets.front().m_pEntity->entindex(), I::GlobalVars->tickcount, 0 };

	for (auto& tTarget : vTargets)
	{
		if (nWeaponID == TF_WEAPON_MEDIGUN && pWeapon->As<CWeaponMedigun>()->m_hHealingTarget().Get() == tTarget.m_pEntity)
		{
			if (G::LastUserCmd->buttons & IN_ATTACK)
				pCmd->buttons |= IN_ATTACK;
			return;
		}

		const auto iResult = CanHit(tTarget, pLocal, pWeapon);
		if (!iResult) continue;
		if (iResult == 2)
		{
			G::AimTarget = { tTarget.m_pEntity->entindex(), I::GlobalVars->tickcount, 0 };
			Aim(pCmd, tTarget.m_vAngleTo);
			break;
		}

		if (ShouldFire(pLocal, pWeapon, pCmd, tTarget))
		{
			switch (nWeaponID)
			{
			case TF_WEAPON_MEDIGUN:
				if (!(G::LastUserCmd->buttons & IN_ATTACK))
					pCmd->buttons |= IN_ATTACK;
				break;
			case TF_WEAPON_SNIPERRIFLE_CLASSIC:
				if (pWeapon->As<CTFSniperRifle>()->m_flChargedDamage() && pLocal->m_hGroundEntity())
					pCmd->buttons &= ~IN_ATTACK;
				break;
			case TF_WEAPON_LASER_POINTER:
			{
				pCmd->buttons |= IN_ATTACK;
				Vec3 vRocketAngle;
				if (int iRocket = WranglerRocket(pLocal, tTarget, vRocketAngle))
				{
					tTarget.m_vAngleTo = vRocketAngle;
					if (iRocket == 2)
					{
						pCmd->buttons |= IN_ATTACK2;
						F::Output.Automation("Wrangler", std::format("cohete a {}", tTarget.m_pEntity->IsPlayer()
							? F::Output.PlayerName(tTarget.m_pEntity->entindex()) : std::string("una construccion")));
					}
				}
				break;
			}
			default:
				pCmd->buttons |= IN_ATTACK;
			}

			if (Vars::Aimbot::Hitscan::Modifiers.Value & Vars::Aimbot::Hitscan::ModifiersEnum::Tapfire && pWeapon->GetWeaponSpread() != 0.f && !pLocal->InCond(TF_COND_RUNE_PRECISION)
				&& m_vEyePos.DistToSqr(tTarget.m_vPos) > powf(Vars::Aimbot::Hitscan::TapfireDistance.Value, 2))
			{
				const float flTimeSinceLastShot = (pLocal->m_nTickBase() * TICK_INTERVAL) - pWeapon->m_flLastFireTime();
				if (flTimeSinceLastShot <= (pWeapon->GetBulletsPerShot() > 1 ? 0.25f : 1.25f))
					pCmd->buttons &= ~IN_ATTACK;
			}
		}

		G::Attacking = SDK::IsAttacking(pLocal, pWeapon, pCmd, true);
		if (G::Attacking == 1 && nWeaponID != TF_WEAPON_LASER_POINTER)
		{
			if (tTarget.m_pEntity->IsPlayer())
				F::Resolver.HitscanRan(pLocal, tTarget.m_pEntity->As<CTFPlayer>(), pWeapon, tTarget.m_nAimedHitbox);

			if (tTarget.m_bBacktrack)
				pCmd->tick_count = TIME_TO_TICKS(tTarget.m_pRecord->m_flSimTime) + TIME_TO_TICKS(F::Backtrack.GetFakeInterp());
		}
		DrawVisuals(pLocal, tTarget, nWeaponID);

		Aim(pCmd, tTarget.m_vAngleTo);
		if (G::SilentAngles)
		{
			switch (nWeaponID)
			{
			case TF_WEAPON_MEDIGUN:
			//case TF_WEAPON_LASER_POINTER: // we can psilent with the wrangler though probably with some hacks
				G::SilentAngles = false, G::PSilentAngles = true;
			}
		}
		break;
	}
}

static inline bool TriggerbotShouldFire(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd)
{
	const int nWeaponID = pWeapon->GetWeaponID();
	switch (nWeaponID)
	{
	case TF_WEAPON_MEDIGUN:
	case TF_WEAPON_LASER_POINTER:
	case TF_WEAPON_SNIPERRIFLE_CLASSIC: // fires on release, not supported
		return false;
	}

	const bool bSniper = nWeaponID == TF_WEAPON_SNIPERRIFLE || nWeaponID == TF_WEAPON_SNIPERRIFLE_DECAP;
	if (bSniper && !pLocal->InCond(TF_COND_ZOOMED))
		return false;

	// trace where the shot would actually go
	Vec3 vForward; Math::AngleVectors(pCmd->viewangles + pLocal->m_vecPunchAngle(), &vForward);
	const Vec3 vStart = pLocal->GetShootPos();
	const Vec3 vEnd = vStart + vForward * 8192.f;

	CGameTrace trace = {};
	CTraceFilterHitscan filter = {};
	filter.pSkip = pLocal;
	filter.iType = SKIP_CHECK; // bullets pass through teammates
	SDK::Trace(vStart, vEnd, MASK_SHOT, &filter, &trace);

	auto pEntity = trace.m_pEnt;
	if (!pEntity || pEntity->m_iTeamNum() == pLocal->m_iTeamNum()
		|| (!pEntity->IsPlayer() && !pEntity->IsBuilding())
		|| F::AimbotGlobal.ShouldIgnore(pEntity, pLocal, pWeapon))
		return false;

	if (pEntity->IsPlayer())
	{
		int iFlag;
		if (trace.hitbox == HITBOX_HEAD)
			iFlag = Vars::Aimbot::Triggerbot::HitboxesEnum::Head;
		else if (trace.hitbox <= HITBOX_SPINE3)
			iFlag = Vars::Aimbot::Triggerbot::HitboxesEnum::Body;
		else if (trace.hitbox <= HITBOX_RIGHT_HAND)
			iFlag = Vars::Aimbot::Triggerbot::HitboxesEnum::Arms;
		else
			iFlag = Vars::Aimbot::Triggerbot::HitboxesEnum::Legs;
		if (!(Vars::Aimbot::Triggerbot::Hitboxes.Value & iFlag))
			return false;
	}

	// sniper: only fire once the current charge is lethal (or fully charged)
	if (bSniper && Vars::Aimbot::Triggerbot::WaitForCharge.Value)
	{
		auto pSniperRifle = pWeapon->As<CTFSniperRifle>();
		const float flCharge = pSniperRifle->m_flChargedDamage();
		if (flCharge < 150.f)
		{
			if (pEntity->IsPlayer())
			{
				auto pPlayer = pEntity->As<CTFPlayer>();
				const bool bHeadshot = trace.hitbox == HITBOX_HEAD && (G::CanHeadshot || pLocal->IsCritBoosted());
				const int iDamage = ceilf(std::max(flCharge, 50.f) * (bHeadshot ? pSniperRifle->GetHeadshotMult(pPlayer) : pSniperRifle->GetBodyshotMult(pPlayer)));
				if (pPlayer->m_iHealth() > iDamage)
					return false;
			}
			else if (pEntity->As<CBaseObject>()->m_iHealth() > ceilf(std::max(flCharge, 50.f)))
				return false;
		}
	}

	return true;
}

void CAimbotHitscan::RunTriggerbot(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd)
{
	static double dOnTargetTime = -1.0;

	if (!Vars::Aimbot::Triggerbot::Enabled.Value || G::PrimaryWeaponType != EWeaponType::HITSCAN
		|| !TriggerbotShouldFire(pLocal, pWeapon, pCmd))
	{
		dOnTargetTime = -1.0;
		return;
	}

	const double dTime = SDK::PlatFloatTime();
	if (dOnTargetTime < 0.0)
		dOnTargetTime = dTime;
	if (dTime - dOnTargetTime < Vars::Aimbot::Triggerbot::Delay.Value / 1000.0)
		return;

	pCmd->buttons |= IN_ATTACK;
}
