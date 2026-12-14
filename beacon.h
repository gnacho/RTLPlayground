#ifndef _BEACON_H_
#define _BEACON_H_

#include <stdint.h>

#define BEACON_PORT		5140
#define BEACON_INTERVAL		30	/* seconds between status datagrams */
#define BEACON_FDB_INTERVAL	300	/* seconds between FDB datagrams */
#define BEACON_TOKEN_MAX	65	/* 64 chars + NUL */
#define BEACON_SLUG_MAX		33	/* 32 chars + NUL (server: [a-z0-9-]) */

struct beacon_state {
	uint8_t enabled;
	uint8_t fdb_enabled;	/* FDB datagrams are off by default: the
				 * first field test hung the switch, to be
				 * debugged (2026-08-27). Enable with
				 * "beacon fdb on" at your own risk. */
	uint8_t server_ip[4];
	uint8_t seconds;	/* countdown to next send */
	uint8_t pending;	/* 1 = datagram queued for next uIP poll */
	uint8_t retries;	/* 1 s retries while the ARP entry is unresolved */
	uint16_t fdb_seconds;	/* countdown to next FDB send */
	uint8_t fdb_pending;	/* 1 = FDB datagram queued */
	uint16_t seq;
	uint32_t uptime;	/* seconds since boot, +1 per beacon_tick() */
	char token[BEACON_TOKEN_MAX];
	char slug[BEACON_SLUG_MAX];	/* agent slug in the datagram, "switch16" by default */
	struct uip_udp_conn *conn;
};

extern __xdata struct beacon_state beacon_state;

void beacon_init(void) __banked;
void beacon_start(void) __banked;
void beacon_stop(void) __banked;
void beacon_tick(void) __banked;
void beacon_callback(void) __banked;

#endif
