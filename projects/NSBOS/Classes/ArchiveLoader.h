#ifndef __NSBOS_ARCHIVE_LOADER_H__
#define __NSBOS_ARCHIVE_LOADER_H__

#include <string>

// Android: membaca /storage/emulated/0/NSBOS/NSBOS.rar (berisi folder lua/ dan assets/)
// lalu mengekstraknya ke folder cache privat aplikasi. Hasilnya dipakai sebagai
// root pencarian file (lua, gambar, suara, font, ...).
//
// Catatan: isi NSBOS.rar harus berformat ZIP (cukup beri nama .rar).
// RAR asli (Rar!) tidak didukung karena butuh library unrar.
namespace ArchiveLoader
{
	// Return true jika arsip ada & berhasil disiapkan; outRoot = folder hasil ekstrak
	// (di dalamnya ada lua/ dan assets/). Return false -> pakai folder biasa.
	bool prepare(const std::string &archivePath, const std::string &cacheDir, std::string &outRoot);
}

#endif
