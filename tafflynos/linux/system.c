// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Alles, was TafflynOS vom Linux-Kern will. Es läuft dort als einziges Programm (Prozess 1), kein System darunter außer dem Kern.
// Zum Ausprobieren auf einem PC: TAFFLYN_KARTE=karte.img TAFFLYN_NETZ=tap0 ./tafflynos
#define _GNU_SOURCE
#include "system.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <linux/fs.h>
#include <malloc.h>
#include <linux/if_packet.h>
#include <linux/watchdog.h>
#include <net/ethernet.h>
#include <net/if.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/random.h>
#include <linux/reboot.h>
#include <sys/syscall.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <ucontext.h>
#include <sys/mman.h>
#include <unistd.h>

// ---------------------------------------------------------------- Dateien des Kerns
static int lies (const char *pfad, char *p, unsigned n)
{
	p[0] = 0;
	const int f = open (pfad, O_RDONLY | O_CLOEXEC);
	if (f < 0) return 0;
	const int l = read (f, p, n - 1);
	close (f);
	p[l > 0 ? l : 0] = 0;
	return l > 0 ? l : 0;
}
static unsigned long zahl (const char *pfad) { char t[40]; return lies (pfad, t, sizeof t) ? strtoul (t, 0, 10) : 0; }
static int sag (const char *pfad, const char *text)
{
	const int f = open (pfad, O_WRONLY | O_CLOEXEC);
	if (f < 0) return 0;
	const int gut = write (f, text, strlen (text)) == (int) strlen (text);
	close (f);
	return gut;
}

void lx_schreiben (const void *p, unsigned n) { if (write (1, p, n) < 0) {} }
static int scheitert (const char *was)			// gibt immer 0 zurück
{
	char t[160];
	const char *w = strerror (errno);
	lx_schreiben (t, snprintf (t, sizeof t, "linux: %s: %s\n", was, w));
	return 0;
}

// Stürzt TafflynOS ab, sagt es noch, wo, und startet neu. Läuft auf einem eigenen Stapel, denn der andere ist vielleicht der Grund
static void absturz (int n, siginfo_t *i, void *p)
{
	const ucontext_t *u = p;
	char t[200];
#ifdef __aarch64__
	const unsigned long pc = u->uc_mcontext.pc, lr = u->uc_mcontext.regs[30], sp = u->uc_mcontext.sp;
#else
	const unsigned long pc = u->uc_mcontext.arm_pc, lr = u->uc_mcontext.arm_lr, sp = u->uc_mcontext.arm_sp;
#endif
	lx_schreiben (t, snprintf (t, sizeof t, "\nTafflynOS ist abgestuerzt: Signal %d, Adresse %p, PC %lx, LR %lx, SP %lx\n", n, i->si_addr, pc, lr, sp));
	lx_ende (0);
}
static char s_stapel[65536];
static void signale (void)
{
	const stack_t s = {.ss_sp = s_stapel, .ss_size = sizeof s_stapel};
	sigaltstack (&s, 0);
	struct sigaction a = {.sa_sigaction = absturz, .sa_flags = SA_SIGINFO | SA_ONSTACK};
	const int arten[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT};
	for (unsigned i = 0; i < sizeof arten / sizeof *arten; i++) sigaction (arten[i], &a, 0);
}

// Vor allem anderen: Schon beim Anlegen der ersten Objekte fragt TafflynOS nach dem freien Speicher
__attribute__ ((constructor (101))) static void anfang (void)
{
	signal (SIGPIPE, SIG_IGN);
	signale ();
	signal (SIGCHLD, SIG_IGN);				// beendete Helfer räumt der Kern selbst weg
	if (getpid () != 1) return;
	mkdir ("/proc", 0755), mkdir ("/sys", 0755), mkdir ("/dev", 0755), mkdir ("/run", 0755);
	mount ("proc", "/proc", "proc", 0, 0);
	mount ("sysfs", "/sys", "sysfs", 0, 0);
	mount ("devtmpfs", "/dev", "devtmpfs", 0, 0);
	mount ("tmpfs", "/run", "tmpfs", 0, "mode=700");
	const int f = open ("/dev/console", O_RDWR | O_NOCTTY);
	if (f >= 0) { dup2 (f, 0), dup2 (f, 1), dup2 (f, 2); if (f > 2) close (f); }
}

