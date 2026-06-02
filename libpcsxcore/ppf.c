/*  PPF Patch Support for PCSX-Reloaded
 *  Copyright (c) 2009, Wei Mingzhi <whistler_wmz@users.sf.net>.
 *
 *  Based on P.E.Op.S CDR Plugin by Pete Bernert.
 *  Copyright (c) 2002, Pete Bernert.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02111-1307 USA
 */

#include <stdio.h>
#include <ctype.h>
#include "psxcommon.h"
#include "ppf.h"
#include "misc.h"
#include "cdrom.h"
#include "cdrom-async.h"
#include "../../libcrypt-patcher/patches.h"

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#endif

typedef struct tagPPF_DATA {
	s32					addr;
	s32					pos;
	s32					anz;
	struct tagPPF_DATA	*pNext;
} PPF_DATA;

typedef struct tagPPF_CACHE {
	s32					addr;
	struct tagPPF_DATA	*pNext;
} PPF_CACHE;

static PPF_CACHE		*ppfCache = NULL;
static PPF_DATA			*ppfHead = NULL, *ppfLast = NULL;
static int				iPPFNum = 0;

struct builtin_ppf_patch {
	const char *cdrom_id;
	const unsigned char *patch_data;
	size_t patch_len;
	const char *patch_name;
};

static const struct builtin_ppf_patch builtin_direct_patches[] = {
#include "libcrypt_builtin_map.inc"
};

static int read_cdrom_byte(u32 difference_offset, u8 *value)
{
	u8 msf[3];
	const u8 *buf;

	lba2msf((difference_offset / CD_FRAMESIZE_RAW) + 150, &msf[0], &msf[1], &msf[2]);
	if (cdra_readTrack(msf))
		return -1;
	buf = cdra_getBuffer();
	if (buf == NULL)
		return -1;

	*value = buf[difference_offset % CD_FRAMESIZE_RAW];
	return 0;
}

static int id_rev_cdrom(u32 difference_offset, u8 old_byte, u8 new_byte)
{
	u8 value;

	if (read_cdrom_byte(difference_offset, &value) != 0)
		return 2;
	if (value == old_byte)
		return 0;
	if (value == new_byte)
		return 1;

	return 2;
}

#define SET_BUILTIN_PATCH(sym, name) do { \
	*patch_data = sym; \
	*patch_len = sizeof(sym); \
	*patch_name = name; \
	return 1; \
} while (0)

