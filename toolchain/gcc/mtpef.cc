// mtpef FILE: turn the XCOFF program ld just wrote into the PEF file MachTen runs, in place. gcc calls it after linking.
// The library list, the stack size and the kind of every import have to be right: MachTen has no memory
// protection, and a program that starts wrong takes the whole Mac with it.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
typedef std::vector<unsigned char> Buf;
typedef std::string Str;

static const char *prog;
static void die(const char *f, const char *a = "") { fprintf(stderr, "mtpef: %s: ", prog); fprintf(stderr, f, a); fputc('\n', stderr); unlink(prog); exit(1); }
static uint32_t g4(const unsigned char *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static unsigned g2(const unsigned char *p) { return p[0] << 8 | p[1]; }
static void p4(Buf &b, uint32_t v) { b.push_back(v >> 24); b.push_back(v >> 16); b.push_back(v >> 8); b.push_back(v); }
static void p2(Buf &b, unsigned v) { b.push_back(v >> 8); b.push_back(v); }

// what a full install registers ("Tenon Libraries"), plus Mac OS itself
static const char *const frags[] = { "libc", "libm", "libterm", "libcurses", "libncurses", "libutil", "libz", "libgthreads",
	"libedit", "libgdbm", "libkvm", "librpc", "librx", "libbfd", "InterfaceLib", "libX11", "libXt", "libXaw", "libXext", "libXi",
	"libXmu", "libXpm", "libXtst", "libXau", "libXdmcp", "libICE", "libSM", "libPEX5", "libXIE", "liboldX", "libolgx", "libxview",
	"libXm", "libMrm" };

// Mac OS puts the data of a program into MachTen's own application heap. About 5 MB are free there, for everything that
// runs, and a program that doesn't fit gets "I/O error". So big data goes behind the code, and this (bigdata.s) copies it
// into ordinary memory of the process and fills in the addresses before the program starts.
static const uint32_t BIG = 512 << 10, start[] = {
	0x7c0802a6,0x90010008,0x9421ffa0,0x90610040,0x90810044,0x90a10048,0x80620010,0x38631000,0x81820028,0x800c0000,0x90410014,0x7c0903a6,
	0x804c0004,0x4e800421,0x80410014,0x2c030000,0x40820044,0x38600002,0x80820018,0x3884ffec,0x38a00012,0x8182002c,0x800c0000,0x7c0903a6,
	0x804c0004,0x4e800421,0x80410014,0x3860007f,0x81820030,0x800c0000,0x7c0903a6,0x804c0004,0x4e800421,0x81220024,0x7c634a14,0x7c6a4878,
	0x80820018,0x3884fffc,0x38aafffc,0x80c20014,0x54c0f0bf,0x41820014,0x7c0903a6,0x84040004,0x94050004,0x4200fff8,0x80e20010,0x7ce63850,
	0x54e0f0bf,0x41820014,0x7c0903a6,0x38000000,0x94050004,0x4200fffc,0x80c2001c,0x38c6fffe,0x81620008,0x7d455378,0xa5060002,0x550707be,
	0x5509f0be,0x7ca54a14,0x2c070001,0x7d445378,0x41820030,0x7d645b78,0x41800028,0x2c070002,0x41820010,0x2c090000,0x4082ffd0,0x48000024,
	0xa5060002,0x5508103a,0x39080028,0x7c82402e,0x80050000,0x7c002214,0x90050000,0x4bffffac,0x81220020,0x7d295214,0x80090000,0x7c0903a6,
	0x80490004,0x80610040,0x80810044,0x80a10048,0x38210060,0x80010008,0x7c0803a6,0x4e800420 };

struct Lib { Str name; std::vector<uint32_t> syms; };

int main(int argc, char **argv)
{
	if (argc != 2) { fprintf(stderr, "usage: mtpef program\n"); return 2; }
	prog = argv[1];
	Buf in; FILE *f = fopen(prog, "rb"); struct stat st;
	if (!f || fstat(fileno(f), &st)) { perror(prog); return 1; }
	in.resize(st.st_size);
	if (in.size() < 20 || fread(&in[0], 1, in.size(), f) != in.size()) { fclose(f); fprintf(stderr, "mtpef: %s: can't read it\n", prog); return 1; }
	fclose(f);
	const unsigned char *d = &in[0];
	if (g4(d) == 0x4a6f7921) return 0;  // "Joy!", done already
	if (g2(d) != 0x1df) { fprintf(stderr, "mtpef: %s: not an XCOFF program\n", prog); return 1; }

	unsigned ns = g2(d + 2), oh = g2(d + 16);
	if (oh < 72) die("no program header");
	uint32_t entry = g4(d + 20 + 16), stack = g4(d + 20 + 52);  // o_entry, o_maxstack
	if (!stack) stack = 262144;
	uint32_t at[4] = {0, 0, 0, 0}, sz[4] = {0, 0, 0, 0}, va[4] = {0, 0, 0, 0}; int dnum = 0;
	static const char *const want[] = { ".text", ".data", ".bss", ".loader" };
	for (unsigned i = 0; i < ns; i++) {
		const unsigned char *s = d + 20 + oh + 40 * i;
		if (s + 40 > d + in.size()) die("cut off");
		for (int k = 0; k < 4; k++) if (!strncmp((const char *)s, want[k], 8)) {
			va[k] = g4(s + 8); sz[k] = g4(s + 16); at[k] = g4(s + 20);
			if (k == 1) dnum = i + 1;
			if (k != 2 && (at[k] > in.size() || sz[k] > in.size() - at[k])) die("cut off");
		}
	}
	if (!sz[3]) die("no loader section");
	if (va[1]) die("the data doesn't start at 0");
	uint32_t total = sz[1];
	if (sz[2]) {  // .bss starts later than .data ends when something in it is aligned, or a little earlier, in the zeros that pad .data
		if (va[2] < sz[1]) for (uint32_t i = va[2]; i < sz[1]; i++) if (sz[1] - va[2] > 64 || d[at[1] + i]) die(".bss is not behind .data");
		total = std::max(total, va[2] + sz[2]);
	}
	unsigned align = g2(d + 20 + 46);  // o_algndata, a power of two
	if (align < 4 || align > 12) align = align > 12 ? 12 : 4;
	// a program with a huge array in a function runs off its stack into somebody else's memory: look at every
	// function's frame (stwu 1,-n(1), or stwux 1,1,x with x loaded just before) and leave 256 KB on top of the biggest
	uint32_t big = 0; int32_t reg[32] = {0}; int age[32]; for (int i = 0; i < 32; i++) age[i] = 99;  // 40 registers can be saved in between
	for (uint32_t i = 0; i + 4 <= sz[0]; i += 4) {
		uint32_t w = g4(d + at[0] + i), rd = w >> 21 & 31, ra = w >> 16 & 31; int32_t n = 0;
		for (int k = 0; k < 32; k++) if (age[k] < 99) age[k]++;
		if ((w & 0xfc1f0000) == 0x3c000000) { reg[rd] = (int32_t)(w << 16); age[rd] = 0; }  // lis
		else if (w >> 26 == 24 && age[rd] < 64) { reg[ra] = reg[rd] | (int32_t)(w & 0xffff); age[ra] = 0; }  // ori
		else if ((w & 0xffff0000) == 0x94210000) n = -(int32_t)(int16_t)w;
		else if ((w & 0xffff07ff) == 0x7c21016e && age[w >> 11 & 31] < 64) n = -reg[w >> 11 & 31];
		if (n > 0 && n < 0x4000000 && (uint32_t)n > big) big = n;
	}
	if (big > 16384 && stack < big + 262144) stack = (big + 262144 + 4095) & ~4095u;
	const unsigned char *L = d + at[3];
	uint32_t nsym = g4(L + 4), nrel = g4(L + 8), nimp = g4(L + 16), impoff = g4(L + 20), stoff = g4(L + 28);

	Buf str; std::vector<Lib> libs(nimp);
	const char *p = (const char *)L + impoff;
	std::vector<uint32_t> nameoff(nimp);
	for (uint32_t i = 0; i < nimp; i++) {
		p += strlen(p) + 1; Str base = p; p += strlen(p) + 1; Str mem = p; p += strlen(p) + 1;
		if (!i) continue;
		// Tenon's shared libraries are one shr.o in an archive, and MachTen knows them by the archive's name, nearly always
		Str n = mem.empty() || !mem.compare(0, 3, "shr") ? base : mem; size_t dot = n.rfind('.');
		if (dot != Str::npos) n.erase(dot);
		if (n == "libtermcap" || n == "libtermlib") n = "libterm";
		if (n == "libc-yp" || n == "libc.noyp") n = "libc";
		bool ok = false;
		for (size_t k = 0; k < sizeof frags / sizeof *frags; k++) if (n == frags[k]) ok = true;
		if (!ok) die("MachTen has no shared library called %s, the program would only say \"I/O error\"", n.c_str());
		libs[i].name = n; nameoff[i] = str.size(); str.insert(str.end(), n.c_str(), n.c_str() + n.size() + 1);
	}
	std::vector<uint32_t> cls(nsym), noff(nsym), index(nsym);
	for (uint32_t i = 0; i < nsym; i++) {
		const unsigned char *s = L + 32 + 24 * i; char nm[9] = ""; const char *n = nm;
		if (g4(s)) memcpy(nm, s, 8); else n = (const char *)L + stoff + g4(s + 4);
		if ((s[14] & 0xf8) != 0x40) continue;  // L_IMPORT
		uint32_t lib = g4(s + 16);
		if (!lib || lib >= nimp) die("nobody provides %s", n);
		libs[lib].syms.push_back(i); noff[i] = str.size();
		str.insert(str.end(), n, n + strlen(n) + 1);
		cls[i] = s[15] == 10 ? 2 : 1;  // XMC_DS: a function descriptor (TVector), everything else is data
	}
	uint32_t own[3]; bool move = total > BIG;
	if (move) {  // the start code calls these three
		static const char *const names[] = { "malloc", "write", "_exit" }; uint32_t c = 1;
		while (c < nimp && libs[c].name != "libc") c++;
		if (c == nimp) { nimp++; Lib l; l.name = "libc"; libs.push_back(l); nameoff.push_back(str.size()); str.insert(str.end(), "libc", "libc" + 5); }
		for (int k = 0; k < 3; k++) {
			std::vector<uint32_t> &v = libs[c].syms; size_t i = 0;
			while (i < v.size() && strcmp((const char *)&str[noff[v[i]]], names[k])) i++;
			if (i < v.size()) { own[k] = v[i]; continue; }
			own[k] = cls.size(); v.push_back(own[k]); cls.push_back(2); index.push_back(0); noff.push_back(str.size());
			str.insert(str.end(), names[k], names[k] + strlen(names[k]) + 1);
		}
	}
	uint32_t nimports = 0; unsigned nl = 0;
	for (uint32_t i = 1; i < nimp; i++) { for (size_t k = 0; k < libs[i].syms.size(); k++) index[libs[i].syms[k]] = nimports++; if (!libs[i].syms.empty()) nl++; }

	Buf rel, small, tail; std::vector<std::pair<uint32_t, uint32_t> > fix;  // where, and 0 code, 1 data, 2... import
	const unsigned char *r = L + 32 + 24 * nsym;
	for (uint32_t i = 0; i < nrel; i++, r += 12) {
		uint32_t va = g4(r), sx = g4(r + 4);
		if (g2(r + 8) != 0x1f00 || (int)g2(r + 10) != dnum) die("a relocation outside of .data (linked without -btextro?)");
		fix.push_back(std::make_pair(va, sx < 3 ? sx != 0 : 2 + index[sx - 3]));
	}
	if (move) {
		std::sort(fix.begin(), fix.end());
		uint32_t code = (sz[0] + 15) & ~15u, image = (sz[1] + 3) & ~3u, at0 = code + sizeof start + 20, pos = 0;
		tail.resize(code - sz[0]);
		for (size_t i = 0; i < sizeof start / 4; i++) p4(tail, start[i]);
		const char *msg = "not enough memory\n\0"; tail.insert(tail.end(), msg, msg + 20);
		tail.insert(tail.end(), d + at[1], d + at[1] + sz[1]); tail.resize(tail.size() + image - sz[1]);
		// the list of addresses: how many bytes further << 2 | what, and an import has its number behind it
		uint32_t list = sz[0] + tail.size();
		for (size_t i = 0; i < fix.size(); i++) {
			uint32_t gap = fix[i].first - pos, k = fix[i].second; pos = fix[i].first;
			for (; gap > 0x3fff; gap -= 0x3fff) p2(tail, 0x3fff << 2 | 3);
			p2(tail, gap << 2 | (k > 2 ? 2 : k)); if (k >= 2) p2(tail, k - 2 + 3);
		}
		p2(tail, 3); while (tail.size() + sz[0] & 3) tail.push_back(0);
		uint32_t t[] = { code, 0, 0, 0, (total + 3) & ~3u, image, at0, list, entry, (1u << align) - 1 };
		for (size_t i = 0; i < sizeof t / 4; i++) p4(small, t[i]);
		if (nimports + 3 > 0xffff) die("too many imports");
		small.resize(small.size() + 4 * (3 + nimports));
		fix.clear();
		static const unsigned char where[][2] = { {0, 0}, {4, 1}, {8, 0}, {24, 0}, {28, 0} };
		for (int i = 0; i < 5; i++) fix.push_back(std::make_pair((uint32_t)where[i][0], (uint32_t)where[i][1]));
		for (uint32_t i = 0; i < nimports + 3; i++) fix.push_back(std::make_pair(40 + 4 * i, 2 + (i < 3 ? index[own[i]] : i - 3)));
		entry = 0; total = small.size();
	}
	for (size_t i = 0; i < fix.size(); i++) {
		uint32_t va = fix[i].first, k = fix[i].second;
		p2(rel, 0xa000 | (va >> 16 & 0x3ff)); p2(rel, va);  // set position
		if (k < 2) p2(rel, k ? 0x4200 : 0x4000);  // by section D or C, one word
		else { p2(rel, 0xa400 | ((k - 2) >> 16 & 0x3ff)); p2(rel, k - 2); }
	}
	while (str.size() & 3) str.push_back(0);

	uint32_t roff = 56 + 24 * nl + 4 * nimports + 12, soff = roff + rel.size(), eoff = soff + str.size();
	Buf ld;
	p4(ld, 1); p4(ld, entry); p4(ld, -1); p4(ld, 0); p4(ld, -1); p4(ld, 0);
	p4(ld, nl); p4(ld, nimports); p4(ld, 1); p4(ld, roff); p4(ld, soff); p4(ld, eoff); p4(ld, 0); p4(ld, 0);
	uint32_t first = 0;
	for (uint32_t i = 1; i < nimp; i++) if (!libs[i].syms.empty()) {
		p4(ld, nameoff[i]); p4(ld, 0); p4(ld, 0); p4(ld, libs[i].syms.size()); p4(ld, first); p4(ld, 0); first += libs[i].syms.size();
	}
	for (uint32_t i = 1; i < nimp; i++) for (size_t k = 0; k < libs[i].syms.size(); k++) { uint32_t s = libs[i].syms[k]; p4(ld, cls[s] << 24 | noff[s]); }
	p2(ld, 1); p2(ld, 0); p4(ld, rel.size() / 2); p4(ld, 0);
	ld.insert(ld.end(), rel.begin(), rel.end()); ld.insert(ld.end(), str.begin(), str.end());
	p4(ld, 0);  // the empty export hash table

	const unsigned char *data = move ? &small[0] : d + at[1]; uint32_t dsize = move ? small.size() : sz[1];
	Buf h; uint32_t o = 40 + 3 * 28;
	p4(h, 0x4a6f7921); p4(h, 0x70656666); p4(h, 0x70777063); p4(h, 1); p4(h, 0); p4(h, 0); p4(h, 0); p4(h, 0); p2(h, 3); p2(h, 2); p4(h, 0);
	h[36] = stack >> 24; h[37] = stack >> 16; h[38] = stack >> 8; h[39] = stack;  // Tenon's: the reserved word is the stack size
	struct { uint32_t total, size; int kind, share; } sec[3] = { { sz[0] + (uint32_t)tail.size(), sz[0] + (uint32_t)tail.size(), 0, 4 }, { total, dsize, 1, 1 }, { 0, (uint32_t)ld.size(), 4, 4 } };
	for (int i = 0; i < 3; i++) {
		p4(h, -1); p4(h, 0); p4(h, sec[i].total); p4(h, i == 2 ? 0 : sec[i].size); p4(h, sec[i].size); p4(h, o); o += sec[i].size;
		h.push_back(sec[i].kind); h.push_back(sec[i].share); h.push_back(i == 1 ? align : 2); h.push_back(0);
	}
	Str tmp = Str(prog) + ".pef";
	f = fopen(tmp.c_str(), "wb");
	if (!f) { perror(tmp.c_str()); return 1; }
	bool ok = fwrite(&h[0], 1, h.size(), f) == h.size() && fwrite(d + at[0], 1, sz[0], f) == sz[0]
		&& (tail.empty() || fwrite(&tail[0], 1, tail.size(), f) == tail.size()) && fwrite(data, 1, dsize, f) == dsize && fwrite(&ld[0], 1, ld.size(), f) == ld.size();
	if (fclose(f)) ok = false;
	// never leave half a program behind: running one crashes the Mac
	if (!ok || chmod(tmp.c_str(), st.st_mode & 07777) || rename(tmp.c_str(), prog)) { fprintf(stderr, "mtpef: %s: can't write it, disk full?\n", prog); unlink(tmp.c_str()); unlink(prog); return 1; }
	return 0;
}