unsigned long long lx_us (void)
{
	struct timespec t;
	clock_gettime (CLOCK_BOOTTIME, &t);
	return t.tv_sec * 1000000ull + t.tv_nsec / 1000;
}
void lx_schlaf (unsigned us) { struct timespec t = {us / 1000000, us % 1000000 * 1000}; while (nanosleep (&t, &t) && errno == EINTR); }
void lx_zufall (void *p, unsigned n)
{
	for (unsigned o = 0; o < n;) { const ssize_t l = getrandom ((char *) p + o, n - o, 0); if (l > 0) o += l; else if (errno != EINTR) abort (); }
}
void *lx_neu (unsigned long n) { return n < 64 ? malloc (n ? n : 1) : memalign (64, n); }	// Circle verspricht so viel Abstand
void *lx_groesser (void *p, unsigned long n) { return realloc (p, n ? n : 1); }
void lx_frei (void *p) { free (p); }

// Stapel einer Aufgabe. Unter Linux brauchen manche Aufrufe mehr als auf dem Raspberry Pi, und unbenutzter Platz kostet hier nichts.
// Die unterste Seite ist gesperrt: Wer überläuft, fällt sofort auf, statt fremden Speicher zu zerstören
void *lx_stapel (unsigned *n)
{
	*n += 0x10000;
	char *p = mmap (0, *n + 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	if (p == MAP_FAILED) return 0;
	mprotect (p, 4096, PROT_NONE);
	return p + 4096;
}
void lx_stapel_weg (void *p, unsigned n) { if (p) munmap ((char *) p - 4096, n + 4096); }

unsigned long lx_speicher (int bFrei)
{
	char t[600];
	lies ("/proc/meminfo", t, sizeof t);
	const char *p = strstr (t, bFrei ? "MemAvailable:" : "MemTotal:");
	return p ? strtoul (strchr (p, ':') + 1, 0, 10) : 0;
}
int lx_modell (char *p, unsigned n) { return lies ("/proc/device-tree/model", p, n); }
const char *lx_chip (void)
{
	char t[400];
	const int n = lies ("/proc/device-tree/compatible", t, sizeof t);
	for (int i = 0; i < n; i += strlen (t + i) + 1)
	{
		if (strstr (t + i, "h616") || strstr (t + i, "h618")) return "Allwinner H616";
		if (strstr (t + i, "h2-plus") || strstr (t + i, "h3")) return "Allwinner H3";
	}
	return "unbekannt";
}

// ---------------------------------------------------------------- SD-Karte
static int s_karte = -1;
int lx_karte (void)
{
	const char *e = getenv ("TAFFLYN_KARTE");
	for (unsigned mal = 0; s_karte < 0 && mal < 50; mal++)	// der Kern findet sie erst nach einem Moment
	{
		if (e) s_karte = open (e, O_RDWR | O_CLOEXEC | O_DSYNC);
		else for (char i = '0'; i < '4' && s_karte < 0; i++)
		{
			char pfad[] = "/sys/block/mmcblk0/device/type", t[8], geraet[] = "/dev/mmcblk0";
			pfad[17] = geraet[11] = i;
			lies (pfad, t, sizeof t);
			if (!strncmp (t, "SD", 2) && strncmp (t, "SDIO", 4)) s_karte = open (geraet, O_RDWR | O_CLOEXEC | O_DSYNC);	// O_DSYNC: Was gemeldet ist, steht auf der Karte
		}
		if (s_karte < 0) lx_schlaf (100000);
	}
	return s_karte >= 0;
}
unsigned long long lx_karte_groesse (void)
{
	unsigned long long n = 0;
	struct stat s;
	if (s_karte < 0 || fstat (s_karte, &s)) return 0;
	return S_ISBLK (s.st_mode) ? ioctl (s_karte, BLKGETSIZE64, &n) ? 0 : n : (unsigned long long) s.st_size;
}
int lx_karte_lesen (unsigned long long ort, void *p, unsigned n)
{
	for (unsigned o = 0; o < n;) { const ssize_t l = pread64 (s_karte, (char *) p + o, n - o, ort + o); if (l > 0) o += l; else if (!l || errno != EINTR) return 0; }
	return 1;
}
int lx_karte_schreiben (unsigned long long ort, const void *p, unsigned n)
{
	for (unsigned o = 0; o < n;) { const ssize_t l = pwrite64 (s_karte, (const char *) p + o, n - o, ort + o); if (l > 0) o += l; else if (!l || errno != EINTR) return 0; }
	return 1;
}

// ---------------------------------------------------------------- Leuchte, Wärme, Takt, Wächter
void lx_led (int an)
{
	static int f = -2;
	if (f == -2)
	{
		glob_t g;
		f = -1;
		if (!glob ("/sys/class/leds/*", 0, 0, &g))
		{
			// Am Banana Pi ist es „pwr“, am Orange Pi gibt es eine grüne und eine rote: grün, wenn sie da ist
			const char *w = g.gl_pathv[0];
			for (size_t i = 0; i < g.gl_pathc; i++) if (strstr (g.gl_pathv[i], "green") && !strstr (g.gl_pathv[i], "mmc")) w = g.gl_pathv[i];
			char t[300];
			snprintf (t, sizeof t, "%s/trigger", w), sag (t, "none");
			snprintf (t, sizeof t, "%s/brightness", w), f = open (t, O_WRONLY | O_CLOEXEC);
			globfree (&g);
		}
	}
	if (f >= 0 && pwrite (f, an ? "1" : "0", 1, 0) < 0) {}
}
int lx_grad (void) { return (int) zahl ("/sys/class/thermal/thermal_zone0/temp"); }

#define TAKT "/sys/devices/system/cpu/cpu0/cpufreq/"
unsigned lx_takt (int was) { return zahl (was == 1 ? TAKT "cpuinfo_min_freq" : was == 2 ? TAKT "cpuinfo_max_freq" : TAKT "scaling_cur_freq") * 1000; }
int lx_takt_setzen (unsigned hz)
{
	static int selbst;
	char t[20];
	if (!selbst) selbst = sag (TAKT "scaling_governor", "userspace");
	snprintf (t, sizeof t, "%u", hz / 1000);
	return selbst && sag (TAKT "scaling_setspeed", t);
}

// Der Wächter von Allwinner wartet höchstens 16 s, TafflynOS darf aber länger an etwas rechnen oder schreiben. Darum füttert ihn ein Wecker
// des Kerns, solange sich die Hauptschleife in den letzten vier Minuten gemeldet hat
static int s_hund = -2;
static volatile time_t s_gemeldet;
static time_t sekunden (void) { struct timespec t; clock_gettime (CLOCK_MONOTONIC, &t); return t.tv_sec; }
static void fuettern (int n)
{
	(void) n;
	const int e = errno;
	if (s_hund >= 0 && sekunden () - s_gemeldet < 240 && write (s_hund, "", 1) < 0) {}
	errno = e;
}
void lx_wachhund (unsigned s)
{
	if (getpid () != 1) return;
	s_gemeldet = sekunden ();
	if (s_hund != -2) return;
	s_hund = open ("/dev/watchdog", O_WRONLY | O_CLOEXEC);
	int n = s;
	if (s_hund < 0) return;
	ioctl (s_hund, WDIOC_SETTIMEOUT, &n);
	struct sigaction a = {.sa_handler = fuettern, .sa_flags = SA_RESTART | SA_ONSTACK};
	sigaction (SIGALRM, &a, 0);
	const struct itimerval t = {{5, 0}, {1, 0}};
	setitimer (ITIMER_REAL, &t, 0);
}
void lx_ende (int aus)
{
	sync ();
	if (getpid () != 1) _exit (aus ? 0 : 3);
	syscall (SYS_reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2, aus ? LINUX_REBOOT_CMD_POWER_OFF : LINUX_REBOOT_CMD_RESTART, 0);	// reboot () heißt schon eine Funktion von Circle
	while (1) pause ();
}

// ---------------------------------------------------------------- Netz: ganze Pakete, die Netzwerkschicht des Kerns bleibt leer
static struct pollfd s_karten[2];
static unsigned s_nKarten;
static char s_namen[2][IFNAMSIZ];

int lx_netz (int wlan, unsigned char mac[6])
{
	const char *e = getenv ("TAFFLYN_NETZ");
	if (s_nKarten == 2) return -1;
	char *name = s_namen[s_nKarten];
	snprintf (name, IFNAMSIZ, "%s", e && !wlan ? e : wlan ? "wlan0" : "eth0");
	const int f = socket (AF_PACKET, SOCK_RAW | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
	if (f < 0) return scheitert ("Netz"), -1;
	struct ifreq r;
	memset (&r, 0, sizeof r);
	strcpy (r.ifr_name, name);
	unsigned mal = 0;
	while (ioctl (f, SIOCGIFHWADDR, &r))			// der Funkchip braucht nach dem Start einige Sekunden
	{
		if (++mal > (wlan ? 150 : 5)) { if (wlan) scheitert (name); close (f); return -1; }
		lx_schlaf (100000);
	}
	memcpy (mac, r.ifr_hwaddr.sa_data, 6);
	if (!ioctl (f, SIOCGIFFLAGS, &r)) r.ifr_flags |= IFF_UP | IFF_ALLMULTI, ioctl (f, SIOCSIFFLAGS, &r);
	struct sockaddr_ll a = {.sll_family = AF_PACKET, .sll_protocol = htons (ETH_P_ALL), .sll_ifindex = if_nametoindex (name)};
	int n = 1 << 20, eins = 1;
	setsockopt (f, SOL_SOCKET, SO_RCVBUF, &n, sizeof n);
	setsockopt (f, SOL_PACKET, PACKET_IGNORE_OUTGOING, &eins, sizeof eins);
	if (bind (f, (struct sockaddr *) &a, sizeof a)) { scheitert (name); close (f); return -1; }
	s_karten[s_nKarten] = (struct pollfd) {.fd = f, .events = POLLIN};
	return s_nKarten++;
}
int lx_netz_verbunden (int nr)
{
	char t[60];
	snprintf (t, sizeof t, "/sys/class/net/%s/carrier", s_namen[nr]);
	return zahl (t) == 1;
}
int lx_netz_senden (int nr, const void *p, unsigned n)
{
	for (unsigned i = 0; i < 3; i++)
	{
		if (send (s_karten[nr].fd, p, n, 0) == (int) n) return 1;
		if (errno != EAGAIN && errno != ENOBUFS) return 0;
		struct pollfd f = {.fd = s_karten[nr].fd, .events = POLLOUT};
		poll (&f, 1, 2);
	}
	return 0;
}
int lx_netz_lesen (int nr, void *p, unsigned n)
{
	const int l = recv (s_karten[nr].fd, p, n, 0);
	return l > 0 ? l : 0;
}
void lx_warten (unsigned us)
{
	struct timespec t = {us / 1000000, us % 1000000 * 1000};
	ppoll (s_karten, s_nKarten, &t, 0);
}

// ---------------------------------------------------------------- WLAN macht wpa_supplicant (BSD), ein eigenes kleines Programm
#define WPA "/run/wpa"
static pid_t s_wpa;
static int s_leitung = -1;
static char s_land[3] = "DE";

static int wpa_start (const char *inhalt)
{
	if (s_wpa > 0)
	{
		kill (s_wpa, SIGTERM);
		for (unsigned i = 0; i < 30 && !kill (s_wpa, 0); i++) lx_schlaf (100000);
		s_wpa = 0;
	}
	if (s_leitung >= 0) close (s_leitung), s_leitung = -1;
	if (inhalt)
	{
		const int f = open ("/run/wpa.conf", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
		if (f < 0) return scheitert ("wpa.conf");
		dprintf (f, "ctrl_interface=" WPA "\n%s", inhalt);
		close (f);
	}
	s_wpa = fork ();
	if (!s_wpa)
	{
		signal (SIGALRM, SIG_DFL);
		signal (SIGCHLD, SIG_DFL);
		execl ("/bin/wpa_supplicant", "wpa_supplicant", "-iwlan0", "-Dnl80211", "-c/run/wpa.conf", "-qq", (char *) 0);
		_exit (127);
	}
	for (unsigned i = 0; i < 50; i++)
	{
		if (!access (WPA "/wlan0", F_OK)) return 1;
		lx_schlaf (100000);
	}
	return scheitert ("wpa_supplicant");
}
static int frage (const char *was, char *antwort, unsigned n)
{
	antwort[0] = 0;
	if (s_leitung < 0)
	{
		struct sockaddr_un hier = {.sun_family = AF_UNIX, .sun_path = "/run/wpa-antwort"}, dort = {.sun_family = AF_UNIX, .sun_path = WPA "/wlan0"};
		s_leitung = socket (AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
		unlink (hier.sun_path);
		if (bind (s_leitung, (struct sockaddr *) &hier, sizeof hier) || connect (s_leitung, (struct sockaddr *) &dort, sizeof dort)) { close (s_leitung), s_leitung = -1; return 0; }
	}
	struct pollfd f = {.fd = s_leitung, .events = POLLIN};
	while (recv (s_leitung, antwort, n - 1, MSG_DONTWAIT) > 0);	// was von einer späten Antwort übrig ist
	const int l = send (s_leitung, was, strlen (was), 0) > 0 && poll (&f, 1, 500) > 0 ? recv (s_leitung, antwort, n - 1, 0) : -1;
	antwort[l > 0 ? l : 0] = 0;
	if (l <= 0) close (s_leitung), s_leitung = -1;
	return l > 0;
}
int lx_wlan_start (const char *land)
{
	char t[40];
	memcpy (s_land, land, 2);
	snprintf (t, sizeof t, "country=%s\n", s_land);
	return wpa_start (t);
}
int lx_wlan_heim (const char *einstellungen) { return wpa_start (einstellungen); }
int lx_wlan_offen (const char *name, int kanal)
{
	char t[300];
	snprintf (t, sizeof t, "country=%s\nap_scan=2\nnetwork={\n\tssid=\"%s\"\n\tmode=2\n\tfrequency=%d\n\tkey_mgmt=NONE\n}\n", s_land, name, 2407 + 5 * kanal);
	return wpa_start (t);
}
int lx_wlan_verbunden (void)
{
	char t[2048];
	if (s_wpa > 0 && kill (s_wpa, 0)) { s_wpa = 0; wpa_start (0); return 0; }	// ist es abgestürzt, fängt es von vorn an
	return frage ("STATUS", t, sizeof t) && strstr (t, "wpa_state=COMPLETED");
}
int lx_wlan_empfang (void)
{
	char t[512];
	const char *p = frage ("SIGNAL_POLL", t, sizeof t) ? strstr (t, "RSSI=") : 0;
	return p ? atoi (p + 5) : 0;
}
static int hex (char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
void lx_wlan_suchen (void (*dazu) (const char *, unsigned, int, int, void *), void *p, void (*pause) (unsigned))
{
	static char t[32768];
	for (unsigned mal = 0; mal < 2; mal++)
	{
		frage ("SCAN", t, 100);
		pause (2300);
		if (!frage ("SCAN_RESULTS", t, sizeof t)) continue;
		char *merk, *z = strtok_r (t, "\n", &merk);
		while (z && (z = strtok_r (0, "\n", &merk)))		// bssid, Frequenz, Stärke, Merkmale, Name, dazwischen Tabulatoren
		{
			char *f[5] = {z}, *q = z;
			unsigned i = 1;
			while (i < 5 && (q = strchr (q, '\t'))) *q++ = 0, f[i++] = q;
			if (i < 5) continue;
			char name[33];
			unsigned n = 0;
			for (const char *c = f[4]; *c && n < 32; c++)
			{
				if (*c != '\\') { name[n++] = *c; continue; }
				if (c[1] == 'x' && hex (c[2]) >= 0 && hex (c[3]) >= 0) name[n++] = (char) (hex (c[2]) << 4 | hex (c[3])), c += 3;
				else if (c[1] == '"' || c[1] == '\\') name[n++] = *++c;
				else break;				// Zeilenumbruch und Ähnliches will hier niemand
			}
			if (!n || !name[0]) continue;
			name[n] = 0;
			const char *m = f[3];
			const int neu = strstr (m, "SAE") != 0, psk = strstr (m, "WPA2-PSK") != 0 || strstr (m, "WPA2-FT/PSK") != 0;
			dazu (name, n, atoi (f[2]), psk ? strstr (m, "CCMP") ? 1 : 3 : neu ? 2 : strstr (m, "WPA2") ? 4 : strstr (m, "WPA") || strstr (m, "WEP") ? 3 : 0, p);
		}
	}
}
