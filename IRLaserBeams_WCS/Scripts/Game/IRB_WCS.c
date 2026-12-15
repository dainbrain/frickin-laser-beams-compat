// Frickin Laser Beams - WCS (WCS_Armaments; WCS helicopters and weapons).
//
// Lasers: every WCS handheld laser designator that is designating gets an IR beam from the device
// to the spot plus a sparkle. A helicopter sight that has designated a target (AH-64D, AH-6M:
// WCS turret tracking) shows an IR pointer from the sight to that point, for buddy sparkle.
// WCS already syncs all of that to every client; this only reads it.
// Sensors: a WCS vehicle sensor view (gun camera) shows IR beams in its day and night modes, as a real TV
// camera picks up these lasers too; a weapon sight in its night mode only, in day mode the player's own
// NODs decide. Thermal modes and lowered WCS thermal goggles show none.
//
// Client-side visual only.

class IRB_WCS_Lasers : IRB_LaserSource
{
	override void CollectLasers()
	{
		foreach (WCS_Armament_HandheldLaserDesignatorComponent designator : WCS_Armament_HandheldLaserDesignatorComponent.GetAllDesignators())
		{
			if (!designator || !designator.HasValidDesignation())
				continue;

			vector spot = designator.GetDesignatedLocation();
			if (spot != vector.Zero)
				IRB_LaserBeams.AddLaser(designator.GetOwner().GetOrigin(), spot);
		}

		// ponytail: the pointer is on while the sight tracks a designation; a separate on/off switch
		// would need new synced state
		foreach (WCS_Armament_TurretStabilizationComponent sight : WCS_Armament_TurretStabilizationComponent.IRB_All())
		{
			vector point;
			if (sight && sight.GetTrackingPoint(point) && point != vector.Zero)
				IRB_LaserBeams.AddLaser(sight.IRB_EmitterPos(), point);
		}
	}
}

modded class WCS_Armament_TurretStabilizationComponent
{
	protected static ref array<WCS_Armament_TurretStabilizationComponent> s_aIRB_All = {}; // entries null themselves on delete

	static array<WCS_Armament_TurretStabilizationComponent> IRB_All()
	{
		for (int i = s_aIRB_All.Count() - 1; i >= 0; i--)
		{
			if (!s_aIRB_All[i])
				s_aIRB_All.Remove(i);
		}
		return s_aIRB_All;
	}

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!System.IsConsoleApp())
			s_aIRB_All.Insert(this);
	}

	//! The sight's lens. The turret's own origin is the helicopter's: on the ground below it.
	vector IRB_EmitterPos()
	{
		IEntity owner = GetOwner();
		vector mat[4];

		// AH-64D: its sights component rides on the chin gun; the nose sight (TADS) is this bone, which other WCS turrets lack
		Animation anim = owner.GetAnimation();
		if (anim)
		{
			TNodeId nose = anim.GetBoneIndex("v_gun_02");
			if (nose >= 0 && anim.GetBoneMatrix(nose, mat))
			{
				vector world[4];
				owner.GetWorldTransform(world);
				return mat[3].Multiply4(world);
			}
		}

		// AH-6M pod and the rest
		TurretComponent turret = TurretComponent.Cast(owner.FindComponent(TurretComponent));
		if (turret && turret.GetSights() && turret.GetSights().GetSightsTransform(mat))
			return mat[3];

		return owner.GetOrigin();
	}
}

modded class WCS_Armament_VisionView
{
	//! Mode of the vehicle sensor view on this client's screen, or null
	static WCS_Armament_VisionMode IRB_ActiveMode()
	{
		if (!IsOpticViewActive())
			return null;
		return s_ActiveView.GetCurrentMode();
	}
}

modded class WCS_Armament_VisionSightsComponent
{
	//! Mode of the weapon sight (Javelin CLU etc.) in use on this client, or null
	static WCS_Armament_VisionMode IRB_ActiveMode()
	{
		if (!IsVisionSightActive())
			return null;
		return s_ActiveSights.GetCurrentVisionMode();
	}
}

modded class WCS_Armament_NightVisionGogglesComponent
{
	//! This client's WCS goggles are lowered and show thermal
	static bool IRB_IsLocalThermal()
	{
		if (!s_LocalGoggles || !s_LocalGoggles.m_bLowered || !s_LocalGoggles.m_Profile)
			return false;

		WCS_Armament_VisionMode mode = s_LocalGoggles.m_Profile.m_Mode;
		return mode && mode.GetEffectType() == PostProcessEffectType.ThermalImaging;
	}
}

class IRB_WCS_Viewer : IRB_Viewer
{
	override IRB_EView GetView()
	{
		// an optic in use hides the goggles (WCS_Armament_GogglesYield), so it decides first
		WCS_Armament_VisionMode mode = WCS_Armament_VisionView.IRB_ActiveMode();
		bool camera = mode != null;
		if (!camera)
			mode = WCS_Armament_VisionSightsComponent.IRB_ActiveMode();
		if (mode)
		{
			if (mode.GetEffectType() == PostProcessEffectType.ThermalImaging)
				return IRB_EView.NO_IR;
			if (camera || mode.IsImageIntensifier())
				return IRB_EView.SEES_IR;
			return IRB_EView.NONE; // day mode of a glass sight
		}

		if (WCS_Armament_NightVisionGogglesComponent.IRB_IsLocalThermal())
			return IRB_EView.NO_IR;
		return IRB_EView.NONE;
	}
}

modded class ArmaReforgerScripted
{
	protected static ref IRB_WCS_Lasers s_IRB_WcsLasers;
	protected static ref IRB_WCS_Viewer s_IRB_WcsViewer;

	override bool OnGameStart()
	{
		bool started = super.OnGameStart();
		if (!s_IRB_WcsLasers)
		{
			s_IRB_WcsLasers = new IRB_WCS_Lasers();
			s_IRB_WcsViewer = new IRB_WCS_Viewer();
		}
		IRB_LaserBeams.RegisterSource(s_IRB_WcsLasers);
		IRB_LaserBeams.RegisterViewer(s_IRB_WcsViewer);
		return started;
	}
}
