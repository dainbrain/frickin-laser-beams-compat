// Frickin Laser Beams - AC-130 (AC-130U Spooky). Needs the SOFLAM compat, which draws the
// gunship's laser from SOFLAM's shared laser list.
//
// Lasers: the beam leaves from the gunship's real laser aperture instead of the airframe centre, and
// looks like a real gunship sparkle: a glow at the aircraft, a beam that spreads on the way down and a
// pool on the ground. The pool is the gunship's own spotlight, widened to the beam and turned white.
// Sensors: gunner/pilot console TV mode shows IR beams (like the real all-light TV), WHOT/BHOT none.
// Beams keep their thin look at the sensor's position and zoom.
//
// Client-side visual only.

modded class IRB_SOFLAM_Emitter
{
	override bool FindOn(IEntity creator, out vector pos)
	{
		AC130_LaserBeamComponent gunship = AC130_LaserBeamComponent.Cast(creator.FindComponent(AC130_LaserBeamComponent));
		if (gunship)
		{
			pos = gunship.IRB_EmitterPos();
			m_fScale = AC130_LaserBeamComponent.IRB_SCALE;
			return true;
		}

		return super.FindOn(creator, pos);
	}
}

modded class AC130_LaserBeamComponent
{
	// spreads this many times wider than a PEQ-15 (0.5 mrad): 2 = 1 mrad, our guess at the MX-20's "ultra narrow"
	// setting (no public figure), 3 m on the ground from 1 km away. 13 = its wide setting by the look of NOD photos
	static const float IRB_SCALE = 2;
	static const float IRB_POOL_LV = 10;    // brightness of the light in the pool (+1 = twice as bright)
	static const float IRB_POOL_WIDE = 1.5; // times as wide as the beam looks there, soft edge included
	static const float IRB_POOL_FROM = 50;  // m, the light sits this close to its spot: from 250 m it lights up nothing

	override void EOnFrame(IEntity owner, float timeSlice)
	{
		super.EOnFrame(owner, timeSlice);
		if (!m_bBeamOn || !m_BeamLight)
			return;

		// the mod parks a pencil-thin light one radius short of the spot, where it has faded out: move it
		// close, as wide as the beam looks there
		vector mat[4];
		m_BeamLight.GetWorldTransform(mat);
		float radius = m_BeamLight.GetRadius();
		vector spot = mat[3] + mat[2] * radius;
		float back = Math.Min(IRB_POOL_FROM, radius * 0.5);
		m_BeamLight.SetRadius(back * 2);
		PlaceLight(spot - mat[2] * back, mat[2]);
		float width = IRB_LaserBeams.BeamWidthAt(GetEmitterWorldPosition(owner), spot, IRB_SCALE) * IRB_POOL_WIDE;
		m_BeamLight.SetConeAngle(Math.Max(0.1, 2 * Math.Atan2(width * 0.5, back) * Math.RAD2DEG));
		m_BeamLight.SetColor(Color.White, IRB_POOL_LV); // every frame: the light goes back to its own red when switched on
	}

	override protected void SpawnBeamLight(IEntity owner)
	{
		super.SpawnBeamLight(owner);
		if (!m_BeamLight)
			return;

		m_BeamLight.SetConeAngleAttenuation(0); // soft edge
		m_BeamLight.SetVolumeEffect(5, 0.01, 0.05); // a wide light would fill the fog: the beam mesh shows the beam
	}

	//! The gunship's light on the target shows to whoever sees our beams, its own crew's TV included, not only through NODs
	override protected bool LocalViewerCanSeeIR()
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return false;
		return !pc.RHS_IsNVOff(); // see IRB_LaserBeams' version: NODs or a sensor that sees IR, never thermal
	}

	//! The laser aperture on the airframe
	vector IRB_EmitterPos()
	{
		return GetEmitterWorldPosition(GetOwner());
	}
}

modded class AC130_GunnerCameraController // AC130_PilotCameraController inherits this
{
	protected static AC130_GunnerCameraController s_IRB_InUse; // weak: clears itself if the aircraft is deleted

	static AC130_GunnerCameraController IRB_InUse()
	{
		return s_IRB_InUse;
	}

	override protected void Activate()
	{
		super.Activate();
		if (m_bActive)
			s_IRB_InUse = this;
	}

	override protected void Deactivate()
	{
		super.Deactivate();
		if (s_IRB_InUse == this)
			s_IRB_InUse = null;
	}

	IRB_EView IRB_View()
	{
		if (!m_bActive)
			return IRB_EView.NONE;
		if (m_iVisionMode == VISION_TV)
			return IRB_EView.SEES_IR;
		return IRB_EView.NO_IR;
	}

	//! Console TV: the image comes from the sensor camera, not the screen camera
	bool IRB_Camera(out vector pos, out float fovDeg)
	{
		if (!m_bPhysical || !m_SensorCam)
			return false;

		pos = m_SensorCam.GetOrigin();
		fovDeg = m_SensorCam.GetVerticalFOV();
		return true;
	}
}

class IRB_AC130_Viewer : IRB_Viewer
{
	override IRB_EView GetView()
	{
		AC130_GunnerCameraController sensor = AC130_GunnerCameraController.IRB_InUse();
		if (!sensor)
			return IRB_EView.NONE;
		return sensor.IRB_View();
	}

	override bool GetCamera(out vector pos, out float fovDeg)
	{
		AC130_GunnerCameraController sensor = AC130_GunnerCameraController.IRB_InUse();
		return sensor && sensor.IRB_Camera(pos, fovDeg);
	}
}

modded class ArmaReforgerScripted
{
	protected static ref IRB_AC130_Viewer s_IRB_AC130Viewer;

	override bool OnGameStart()
	{
		bool started = super.OnGameStart();
		if (!s_IRB_AC130Viewer)
			s_IRB_AC130Viewer = new IRB_AC130_Viewer();
		IRB_LaserBeams.RegisterViewer(s_IRB_AC130Viewer);
		return started;
	}
}