static int select_builtin_ppf(const char *cdrom_id, const unsigned char **patch_data,
	size_t *patch_len, const char **patch_name)
{
	size_t i;
	int is_rev;

	if (strcmp(cdrom_id, "SCES01979") == 0) {
		is_rev = id_rev_cdrom(0x00009368, 0xa4, 0xe6);
		if (is_rev == 0)
			SET_BUILTIN_PATCH(SCES_019_79_PPF, "SCES_019.79");
		if (is_rev == 1)
			SET_BUILTIN_PATCH(SCES_019_79_BETA_9_9_1999_PPF, "SCES_019.79_BETA_9_9_1999");
	}

	if (strcmp(cdrom_id, "SCES02431") == 0) {
		is_rev = id_rev_cdrom(0x0000776c, 0x00, 0x3f);
		if (is_rev == 0)
			SET_BUILTIN_PATCH(SCES_024_31_PPF, "SCES_024.31");
		if (is_rev == 1)
			SET_BUILTIN_PATCH(SCES_024_31_BETA_11_11_1999_PPF, "SCES_024.31_BETA_11_11_1999");
	}

	if (strcmp(cdrom_id, "SCES02835") == 0) {
		is_rev = id_rev_cdrom(0x000093c7, 0x09, 0x0a);
		if (is_rev == 0)
			SET_BUILTIN_PATCH(SCES_028_35_REV_0_PPF, "SCES_028.35_REV_0");
		if (is_rev == 1)
			SET_BUILTIN_PATCH(SCES_028_35_REV_1_PPF, "SCES_028.35_REV_1");
	}

	if (strcmp(cdrom_id, "SLES02396") == 0) {
		is_rev = id_rev_cdrom(0x00029f28, 0x53, 0xcc);
		if (is_rev == 0)
			SET_BUILTIN_PATCH(SLES_023_96_PPF, "SLES_023.96");
		if (is_rev == 1)
			SET_BUILTIN_PATCH(SLES_023_96_ALT_PPF, "SLES_023.96_ALT");
	}

	/* Keep compatibility with the lcp.c serial typo branch */
	if (strcmp(cdrom_id, "SLES01953") == 0)
		SET_BUILTIN_PATCH(SLES_019_43_PPF, "SLES_019.53");

	if (strcmp(cdrom_id, "SLES02402") == 0) {
		is_rev = id_rev_cdrom(0x00009368, 0xee, 0xf1);
		if (is_rev == 1)
			SET_BUILTIN_PATCH(SLES_024_02_PPF, "SLES_024.02");
		if (is_rev == 0) {
			SysPrintf("Built-in LibCrypt patch: %s revision does not require a patch.\n", cdrom_id);
			return -1;
		}
	}

	if (strcmp(cdrom_id, "SLES02975") == 0) {
		is_rev = id_rev_cdrom(0x21764478, 0x81, 0xa3);
		if (is_rev == 0)
			SET_BUILTIN_PATCH(SLES_029_75_PPF, "SLES_029.75");
		if (is_rev == 1)
			SET_BUILTIN_PATCH(SLES_029_75_BETA_2_26_2001_PPF, "SLES_029.75_BETA_2_26_2001");
	}

	if (strcmp(cdrom_id, "SLES01879") == 0) {
		is_rev = id_rev_cdrom(0x00009368, 0x17, 0x16);
		if (is_rev == 0)
			SET_BUILTIN_PATCH(SLES_X18_79_PPF, "SLES_X18.79");
		if (is_rev == 1) {
			SysPrintf("Built-in LibCrypt patch: %s revision does not require a patch.\n", cdrom_id);
			return -1;
		}
	}

	if (strcmp(cdrom_id, "SLES11879") == 0) {
		is_rev = id_rev_cdrom(0x00009368, 0xf8, 0xf7);
		if (is_rev == 0)
			SET_BUILTIN_PATCH(SLES_X18_79_PPF, "SLES_X18.79");
		if (is_rev == 1) {
			SysPrintf("Built-in LibCrypt patch: %s revision does not require a patch.\n", cdrom_id);
			return -1;
		}
	}

	if (strcmp(cdrom_id, "SLES01880") == 0 || strcmp(cdrom_id, "SLES11880") == 0)
		SET_BUILTIN_PATCH(SLES_X18_80_PPF, "SLES_X18.80");
	if (strcmp(cdrom_id, "SLES02082") == 0 || strcmp(cdrom_id, "SLES12082") == 0 ||
	    strcmp(cdrom_id, "SLES22082") == 0 || strcmp(cdrom_id, "SLES32082") == 0)
		SET_BUILTIN_PATCH(SLES_X20_82_PPF, "SLES_X20.82");
	if (strcmp(cdrom_id, "SLES02083") == 0 || strcmp(cdrom_id, "SLES12083") == 0 ||
	    strcmp(cdrom_id, "SLES22083") == 0 || strcmp(cdrom_id, "SLES32083") == 0)
		SET_BUILTIN_PATCH(SLES_X20_83_PPF, "SLES_X20.83");
	if (strcmp(cdrom_id, "SLES02558") == 0 || strcmp(cdrom_id, "SLES12558") == 0)
		SET_BUILTIN_PATCH(SLES_X25_58_PPF, "SLES_X25.58");
	if (strcmp(cdrom_id, "SLES02559") == 0 || strcmp(cdrom_id, "SLES12559") == 0)
		SET_BUILTIN_PATCH(SLES_X25_59_PPF, "SLES_X25.59");
	if (strcmp(cdrom_id, "SLES02560") == 0 || strcmp(cdrom_id, "SLES12560") == 0)
		SET_BUILTIN_PATCH(SLES_X25_60_PPF, "SLES_X25.60");
	if (strcmp(cdrom_id, "SLES02561") == 0 || strcmp(cdrom_id, "SLES12561") == 0)
		SET_BUILTIN_PATCH(SLES_X25_61_PPF, "SLES_X25.61");
	if (strcmp(cdrom_id, "SLES02562") == 0 || strcmp(cdrom_id, "SLES12562") == 0)
		SET_BUILTIN_PATCH(SLES_X25_62_PPF, "SLES_X25.62");

	if (strncmp(cdrom_id, "SLES19790", 9) == 0)
		SET_BUILTIN_PATCH(SLES1979_02_PROTOTYPE_PPF, "SLES1979.02_PROTOTYPE");

	for (i = 0; i < ARRAY_SIZE(builtin_direct_patches); i++) {
		if (strcmp(cdrom_id, builtin_direct_patches[i].cdrom_id) != 0)
			continue;
		*patch_data = builtin_direct_patches[i].patch_data;
		*patch_len = builtin_direct_patches[i].patch_len;
		*patch_name = builtin_direct_patches[i].patch_name;
		return 1;
	}

	return 0;
}

