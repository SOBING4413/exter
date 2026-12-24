#pragma once
// Cari Fitur + Favorit: katalog fitur yang bisa dicari lewat kata kunci dan ditandai favorit (tersimpan di config).

namespace Quick {
	void RegisterConfig();		// daftarkan favorit ke Config (membangun katalog)
	int  FavCount();
	void DrawSearch();			// submenu "Cari Fitur"
	void DrawFavorites();		// submenu "Favorit"
	void DrawCatalog();			// submenu "Kelola Favorit" (semua fitur, toggle = favorit)
}
