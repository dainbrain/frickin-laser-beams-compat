// Frickin Laser Beams - WCS compat (WCS_Armaments; WCS helicopters and weapons).
//
// Lasers: every WCS handheld laser designator that is designating gets an IR beam from the device
// to the spot plus a sparkle. A helicopter sight that has designated a target (AH-64D, AH-6M:
// WCS turret tracking) shows an IR pointer from the sight to that point, for buddy sparkle.
// WCS already syncs all of that to every client; this only reads it.
// Sensors: a WCS vehicle sensor view or weapon sight in a night-vision mode shows IR beams; in a
// thermal mode, none; in a plain day mode the player's own NODs decide. Lowered WCS thermal
// goggles show none.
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
				IRB_LaserBeams.AddLaser(sight.GetOwner().GetOrigin(), point);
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
		if (!mode)
			mode = WCS_Armament_VisionSightsComponent.IRB_ActiveMode();
		if (mode)
		{
			if (mode.GetEffectType() == PostProcessEffectType.ThermalImaging)
				return IRB_EView.NO_IR;
			if (mode.IsImageIntensifier())
				return IRB_EView.SEES_IR;
			return IRB_EView.NONE; // day mode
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