static FILE *open_builtin_ppf(const char *cdrom_id, const char **patch_name)
{
	const unsigned char *patch_data = NULL;
	size_t patch_len = 0;
	FILE *f;
	int ret;

	ret = select_builtin_ppf(cdrom_id, &patch_data, &patch_len, patch_name);
	if (ret <= 0)
		return NULL;

	f = tmpfile();
	if (f == NULL)
		return NULL;

	if (fwrite(patch_data, 1, patch_len, f) != patch_len) {
		fclose(f);
		return NULL;
	}

	if (fseek(f, 0, SEEK_SET) != 0) {
		fclose(f);
		return NULL;
	}

	return f;
}

// using a linked data list, and address array
static void FillPPFCache() {
	PPF_DATA		*p;
	PPF_CACHE		*pc;
	s32				lastaddr;

	p = ppfHead;
	lastaddr = -1;
	iPPFNum = 0;

	while (p != NULL) {
		if (p->addr != lastaddr) iPPFNum++;
		lastaddr = p->addr;
		p = p->pNext;
	}

	if (iPPFNum <= 0) return;

	pc = ppfCache = (PPF_CACHE *)malloc(iPPFNum * sizeof(PPF_CACHE));
	if (pc == NULL) return;

	iPPFNum--;
	p = ppfHead;
	lastaddr = -1;

	while (p != NULL) {
		if (p->addr != lastaddr) {
			pc->addr = p->addr;
			pc->pNext = p;
			pc++;
		}
		lastaddr = p->addr;
		p = p->pNext;
	}
}

void FreePPFCache() {
	PPF_DATA *p = ppfHead;
	void *pn;

	while (p != NULL) {
		pn = p->pNext;
		free(p);
		p = (PPF_DATA *)pn;
	}
	ppfHead = NULL;
	ppfLast = NULL;

	if (ppfCache != NULL) free(ppfCache);
	ppfCache = NULL;
}

int IsPPFPatchLoaded(void)
{
	return ppfCache != NULL;
}

void CheckPPFCache(unsigned char *pB, unsigned char m, unsigned char s, unsigned char f) {
	PPF_CACHE *pcstart, *pcend, *pcpos;
	int addr = MSF2SECT(m, s, f), pos, anz, start;

	if (ppfCache == NULL) return;

	pcstart = ppfCache;
	if (addr < pcstart->addr) return;
	pcend = ppfCache + iPPFNum;
	if (addr > pcend->addr) return;

	while (1) {
		if (addr == pcend->addr) { pcpos = pcend; break; }

		pcpos = pcstart + (pcend - pcstart) / 2;
		if (pcpos == pcstart) break;
		if (addr < pcpos->addr) {
			pcend = pcpos;
			continue;
		}
		if (addr > pcpos->addr) {
			pcstart = pcpos;
			continue;
		}
		break;
	}

	if (addr == pcpos->addr) {
		PPF_DATA *p = pcpos->pNext;
		while (p != NULL && p->addr == addr) {
			pos = p->pos - (CD_FRAMESIZE_RAW - DATA_SIZE);
			anz = p->anz;
			if (pos < 0) { start = -pos; pos = 0; anz -= start; }
			else start = 0;
			memcpy(pB + pos, (unsigned char *)(p + 1) + start, anz);
			p = p->pNext;
		}
	}
}

