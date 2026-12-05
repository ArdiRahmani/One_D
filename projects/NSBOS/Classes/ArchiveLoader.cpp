#include "ArchiveLoader.h"
#include "cocos2d.h"
#include "support/zip_support/unzip.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <vector>

using namespace std;
using namespace cocos2d;

namespace
{
	bool makeDirs(const string &path)
	{
		string cur;
		for (size_t i = 0; i < path.size(); ++i)
		{
			cur.push_back(path[i]);
			if (path[i] == '/' && cur.size() > 1)
				mkdir(cur.c_str(), 0777);
		}
		mkdir(path.c_str(), 0777);
		struct stat st;
		return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
	}

	// hapus isi folder secara rekursif (dipakai saat arsip berubah)
	void removeTree(const string &path);

	bool statOf(const string &path, struct stat &st) { return stat(path.c_str(), &st) == 0; }

	string makeStamp(const struct stat &st)
	{
		char buf[96];
		snprintf(buf, sizeof(buf), "v2:%lld:%lld", (long long)st.st_size, (long long)st.st_mtime);
		return buf;
	}

	bool readFileStr(const string &path, string &out)
	{
		FILE *fp = fopen(path.c_str(), "rb");
		if (!fp) return false;
		char buf[128];
		size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
		buf[n] = 0;
		fclose(fp);
		out = buf;
		return true;
	}

	bool unsafeName(const string &n)
	{
		if (n.empty() || n[0] == '/') return true;
		if (n.find("..") != string::npos) return true;
		if (n.find('\\') != string::npos) return true;
		return false;
	}
}

#include <dirent.h>
namespace
{
	void removeTree(const string &path)
	{
		DIR *d = opendir(path.c_str());
		if (!d) { remove(path.c_str()); return; }
		struct dirent *e;
		while ((e = readdir(d)) != NULL)
		{
			string n = e->d_name;
			if (n == "." || n == "..") continue;
			string full = path + "/" + n;
			struct stat st;
			if (lstat(full.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
				removeTree(full);
			else
				remove(full.c_str());
		}
		closedir(d);
		remove(path.c_str());
	}
}

namespace ArchiveLoader
{
	bool prepare(const string &archivePath, const string &cacheDir, string &outRoot)
	{
		struct stat ast;
		if (!statOf(archivePath, ast))
		{
			CCLOG("------ ArchiveLoader: %s tidak ditemukan, pakai folder biasa", archivePath.c_str());
			return false;
		}

		// cek signature
		{
			FILE *fp = fopen(archivePath.c_str(), "rb");
			if (!fp)
			{
				CCLOG("------ ArchiveLoader: tidak bisa membuka %s (izin storage?)", archivePath.c_str());
				return false;
			}
			unsigned char sig[4] = {0, 0, 0, 0};
			fread(sig, 1, 4, fp);
			fclose(fp);
			if (sig[0] == 'R' && sig[1] == 'a' && sig[2] == 'r' && sig[3] == '!')
			{
				CCLOG("------ ERROR: %s adalah RAR asli. Buat ulang sebagai ZIP (boleh tetap bernama .rar).", archivePath.c_str());
				return false;
			}
		}

		string root = cacheDir;
		if (!root.empty() && root[root.size() - 1] == '/')
			root.erase(root.size() - 1);
		const string stampFile = root + "/.stamp";
		const string stamp = makeStamp(ast);

		string old;
		if (readFileStr(stampFile, old) && old == stamp)
		{
			outRoot = root;
			CCLOG("------ ArchiveLoader: cache masih valid -> %s", root.c_str());
			return true;
		}

		// arsip baru/berubah: ekstrak ulang dari nol
		removeTree(root);
		if (!makeDirs(root))
		{
			CCLOG("------ ArchiveLoader: gagal membuat %s", root.c_str());
			return false;
		}

		unzFile zf = unzOpen(archivePath.c_str());
		if (!zf)
		{
			CCLOG("------ ArchiveLoader: %s bukan ZIP yang valid", archivePath.c_str());
			return false;
		}

		// Pass 1: cari "lua/main.lua" untuk menentukan awalan folder di dalam arsip
		// (mis. "NSBOS/", "external/", atau kosong). Backslash Windows dinormalisasi.
		string prefix;
		bool foundMain = false;
		{
			int e = unzGoToFirstFile(zf);
			while (e == UNZ_OK)
			{
				char nm[512];
				unz_file_info inf;
				if (unzGetCurrentFileInfo(zf, &inf, nm, sizeof(nm) - 1, NULL, 0, NULL, 0) != UNZ_OK)
					break;
				string n = nm;
				for (size_t i = 0; i < n.size(); ++i)
					if (n[i] == '\\') n[i] = '/';
				const string key = "lua/main.lua";
				if (n.size() >= key.size() && n.compare(n.size() - key.size(), key.size(), key) == 0)
				{
					string pre = n.substr(0, n.size() - key.size());
					if (!foundMain || pre.size() < prefix.size())
					{
						prefix = pre;
						foundMain = true;
					}
				}
				e = unzGoToNextFile(zf);
			}
		}
		if (!foundMain)
			CCLOG("------ ERROR: lua/main.lua tidak ada di dalam %s", archivePath.c_str());
		else
			CCLOG("------ ArchiveLoader: awalan folder arsip = '%s'", prefix.c_str());

		int count = 0;
		bool ok = true;
		vector<char> buf(64 * 1024);
		int err = unzGoToFirstFile(zf);
		while (err == UNZ_OK)
		{
			char name[512];
			unz_file_info info;
			if (unzGetCurrentFileInfo(zf, &info, name, sizeof(name) - 1, NULL, 0, NULL, 0) != UNZ_OK)
			{
				ok = false;
				break;
			}
			string n = name;
			for (size_t i = 0; i < n.size(); ++i)
				if (n[i] == '\\') n[i] = '/';
			if (!prefix.empty())
			{
				if (n.compare(0, prefix.size(), prefix) == 0)
					n = n.substr(prefix.size());
				else
					n.clear(); // di luar folder game: lewati
			}

			if (!n.empty() && !unsafeName(n))
			{
				string out = root + "/" + n;
				if (n[n.size() - 1] == '/')
				{
					makeDirs(out);
				}
				else
				{
					size_t slash = out.rfind('/');
					if (slash != string::npos)
						makeDirs(out.substr(0, slash));

					if (unzOpenCurrentFile(zf) == UNZ_OK)
					{
						FILE *fp = fopen(out.c_str(), "wb");
						if (!fp)
						{
							CCLOG("------ ArchiveLoader: gagal menulis %s", out.c_str());
							ok = false;
						}
						else
						{
							int r;
							while ((r = unzReadCurrentFile(zf, &buf[0], (unsigned)buf.size())) > 0)
								fwrite(&buf[0], 1, r, fp);
							if (r < 0) ok = false;
							fclose(fp);
							++count;
						}
						unzCloseCurrentFile(zf);
					}
					else
						ok = false;
				}
			}
			if (!ok) break;
			err = unzGoToNextFile(zf);
		}
		unzClose(zf);

		if (!ok)
		{
			CCLOG("------ ArchiveLoader: ekstrak gagal, cache dibuang");
			removeTree(root);
			return false;
		}

		if (!foundMain)
		{
			removeTree(root);
			return false;
		}
		FILE *sp = fopen(stampFile.c_str(), "wb");
		if (sp)
		{
			fwrite(stamp.c_str(), 1, stamp.size(), sp);
			fclose(sp);
		}
		CCLOG("------ ArchiveLoader: %d file diekstrak -> %s", count, root.c_str());
		outRoot = root;
		return true;
	}
}
