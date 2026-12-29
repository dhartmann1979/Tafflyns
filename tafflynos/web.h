// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#pragma once
#include <circle/net/httpdaemon.h>

class CWeb : public CHTTPDaemon
{
public:
	CWeb (CNetSubSystem *pNetz, CSocket *pSocket = 0) : CHTTPDaemon (pNetz, pSocket, pSocket ? 0x5F000 : 0, HTTP_PORT, 0x3F000, 10) {}	// so groß darf eine Seite werden (Circle gibt nur Blöcke bis 0x80000 zurück) und so groß eine Sicherung
	CHTTPDaemon *CreateWorker (CNetSubSystem *pNetz, CSocket *pSocket) override { return new CWeb (pNetz, pSocket); }
	THTTPStatus GetContent (const char *pPfad, const char *pParams, const char *pForm, u8 *pZiel, unsigned *pLaenge, const char **ppArt) override;
	const char *Stueck (const char *const *pFelder, unsigned nFelder, char (*t)[140], const u8 **pp, unsigned *pn);
	const char *Sicherungsteil (void);
	const char *MusikTeil (void);
	const char *Standteil (void);
	const char *Heimatteil (void);
	const char *UhrTeil (void);
	void WriteAccessLog (const CIPAddress &, THTTPRequestMethod, const char *, THTTPStatus, unsigned) override {}	// Pfade gehen niemanden etwas an
};
