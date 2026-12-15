// Frickin Laser Beams - SOFLAM compat (SOFLAM Integration Core + GTG Thermal Framework).
//
// Lasers: every designation in SOFLAM's shared laser list (SOFLAM, and vehicles that register there
// such as the AC-130) gets a Frickin Laser Beams IR beam from the device to the spot plus a sparkle.
// The list is already synced to every client by SOFLAM; this only reads it. SOFLAM's own spotlight
// stays: it lights the target, this adds the beam you can follow back to the device.
// Sensors: looking through a GTG device in NV mode shows IR beams; in thermal, none.
//
// Client-side visual only.

//! Where a registered laser leaves from. Vehicle compat mods (AC-130 etc.) mod FindOn() for their exact aperture.
class IRB_SOFLAM_Emitter
{
	protected static ref IRB_SOFLAM_Emitter s_Instance;

	static IRB_SOFLAM_Emitter Get()
	{
		if (!s_Instance)
			s_Instance = new IRB_SOFLAM_Emitter();
		return s_Instance;
	}

	//! false: the device isn't streamed in on this client (far away), so only the spot can be drawn
	bool Find(RplId creatorId, out vector pos)
	{
		if (!creatorId.IsValid())
			return false;

		RplComponent rpl = RplComponent.Cast(Replication.FindItem(creatorId));
		if (!rpl || !rpl.GetEntity())
			return false;

		return FindOn(rpl.GetEntity(), pos);
	}

	//! Exact lens of a SOFLAM, else the device's own origin
	bool FindOn(IEntity creator, out vector pos)
	{
		GTG_SOFLAM_BeamComponent beam = GTG_SOFLAM_BeamComponent.Cast(creator.FindComponent(GTG_SOFLAM_BeamComponent));
		if (beam)
		{
			pos = beam.IRB_EmitterPos();
			return true;
		}

		pos = creator.GetOrigin();
		return true;
	}
}

class IRB_SOFLAM_Lasers : IRB_LaserSource
{
	protected ref array<GTG_SOFLAM_LaserTarget> m_aTargets = {};

	override void CollectLasers()
	{
		GTG_SOFLAM_LaserTargetManager manager = GTG_SOFLAM_LaserTargetManager.GetInstance();
		if (!manager || manager.GetAllTargets(m_aTargets) == 0)
			return;

		IRB_SOFLAM_Emitter emitters = IRB_SOFLAM_Emitter.Get();
		foreach (GTG_SOFLAM_LaserTarget target : m_aTargets)
		{
			if (!target)
				continue;

			vector spot = target.GetPosition();
			if (spot == vector.Zero)
				continue;

			vector emitter;
			if (emitters.Find(target.GetCreatorId(), emitter))
				IRB_LaserBeams.AddLaser(emitter, spot);
			else
				IRB_LaserBeams.AddSpot(spot);
		}
		m_aTargets.Clear(); // don't hold on to targets between calls
	}
}

//! GTG devices (SOFLAM sight, tablet fullscreen): NV mode sees IR, thermal doesn't
class IRB_SOFLAM_Viewer : IRB_Viewer
{
	override IRB_EView GetView()
	{
		if (GTG_SOFLAM_VisionModeComponent.IRB_IsThermalOnScreen())
			return IRB_EView.NO_IR;
		if (GTG_SOFLAM_NVState.IsTemporaryNVState())
			return IRB_EView.SEES_IR;
		return IRB_EView.NONE;
	}
}

modded class GTG_SOFLAM_VisionModeComponent
{
	protected static ref array<GTG_SOFLAM_VisionModeComponent> s_aIRB_Thermal = {}; // devices in thermal; entries null themselves on delete

	//! A GTG thermal view fills this client's screen: the player's own view, or the tablet in
	//! fullscreen (like GTG's own NV flag). Asked each time, as fullscreen can change while thermal runs.
	static bool IRB_IsThermalOnScreen()
	{
		for (int i = s_aIRB_Thermal.Count() - 1; i >= 0; i--)
		{
			GTG_SOFLAM_VisionModeComponent device = s_aIRB_Thermal[i];
			if (!device || device.m_eVisionMode != GTG_SOFLAM_EVisionMode.THERMAL)
			{
				s_aIRB_Thermal.Remove(i);
				continue;
			}

			if (device.m_iTargetCam < 0 || device.m_bFeedFullscreen)
				return true;
		}
		return false;
	}

	override protected void SetThermal(bool state)
	{
		super.SetThermal(state);
		if (state && !s_aIRB_Thermal.Contains(this))
			s_aIRB_Thermal.Insert(this);
	}
}

modded class GTG_SOFLAM_BeamComponent
{
	//! The calibrated laser lens of this device
	vector IRB_EmitterPos()
	{
		return GTG_ComputeEmitterPos(GetOwner());
	}
}

modded class ArmaReforgerScripted
{
	protected static ref IRB_SOFLAM_Lasers s_IRB_SoflamLasers;
	protected static ref IRB_SOFLAM_Viewer s_IRB_SoflamViewer;

	override bool OnGameStart()
	{
		bool started = super.OnGameStart();
		if (!s_IRB_SoflamLasers)
		{
			s_IRB_SoflamLasers = new IRB_SOFLAM_Lasers();
			s_IRB_SoflamViewer = new IRB_SOFLAM_Viewer();
		}
		IRB_LaserBeams.RegisterSource(s_IRB_SoflamLasers);
		IRB_LaserBeams.RegisterViewer(s_IRB_SoflamViewer);
		return started;
	}
}
