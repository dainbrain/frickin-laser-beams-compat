// Frickin Laser Beams - GRS NVGs compat.
//
// GRS goggles aren't base-game NIGHT_VISION gadgets, so the core can't see them being switched on.
// This counts them as night vision, with the same rule GRS uses for its own IR devices: goggles on,
// its picture-in-picture view, or Game Master night vision. GRS thermal goggles don't count
// (near-IR lasers don't show on thermal).
//
// Client-side visual only.

modded class IRB_LaserBeams
{
	override static bool OtherNVOn(IEntity character)
	{
		bool nv = GRS_NVGComponent.IsLocalNVGActive() || GRS_NVGComponent.IsLocalPiPNVGActive() || GRS_CameraFilterEditor.IsGMNightVisionActive();
		if (nv && !GRS_NVGComponent.IsLocalThermalActive())
			return true;

		return super.OtherNVOn(character);
	}
}