static void AddToPPF(s32 ladr, s32 pos, s32 anz, unsigned char *ppfmem) {
	if (ppfHead == NULL) {
		ppfHead = (PPF_DATA *)malloc(sizeof(PPF_DATA) + anz);
		if (ppfHead == NULL) return;
		ppfHead->addr = ladr;
		ppfHead->pNext = NULL;
		ppfHead->pos = pos;
		ppfHead->anz = anz;
		memcpy(ppfHead + 1, ppfmem, anz);
		iPPFNum = 1;
		ppfLast = ppfHead;
	} else {
		PPF_DATA *p = ppfHead;
		PPF_DATA *plast = NULL;
		PPF_DATA *padd;

		if (ladr > ppfLast->addr || (ladr == ppfLast->addr && pos > ppfLast->pos)) {
			p = NULL;
			plast = ppfLast;
		} else {
			while (p != NULL) {
				if (ladr < p->addr) break;
				if (ladr == p->addr) {
					while (p && ladr == p->addr && pos > p->pos) {
						plast = p;
						p = p->pNext;
					}
					break;
				}
				plast = p;
				p = p->pNext;
			}
		}

		padd = (PPF_DATA *)malloc(sizeof(PPF_DATA) + anz);
		if (padd == NULL) return;
		padd->addr = ladr;
		padd->pNext = p;
		padd->pos = pos;
		padd->anz = anz;
		memcpy(padd + 1, ppfmem, anz);
		iPPFNum++;
		if (plast == NULL) ppfHead = padd;
		else plast->pNext = padd;

		if (padd->pNext == NULL) ppfLast = padd;
	}
}

void BuildPPFCache(const char *fname) {
	FILE			*ppffile;
	const char		*loaded_patch_name = fname;
	char			buffer[12];
	char			method, undo = 0, blockcheck = 0;
	int				dizlen, dizyn;
	unsigned char	ppfmem[512];
	char			szPPF[MAXPATHLEN * 2];
	int				count, seekpos, pos;
	int				builtin_patch = 0;
	u32				anz; // use 32-bit to avoid stupid overflows
	s32				ladr, off, anx;

	FreePPFCache();

	if (CdromId[0] == '\0') return;

	if (!fname) {
		// Generate filename in the format of SLUS_123.45
		buffer[0] = toupper(CdromId[0]);
		buffer[1] = toupper(CdromId[1]);
		buffer[2] = toupper(CdromId[2]);
		buffer[3] = toupper(CdromId[3]);
		buffer[4] = '_';
		buffer[5] = CdromId[4];
		buffer[6] = CdromId[5];
		buffer[7] = CdromId[6];
		buffer[8] = '.';
		buffer[9] = CdromId[7];
		buffer[10] = CdromId[8];
		buffer[11] = '\0';

		sprintf(szPPF, "%s%s", Config.PatchesDir, buffer);
		fname = szPPF;
	}
	loaded_patch_name = fname;

	ppffile = fopen(fname, "rb");
	if (ppffile == NULL) {
		ppffile = open_builtin_ppf(CdromId, &loaded_patch_name);
		if (ppffile == NULL)
			return;
		builtin_patch = 1;
	}

	memset(buffer, 0, 5);
	if (fread(buffer, 1, 3, ppffile) != 3)
		goto fail_io;

	if (strcmp(buffer, "PPF") != 0) {
		SysPrintf(_("Invalid PPF patch: %s.\n"), loaded_patch_name);
		fclose(ppffile);
		return;
	}

	fseek(ppffile, 5, SEEK_SET);
	method = fgetc(ppffile);

	switch (method) {
		case 0: // ppf1
			fseek(ppffile, 0, SEEK_END);
			count = ftell(ppffile);
			count -= 56;
			seekpos = 56;
			break;

		case 1: // ppf2
			fseek(ppffile, -8, SEEK_END);

			memset(buffer, 0, 5);
			if (fread(buffer, 1, 4, ppffile) != 4)
				goto fail_io;

			if (strcmp(".DIZ", buffer) != 0) {
				dizyn = 0;
			} else {
				if (fread(&dizlen, 1, 4, ppffile) != 4)
					goto fail_io;
				dizlen = SWAP32(dizlen);
				dizyn = 1;
			}

			fseek(ppffile, 0, SEEK_END);
			count = ftell(ppffile);

			if (dizyn == 0) {
				count -= 1084;
				seekpos = 1084;
			} else {
				count -= 1084;
				count -= 38;
				count -= dizlen;
				seekpos = 1084;
			}
			break;

		case 2: // ppf3
			fseek(ppffile, 57, SEEK_SET);
			blockcheck = fgetc(ppffile);
			undo = fgetc(ppffile);

			fseek(ppffile, -6, SEEK_END);
			memset(buffer, 0, 5);
			if (fread(buffer, 1, 4, ppffile) != 4)
				goto fail_io;
			dizlen = 0;

			if (strcmp(".DIZ", buffer) == 0) {
				fseek(ppffile, -2, SEEK_END);
				// TODO: Endian/size unsafe?
				if (fread(&dizlen, 1, 2, ppffile) != 2)
					goto fail_io;
				dizlen = SWAP32(dizlen);
				dizlen += 36;
			}

			fseek(ppffile, 0, SEEK_END);
			count = ftell(ppffile);
			count -= dizlen;

			if (blockcheck) {
				seekpos = 1084;
				count -= 1084;
			} else {
				seekpos = 60;
				count -= 60;
			}
			break;

		default:
			fclose(ppffile);
			SysPrintf(_("Unsupported PPF version (%d).\n"), method + 1);
			return;
	}

	// now do the data reading
	do {                                                
		fseek(ppffile, seekpos, SEEK_SET);
		if (fread(&pos, 1, sizeof(pos), ppffile) != sizeof(pos))
			goto fail_io;
		pos = SWAP32(pos);

		if (method == 2) {
			// skip 4 bytes on ppf3 (no int64 support here)
			if (fread(buffer, 1, 4, ppffile) != 4)
				goto fail_io;
		}

		anz = fgetc(ppffile);
		if (fread(ppfmem, 1, anz, ppffile) != anz)
			goto fail_io;

		ladr = pos / CD_FRAMESIZE_RAW;
		off = pos % CD_FRAMESIZE_RAW;

		if (off + anz > CD_FRAMESIZE_RAW) {
			anx = off + anz - CD_FRAMESIZE_RAW;
			anz -= (unsigned char)anx;
			AddToPPF(ladr + 1, 0, anx, &ppfmem[anz]);
		}

		AddToPPF(ladr, off, anz, ppfmem); // add to link list

		if (method == 2) {
			if (undo) anz += anz;
			anz += 4;
		}

		seekpos = seekpos + 5 + anz;
		count = count - 5 - anz;
	} while (count != 0); // loop til end

	fclose(ppffile);

	FillPPFCache(); // build address array

	if (builtin_patch)
		SysPrintf("Loaded built-in PPF %d.0 patch: %s.\n", method + 1, loaded_patch_name);
	else
		SysPrintf(_("Loaded PPF %d.0 patch: %s.\n"), method + 1, loaded_patch_name);
	return;

fail_io:
#ifndef NDEBUG
	SysPrintf(_("File IO error in <%s:%s>.\n"), __FILE__, __func__);
#endif
	fclose(ppffile);
}

