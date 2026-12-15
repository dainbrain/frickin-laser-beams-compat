// Frickin Laser Beams - RVX compat (RVX Rework by Awenzj; A-10 Thunderbolt II, AAWS pods).
//
// Lasers: every spot in RVX's laser list (aircraft pods, handheld designators) gets an IR beam
// from the emitter to the spot plus a sparkle. RVX already sends the list to every client; this
// only reads it. Emitters not streamed in on this client get the sparkle only.
// Sensors: a targeting pod in TV mode shows IR beams on its MFD picture only; WHOT/BHOT don't.
//
// Client-side visual only.

class IRB_RVX_Lasers : IRB_LaserSource
{
	override void CollectLasers()
	{
		RVX_LaserTargetManager manager = RVX_LaserTargetManager.getInstance();
		if (!manager || !manager.laserTargetMap)
			return;

		// RVX prunes stale spots only where its pruner runs; skip them here as its seekers do
		float now = RVX_LaserClock.NowS();
		map<RplId, ref LaserTargetData> targets = manager.laserTargetMap;
		for (int i = 0; i < targets.Count(); i++)
		{
			LaserTargetData target = targets.GetElement(i);
			if (!target || now - target.GetLastUpdate() > RVX_LaserTargetManager.ENTRY_TIMEOUT_S)
				continue;

			vector spot = target.GetPosition();
			if (spot == vector.Zero)
				continue;

			vector emitter;
			if (FindEmitter(targets.GetKey(i), emitter))
				IRB_LaserBeams.AddLaser(emitter, spot);
			else
				IRB_LaserBeams.AddSpot(spot);
		}
	}

	//! The list is keyed by the emitter's RplId: a pod or aircraft, or a character with a handheld designator
	protected static bool FindEmitter(RplId id, out vector pos)
	{
		if (!id.IsValid())
			return false;

		RplComponent rpl = RplComponent.Cast(Replication.FindItem(id));
		if (!rpl || !rpl.GetEntity())
			return false;

		ChimeraCharacter character = ChimeraCharacter.Cast(rpl.GetEntity());
		if (character)
			pos = character.EyePosition();
		else
			pos = rpl.GetEntity().GetOrigin(); // ponytail: pod/aircraft origin, the lens is only known on the crew's client
		return true;
	}
}

modded class RVX_PilotCamera
{
	protected static RVX_PilotCamera s_IRB_InUse; // weak: clears itself if the aircraft is deleted
	protected static typename s_IRB_AawsPod;
	protected static bool s_bIRB_AawsLooked;

	static RVX_PilotCamera IRB_InUse()
	{
		return s_IRB_InUse;
	}

	override void Initialize()
	{
		super.Initialize();
		if (isActive)
			s_IRB_InUse = this;
	}

	override void OnDestroyed()
	{
		super.OnDestroyed();
		if (s_IRB_InUse == this)
			s_IRB_InUse = null;
	}

	//! Pod running in TV (CCD) mode
	bool IRB_IsTV()
	{
		return isActive && GetVisionMode() == 0;
	}

	int IRB_CameraIndex()
	{
		return cameraIndex;
	}

	bool IRB_Camera(out vector pos, out float fovDeg)
	{
		if (!isActive || !camera)
			return false;

		pos = camera.GetOrigin();
		fovDeg = IRB_Fov();
		return true;
	}

	//! Current zoom. AAWS pods with real optics work it out themselves; asked by name, so the AAWS
	//! mod isn't required.
	protected float IRB_Fov()
	{
		if (!s_bIRB_AawsLooked)
		{
			s_IRB_AawsPod = "AWENZJ_AAWS_POD_TGPCameraComponent".ToType();
			s_bIRB_AawsLooked = true;
		}

		float fov;
		if (s_IRB_AawsPod && Type().IsInherited(s_IRB_AawsPod) && GetGame().GetScriptModule().Call(this, "AWENZJ_GetCurrentFovDeg", false, fov) && fov > 0)
			return fov;

		if (cameraZoomLevels && cameraZoomLevels.IsIndexValid(currentZoomLevel) && cameraZoomLevels[currentZoomLevel])
			return cameraZoomLevels[currentZoomLevel].cameraFOV;
		return -1;
	}
}

class IRB_RVX_Viewer : IRB_Viewer
{
	override IRB_EView GetView()
	{
		RVX_PilotCamera pod = RVX_PilotCamera.IRB_InUse();
		if (pod && pod.IRB_IsTV())
			return IRB_EView.SCREEN_IR;
		return IRB_EView.NONE; // off or thermal: the player's own NODs decide what is seen outside
	}

	override int GetCameraIndex()
	{
		RVX_PilotCamera pod = RVX_PilotCamera.IRB_InUse();
		if (!pod)
			return -1;
		return pod.IRB_CameraIndex();
	}

	override bool GetCamera(out vector pos, out float fovDeg)
	{
		RVX_PilotCamera pod = RVX_PilotCamera.IRB_InUse();
		return pod && pod.IRB_Camera(pos, fovDeg);
	}
}

modded class ArmaReforgerScripted
{
	protected static ref IRB_RVX_Lasers s_IRB_RvxLasers;
	protected static ref IRB_RVX_Viewer s_IRB_RvxViewer;

	override bool OnGameStart()
	{
		bool started = super.OnGameStart();
		if (!s_IRB_RvxLasers)
		{
			s_IRB_RvxLasers = new IRB_RVX_Lasers();
			s_IRB_RvxViewer = new IRB_RVX_Viewer();
		}
		IRB_LaserBeams.RegisterSource(s_IRB_RvxLasers);
		IRB_LaserBeams.RegisterViewer(s_IRB_RvxViewer);
		return started;
	}
}
