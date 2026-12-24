#pragma once
// Fitur tambahan v3: drift, neon, animasi & gaya jalan, freecam, kepadatan lalu lintas,
// hujan/angin, overlay HUD tambahan, crosshair, editor warna tema.
// Semua untuk pemain sendiri / dunia lokal.

namespace Plus {
	void Loop();				// tiap frame
	void Shutdown();			// kembalikan kamera, grip, dll saat unload
	void RegisterConfig();

	void DrawVehicle();			// Drift & Neon
	void DrawAnim();			// Animasi & gaya jalan
	void DrawWorld();			// Freecam, kepadatan, cuaca lanjutan
	void DrawHud();				// overlay tambahan + crosshair
	void DrawThemeEditor();		// editor warna tema

	extern bool DriftMode;
	extern bool Freecam;
}