// redump.org SBI files, slightly different handling from PCSX-Reloaded
unsigned char *sbi_sectors;
int sbi_len;

int LoadSBI(const char *fname, int sector_count) {
	int good_sectors = 0;
	int clean_eof = 0;
	char buffer[16];
	FILE *sbihandle;
	u8 sbitime[3], t;
	int s;

	sbihandle = fopen(fname, "rb");
	if (sbihandle == NULL)
		return -1;

	sbi_len = (sector_count + 7) / 8;
	sbi_sectors = calloc(1, sbi_len);
	if (sbi_sectors == NULL)
		goto end;

	// 4-byte SBI header
	if (fread(buffer, 1, 4, sbihandle) != 4)
		goto end;

	while (1) {
		s = fread(sbitime, 1, 3, sbihandle);
		if (s != 3)
		{
			if (s == 0)
				clean_eof = 1;
			break;
		}
		s = MSF2SECT(btoi(sbitime[0]), btoi(sbitime[1]), btoi(sbitime[2]));
		if (s < sector_count) {
			sbi_sectors[s >> 3] |= 1 << (s&7);
			good_sectors++;
		}
		else
			SysPrintf(_("SBI sector %d >= %d?\n"), s, sector_count);

		// skip to the next record
		if (fread(&t, 1, sizeof(t), sbihandle) != sizeof(t))
			break;
		s = -1;
		switch (t) {
		default:
		case 1:
			s = 10;
			break;
		case 2:
		case 3:
			s = 3;
			break;
		}
		if (s < 0)
			break;
		if (fseek(sbihandle, s, SEEK_CUR))
			break;
	}

end:
	if (!clean_eof)
		SysPrintf(_("SBI: parse failure at 0x%lx\n"), ftell(sbihandle));
	if (!good_sectors) {
		free(sbi_sectors);
		sbi_sectors = NULL;
		sbi_len = 0;
	}
	fclose(sbihandle);
	return sbi_sectors ? 0 : -1;
}

void UnloadSBI(void) {
	if (sbi_sectors) {
		free(sbi_sectors);
		sbi_sectors = NULL;
		sbi_len = 0;
	}
}
