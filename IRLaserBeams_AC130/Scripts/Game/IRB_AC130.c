// Frickin Laser Beams - AC-130 compat (AC-130U Spooky). Needs the SOFLAM compat, which draws the
// gunship's laser from SOFLAM's shared laser list.
//
// Lasers: the beam leaves from the gunship's real laser aperture instead of the airframe centre.
// The gunship's own spotlight stays: it lights the target.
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
			return true;
		}

		return super.FindOn(creator, pos);
	}
}

modded class AC130_LaserBeamComponent
{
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
