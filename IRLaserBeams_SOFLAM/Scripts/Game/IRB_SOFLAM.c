// Frickin Laser Beams - SOFLAM (SOFLAM Integration Core + GTG Thermal Framework).
//
// Lasers: every designation in SOFLAM's shared laser list (SOFLAM, and vehicles that register there
// such as the AC-130) gets a Frickin Laser Beams IR beam from the device to the spot plus a sparkle.
// The list is already synced to every client by SOFLAM; this only reads it. SOFLAM's own spotlight
// stays: it lights the target, this adds the beam you can follow back to the device.
// Sensors: looking through a GTG device in NV mode shows IR beams; in thermal, none. NV on the
// tablet's small screen shows IR beams on that screen only.
//
// Client-side visual only.

//! Where a registered laser leaves from. Vehicle compat mods (AC-130 etc.) mod FindOn() for their exact aperture.
class IRB_SOFLAM_Emitter
{
	protected static ref IRB_SOFLAM_Emitter s_Instance;
	float m_fScale; // of the laser just found (see IRB_LaserBeams.AddLaser); FindOn() sets it for high-power lasers

	static IRB_SOFLAM_Emitter Get()
	{
		if (!s_Instance)
			s_Instance = new IRB_SOFLAM_Emitter();
		return s_Instance;
	}

	//! false: the device isn't streamed in on this client (far away), so only the spot can be drawn
	bool Find(RplId creatorId, out vector pos)
	{
		m_fScale = 1;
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
				IRB_LaserBeams.AddLaser(emitter, spot, emitters.m_fScale);
			else
				IRB_LaserBeams.AddSpot(spot);
		}
		m_aTargets.Clear(); // don't hold on to targets between calls
	}
}

//! GTG devices (SOFLAM sight, tablet): NV mode sees IR, thermal doesn't
class IRB_SOFLAM_Viewer : IRB_Viewer
{
	protected int m_iScreenCam = -1;

	override IRB_EView GetView()
	{
		m_iScreenCam = -1;
		if (GTG_SOFLAM_VisionModeComponent.IRB_IsThermalOnScreen())
			return IRB_EView.NO_IR;
		if (GTG_SOFLAM_NVState.IsTemporaryNVState()) // GTG's own flag: sight, or tablet fullscreen
			return IRB_EView.SEES_IR;

		m_iScreenCam = GTG_SOFLAM_VisionModeComponent.IRB_TabletNVCamera();
		if (m_iScreenCam >= 0)
			return IRB_EView.SCREEN_IR;
		return IRB_EView.NONE;
	}

	override int GetCameraIndex()
	{
		return m_iScreenCam;
	}
}

modded class GTG_SOFLAM_VisionModeComponent
{
	protected static ref array<GTG_SOFLAM_VisionModeComponent> s_aIRB_InMode = {}; // devices in NV or thermal; entries null themselves on delete

	//! Fills the player's view: their own sight, or the tablet in fullscreen (like GTG's own NV flag)
	protected bool IRB_FillsView()
	{
		return m_iTargetCam < 0 || m_bFeedFullscreen;
	}

	//! Device still in vision mode 'mode'; drops devices that left NV and thermal
	protected static bool IRB_IsIn(int i, GTG_SOFLAM_EVisionMode mode)
	{
		GTG_SOFLAM_VisionModeComponent device = s_aIRB_InMode[i];
		if (!device || device.m_eVisionMode == GTG_SOFLAM_EVisionMode.NORMAL)
		{
			s_aIRB_InMode.Remove(i);
			return false;
		}
		return device.m_eVisionMode == mode;
	}

	//! A GTG thermal view fills this client's screen. Asked each time, as fullscreen can change while it runs.
	static bool IRB_IsThermalOnScreen()
	{
		for (int i = s_aIRB_InMode.Count() - 1; i >= 0; i--)
		{
			if (IRB_IsIn(i, GTG_SOFLAM_EVisionMode.THERMAL) && s_aIRB_InMode[i].IRB_FillsView())
				return true;
		}
		return false;
	}

	//! Camera of a tablet showing NV on its small screen, or -1
	static int IRB_TabletNVCamera()
	{
		for (int i = s_aIRB_InMode.Count() - 1; i >= 0; i--)
		{
			if (IRB_IsIn(i, GTG_SOFLAM_EVisionMode.NIGHT_VISION) && !s_aIRB_InMode[i].IRB_FillsView())
				return s_aIRB_InMode[i].m_iTargetCam;
		}
		return -1;
	}

	protected void IRB_Track()
	{
		if (!s_aIRB_InMode.Contains(this))
			s_aIRB_InMode.Insert(this);
	}

	override protected void SetThermal(bool state)
	{
		super.SetThermal(state);
		if (state)
			IRB_Track();
	}

	override protected void SetNightVision(bool state)
	{
		super.SetNightVision(state);
		if (state)
			IRB_Track();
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
