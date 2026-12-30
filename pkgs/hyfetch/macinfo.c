/* macinfo [name]: what the Mac under MachTen is, asked of Mac OS itself.
   Prints name=value lines, or the value alone for one name: model id cpu mhz ram free macos screen (sizes in KB). */
#include <stdio.h>
#include <string.h>

typedef unsigned int u32;
extern short Gestalt(u32 what, u32 *answer);
extern int TempFreeMem(void);
extern char **GetMainDevice(void);
extern short GetSharedLibrary(const unsigned char *name, u32 arch, u32 how, u32 *id, char **mainp, unsigned char *msg);
extern short FindSymbol(u32 id, const unsigned char *name, char **addr, unsigned char *kind);
extern short CloseConnection(u32 *id);

#define FOUR(a, b, c, d) ((u32)(a) << 24 | (b) << 16 | (c) << 8 | (d))
static const char *want;
static void say(const char *n, const char *v)
{
	if (want ? !strcmp(want, n) : 1) { if (want) puts(v); else printf("%s=%s\n", n, v); }
}

/* the name Open Firmware gives the machine, such as PowerMac3,6 */
static int model_id(char *out, u32 size)
{
	static const unsigned char lib[] = "\017NameRegistryLib", look[] = "\027RegistryCStrEntryLookup", get[] = "\023RegistryPropertyGet";
	u32 lib_id, entry[4]; char *p; unsigned char msg[256], kind; int ok = 0;
	int (*lookup)(const u32 *, const char *, u32 *), (*property)(const u32 *, const char *, void *, u32 *);

	if (GetSharedLibrary(lib, FOUR('p','w','p','c'), 1, &lib_id, &p, msg)) return 0;
	if (!FindSymbol(lib_id, look, (char **)&lookup, &kind) && !FindSymbol(lib_id, get, (char **)&property, &kind)
	    && !lookup(0, "Devices:device-tree", entry)) {
		size--; ok = !property(entry, "model", out, &size); out[ok ? size : 0] = 0;
	}
	CloseConnection(&lib_id);
	return ok && *out;
}

int main(int argc, char **argv)
{
	static const struct { const char *id, *name; } macs[] = {
		{ "PowerMac1,1", "Power Mac G3 (Blue and White)" }, { "PowerMac1,2", "Power Mac G4 (PCI Graphics)" },
		{ "PowerMac3,1", "Power Mac G4 (AGP Graphics)" }, { "PowerMac3,2", "Power Mac G4 (AGP Graphics)" },
		{ "PowerMac3,3", "Power Mac G4 (Gigabit Ethernet)" }, { "PowerMac3,4", "Power Mac G4 (Digital Audio)" },
		{ "PowerMac3,5", "Power Mac G4 (Quicksilver)" }, { "PowerMac3,6", "Power Mac G4 (Mirrored Drive Doors)" },
		{ "PowerMac5,1", "Power Mac G4 Cube" }, { 0, 0 } };
	static const struct { u32 id; const char *name; } cpus[] = {
		{ 0x101, "PowerPC 601" }, { 0x103, "PowerPC 603" }, { 0x104, "PowerPC 604" }, { 0x106, "PowerPC 603e" }, { 0x107, "PowerPC 603ev" },
		{ 0x108, "PowerPC 750 (G3)" }, { 0x109, "PowerPC 604e" }, { 0x10a, "PowerPC 604ev" }, { 0x10c, "PowerPC 7400 (G4)" },
		{ 0x110, "PowerPC 7450 (G4)" }, { 0x111, "PowerPC 7455 (G4)" }, { 0x112, "PowerPC 7447 (G4)" }, { 0x120, "PowerPC 750FX (G3)" }, { 0, 0 } };
	char b[256], id[128]; u32 v; int i;

	want = argc > 1 ? argv[1] : 0;
	if (model_id(id, sizeof id)) {
		for (i = 0; macs[i].id && strcmp(macs[i].id, id); i++) ;
		say("model", macs[i].id ? macs[i].name : id); say("id", id);
	}
	if (!Gestalt(FOUR('c','p','u','t'), &v)) {
		for (i = 0; cpus[i].id && cpus[i].id != v; i++) ;
		say("cpu", cpus[i].id ? cpus[i].name : "PowerPC");
	}
	if (!Gestalt(FOUR('p','c','l','k'), &v)) { sprintf(b, "%u", (v + 500000) / 1000000); say("mhz", b); }
	if (!Gestalt(FOUR('r','a','m',' '), &v)) { sprintf(b, "%u", v / 1024); say("ram", b); }
	sprintf(b, "%d", TempFreeMem() / 1024); say("free", b);
	if (!Gestalt(FOUR('s','y','s','v'), &v)) {
		sprintf(b, v & 15 ? "Mac OS %x.%x.%x" : "Mac OS %x.%x", v >> 8 & 0xff, v >> 4 & 15, v & 15); say("macos", b);
	}
	{ char **h = GetMainDevice(); if (h && *h) { short *r = (short *)(*h + 34); sprintf(b, "%dx%d", r[3] - r[1], r[2] - r[0]); say("screen", b); } }
	return 0;
}
