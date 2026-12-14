/*
 * beacon.c - NetPulse UDP beacon for RTLPlayground switches
 *
 * Sends one JSON datagram every BEACON_INTERVAL seconds to a NetPulse
 * server (spec v1, extended 2026-09 with three optional trailing fields,
 * extended 2026-10 with per-port byte counters):
 *   {"v":1,"seq":N,"slug":"switch16","token":"...","ports":[{"n":1,"l":3,"tx":123,"rx":45,
 *    "ih":0,"il":987654,"oh":0,"ol":123456},...]
 *    ,"up":<seconds since boot>,"mac":"<mgmt MAC, 12 hex>","fw":"<VERSION_SW>"}
 * Link codes l match status.json (0=down, else speed code + 1).
 * tx/rx are the accumulated good packet counters per port (decimal).
 * ih/il are the high/low 32-bit halves of the accumulated ifInOctets and
 * oh/ol of ifOutOctets (native 64-bit MIB counters). Servers older than
 * the octet support ignore the extra fields; servers without them fall
 * back to frames/s from tx/rx.
 * ie/oe are the accumulated receive and transmit error counters of the
 * port (the same values the SNMP agent reports as ifInErrors/ifOutErrors).
 * up/mac/fw let the server show firmware/uptime/MAC without polling the
 * web console (which would steal the single global login session).
 *
 * Configured via CLI/config/web command:
 *   beacon                 - status
 *   beacon off             - stop sending
 *   beacon <ip> <token>    - target server and agent token, start sending
 *
 * Internal RAM on these devices is nearly exhausted: no function
 * parameters, no locals, all working state in xdata, literals appended
 * through the already linked strtox() (shared overlay slots) and the
 * decimal conversion done by repeated subtraction (the sdcc 32 bit
 * division helpers need parameter blocks in internal RAM).
 */

#include "machine.h"
#include "beacon.h"
#include "version.h"
#include "uip/uip.h"
#include "uip/uip_arp.h"
#include "rtl837x_sfr.h"
#include "rtl837x_common.h"
#include "rtl837x_regs.h"
#include "rtl837x_port.h"

#pragma codeseg BANK3
#pragma constseg BANK3

extern __code const struct machine machine;
extern __xdata uint8_t sfr_data[4];

/* Native 64-bit MIB counter numbers for ifInOctets/ifOutOctets, verified
 * against the selector mapping the SNMP agent uses in snmp.c (ifXTable
 * col 6 -> 0, col 10 -> 1). */
#define BEACON_CNT_IN_OCTETS  0
#define BEACON_CNT_OUT_OCTETS 1

__xdata struct beacon_state beacon_state;
static uip_ipaddr_t __xdata beacon_ip;

#define BEACON_P ((__xdata uint8_t *)uip_appdata)

/* Working state, kept out of internal RAM */
static __xdata uint8_t * __xdata bptr;

/* uIP drops a datagram whose destination has no ARP entry (it emits an ARP
 * request instead), so on a busy LAN the beacon loses cycles. Re-arm the send
 * for the next second while the entry is unresolved. */
static void beacon_rearm_if_unresolved(uint8_t fdb)
{
	if (uip_arp_has((__xdata u16_t *)&beacon_ip))
		return;
	/* The datagram was replaced by an ARP request: undo the sequence bump so
	 * the server does not see gaps, and retry next second. */
	if (beacon_state.seq)
		beacon_state.seq--;
	if (!beacon_state.retries)
		return;
	beacon_state.retries--;
	if (fdb)
		beacon_state.fdb_pending = 1;
	else
		beacon_state.pending = 1;
}
static __xdata uint32_t bval;
static __xdata uint32_t bval_hi;
static __xdata uint32_t bval2;
static __xdata uint8_t b_n;
static __xdata uint8_t b_i;
static __xdata uint8_t b_counter;
static __xdata uint8_t b_b;
static __xdata uint8_t b_p;
static __xdata uint8_t b_c;
static __xdata uint8_t b_lead;
static __xdata uint16_t b_entry;
static __xdata uint16_t b_first_entry;
static __xdata uint8_t b_valid;
static __xdata uint8_t b_first_flag;
static __xdata uint8_t b_port;

static const __code char b_hexchars[16] = {'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'};

#define B_STR(s)	do { bptr += strtox(bptr, (s)); } while (0)

/* copy a ram string into the datagram buffer */
static void b_ram(char *s)
{
	while (*s)
		*bptr++ = *s++;
}

/* two hex digits of b_b */
static void b_hex2(void)
{
	*bptr++ = b_hexchars[b_b >> 4];
	*bptr++ = b_hexchars[b_b & 0xf];
}

static const __code uint32_t b_pow10[10] = {
	1000000000, 100000000, 10000000, 1000000, 100000,
	10000, 1000, 100, 10, 1
};

static void b_u32(void)
{
	b_p = 0;
	b_lead = 0;
	do {
		b_c = 0;
		while (bval >= b_pow10[b_p]) {
			bval -= b_pow10[b_p];
			b_c++;
		}
		if (b_c || b_lead || b_p == 9) {
			*bptr++ = '0' + b_c;
			b_lead = 1;
		}
		b_p++;
	} while (b_p < 10);
}

void beacon_init(void) __banked
{
	beacon_state.enabled = 0;
	beacon_state.fdb_enabled = 0;
	beacon_state.conn = 0;
	beacon_state.pending = 0;
	beacon_state.retries = 0;
	beacon_state.seconds = BEACON_INTERVAL;
	beacon_state.fdb_pending = 0;
	beacon_state.fdb_seconds = BEACON_FDB_INTERVAL;
	beacon_state.seq = 0;
	beacon_state.token[0] = 0;
	if (!beacon_state.slug[0]) {
		/* default keeps the original fleet slug */
		__code const char *d = "switch16";
		uint8_t i = 0;
		while (d[i] && i < BEACON_SLUG_MAX - 1) { beacon_state.slug[i] = d[i]; i++; }
		beacon_state.slug[i] = 0;
	}
	beacon_state.server_ip[0] = 0;
	beacon_state.server_ip[1] = 0;
	beacon_state.server_ip[2] = 0;
	beacon_state.server_ip[3] = 0;
}

void beacon_start(void) __banked
{
	if (beacon_state.token[0] == 0) {
		print_string_newline_no_syslog("Beacon: no token configured");
		return;
	}
	if (beacon_state.conn == 0) {
		uip_ipaddr(beacon_ip, beacon_state.server_ip[0], beacon_state.server_ip[1],
			   beacon_state.server_ip[2], beacon_state.server_ip[3]);
		beacon_state.conn = uip_udp_new(&beacon_ip, HTONS(BEACON_PORT));
		if (beacon_state.conn == 0) {
			print_string_newline_no_syslog("Beacon: failed to create UDP connection");
			return;
		}
		beacon_state.seconds = BEACON_INTERVAL;
		beacon_state.enabled = 1;
		print_string_newline_no_syslog("Beacon: sending to IP ");
		itoa(beacon_state.server_ip[0]); write_char('.');
		itoa(beacon_state.server_ip[1]); write_char('.');
		itoa(beacon_state.server_ip[2]); write_char('.');
		itoa(beacon_state.server_ip[3]);
		write_char('\n');
	} else {
		print_string_newline_no_syslog("Beacon is already running");
	}
}

void beacon_stop(void) __banked
{
	beacon_state.enabled = 0;
	if (beacon_state.conn != 0) {
		uip_udp_remove(beacon_state.conn);
		beacon_state.conn = 0;
		print_string_newline_no_syslog("Stopped beacon");
	} else {
		print_string_newline_no_syslog("Beacon is not running");
	}
}

/* Called once per second from the main loop */
void beacon_tick(void) __banked
{
	beacon_state.uptime++;
	if (!beacon_state.enabled)
		return;
	if (!beacon_state.fdb_enabled) {
		beacon_state.fdb_pending = 0;
		beacon_state.fdb_seconds = BEACON_FDB_INTERVAL;
	}
	if (beacon_state.seconds == 0) {
		beacon_state.pending = 1;
		beacon_state.retries = 5;
		beacon_state.seconds = BEACON_INTERVAL;
	} else {
		beacon_state.seconds--;
	}
	if (beacon_state.fdb_seconds == 0) {
		beacon_state.fdb_pending = 1;
		beacon_state.retries = 5;
		beacon_state.fdb_seconds = BEACON_FDB_INTERVAL;
	} else {
		beacon_state.fdb_seconds--;
	}
}

/* Link code for port b_i into bval, same computation as status.json */
static void beacon_link_code(void)
{
	reg_read_m(RTL837X_REG_LINKS_STS);
	if (!((sfr_data[(b_i / 8) + 1] >> (b_i % 8)) & 1)) {
		bval = 0;	/* link down */
		return;
	}
	if (b_i < 8)
		reg_read_m(RTL837X_REG_LINKS);
	else
		reg_read_m(RTL837X_REG_LINKS_89);
	b_b = sfr_data[3 - ((b_i & 7) >> 1)];
	b_b = ((b_i & 1) ? b_b >> 4 : b_b & 0xf) + 1;
	bval = b_b;
}

/* MIB counter for port b_i into bval (low 32 bits) and bval_hi (high 32
 * bits), assembled byte by byte with compound operations to avoid 32 bit
 * temporaries in internal RAM. The counter lives across STAT_V_HIGH (upper
 * 32 bits of the 64-bit MIB value) and STAT_V_LOW (lower half); the
 * console/web read only STAT_V_LOW. Native counter numbers 0/1 are
 * ifInOctets/ifOutOctets, verified against the selector mapping the SNMP
 * agent uses in snmp.c. */
static void beacon_stat(void)
{
	STAT_GET(b_counter, b_i);
	reg_read_m(RTL837X_STAT_V_HIGH);
	bval_hi = sfr_data[0];
	bval_hi <<= 8;
	bval_hi |= sfr_data[1];
	bval_hi <<= 8;
	bval_hi |= sfr_data[2];
	bval_hi <<= 8;
	bval_hi |= sfr_data[3];
	reg_read_m(RTL837X_STAT_V_LOW);
	bval = sfr_data[0];
	bval <<= 8;
	bval |= sfr_data[1];
	bval <<= 8;
	bval |= sfr_data[2];
	bval <<= 8;
	bval |= sfr_data[3];
}

/* One FDB datagram: {"v":1,"seq":N,"slug":..,"token":..,"fdb":{"MAC":"port",...}}
 * Walks the L2 table the same way send_l2() in page_impl.c does.
 * Port numbers are 1-based (matching what the scraper published). */
static void beacon_send_fdb(void)
{
	beacon_state.fdb_pending = 0;

	bptr = BEACON_P;
	B_STR("{\"v\":1,\"seq\":");
	beacon_state.seq++;
	bval = beacon_state.seq;
	b_u32();
	B_STR(",\"slug\":\""); b_ram(beacon_state.slug); B_STR("\",\"token\":\"");
	b_n = 0;
	while (beacon_state.token[b_n]) {
		*bptr++ = beacon_state.token[b_n];
		b_n++;
	}
	B_STR("\",\"fdb\":{");

	b_entry = 0;
	b_first_entry = 0xffff;
	b_first_flag = 1;
	do {
		reg_read_m(RTL837X_TBL_CTRL);
	} while (sfr_data[3] & TBL_EXECUTE);

	while (1) {
		reg_read_m(RTL837x_TBL_DATA_0);
		REG_WRITE(RTL837x_TBL_DATA_0, sfr_data[0], sfr_data[1] & 0xfc,
			  sfr_data[2] | (TBL_LUTREAD_NEXT_L2UC << 6), sfr_data[3]);
		REG_WRITE(RTL837X_TBL_CTRL, b_entry >> 8, b_entry, TBL_L2_UNICAST, TBL_EXECUTE);
		do {
			reg_read_m(RTL837X_TBL_CTRL);
		} while (sfr_data[3] & TBL_EXECUTE);

		reg_read_m(RTL837x_L2_DATA_OUT_B);
		b_valid = (sfr_data[0] & 0x20) != 0;
		if (b_valid) {
			/* Stop well before the end of uip_buf. The UDP payload
			 * window from uip_appdata is UIP_APPDATA_SIZE (1556 - 26
			 * LLH - 40 TCPIP = 1490 bytes); the old 1800 guard let the
			 * walk run ~300 B past the end of uip_buf into adjacent
			 * memory (logicog/RTLPlayground #404, DrDoof: "cap it well
			 * under 1500"). Caps ~70 entries; keeps JSON well-formed. */
			if (bptr >= (__xdata uint8_t *)uip_appdata + 1400)
				break;
			if (b_first_flag) {
				b_first_flag = 0;
			} else {
				*bptr++ = ',';
			}
			b_port = (sfr_data[0] >> 6) & 0x3;
			*bptr++ = '"';
			/* MAC bytes 0 and 1 */
			b_b = sfr_data[2];
			b_hex2();
			b_b = sfr_data[3];
			b_hex2();
			reg_read_m(RTL837x_L2_DATA_OUT_A);
			/* MAC bytes 2 to 5 */
			b_b = sfr_data[0]; b_hex2();
			b_b = sfr_data[1]; b_hex2();
			b_b = sfr_data[2]; b_hex2();
			b_b = sfr_data[3]; b_hex2();
			*bptr++ = '"';
			*bptr++ = ':';
			*bptr++ = '"';
			reg_read_m(RTL837x_L2_DATA_OUT_C);
			b_port |= (sfr_data[3] & 0x3) << 2;
			bval = b_port + 1;
			b_u32();
			*bptr++ = '"';
		}

		reg_read_m(RTL837x_TBL_DATA_0);
		b_entry = (((uint16_t)sfr_data[2] & 0x0f) << 8) | sfr_data[3];
		b_entry += 1;

		if (b_first_entry == 0xffff)
			b_first_entry = b_entry;
		else if (b_first_entry == b_entry)
			break;
	}

	B_STR("}}");

	uip_udp_send(bptr - BEACON_P);
	beacon_rearm_if_unresolved(1);
}

/* Called from uIP when our UDP connection is polled */
void beacon_callback(void) __banked
{
	if (beacon_state.conn == 0 || uip_udp_conn->lport != beacon_state.conn->lport)
		return;
	if (!beacon_state.enabled)
		return;
	if (beacon_state.fdb_pending && beacon_state.fdb_enabled) {
		beacon_send_fdb();
		return;
	}
	beacon_state.fdb_pending = 0;
	if (!beacon_state.pending)
		return;
	beacon_state.pending = 0;

	bptr = BEACON_P;
	B_STR("{\"v\":1,\"seq\":");
	beacon_state.seq++;
	bval = beacon_state.seq;
	b_u32();
	B_STR(",\"slug\":\""); b_ram(beacon_state.slug); B_STR("\",\"token\":\"");
	b_n = 0;
	while (beacon_state.token[b_n]) {
		*bptr++ = beacon_state.token[b_n];
		b_n++;
	}
	B_STR("\",\"ports\":[");

	for (b_i = MACHINE_MIN_PORT; b_i <= MACHINE_MAX_PORT; b_i++) {
		if (b_i != MACHINE_MIN_PORT)
			*bptr++ = ',';
		B_STR("{\"n\":");
		bval = b_i + 1;
		b_u32();
		B_STR(",\"l\":");
		beacon_link_code();
		b_u32();
		B_STR(",\"tx\":");
		b_counter = STAT_COUNTER_TX_PKTS;
		beacon_stat();
		b_u32();
		B_STR(",\"rx\":");
		b_counter = STAT_COUNTER_RX_PKTS;
		beacon_stat();
		b_u32();
		B_STR(",\"ih\":");
		b_counter = BEACON_CNT_IN_OCTETS;
		beacon_stat();
		bval2 = bval;
		bval = bval_hi;
		b_u32();
		bval = bval2;
		B_STR(",\"il\":");
		b_u32();
		B_STR(",\"oh\":");
		b_counter = BEACON_CNT_OUT_OCTETS;
		beacon_stat();
		bval2 = bval;
		bval = bval_hi;
		b_u32();
		bval = bval2;
		B_STR(",\"ol\":");
		b_u32();
		/* Selector 48 holds the RX/TX error pair: the high word counts
		 * receive errors and the low word transmit errors. */
		b_counter = STAT_COUNTER_ERR_PKTS;
		beacon_stat();
		B_STR(",\"ie\":");
		bval2 = bval;
		bval = bval_hi;
		b_u32();
		B_STR(",\"oe\":");
		bval = bval2;
		b_u32();
		*bptr++ = '}';
	}

	B_STR("],\"up\":");
	bval = beacon_state.uptime;
	b_u32();
	B_STR(",\"mac\":\"");
	b_b = uip_ethaddr.addr[0]; b_hex2();
	b_b = uip_ethaddr.addr[1]; b_hex2();
	b_b = uip_ethaddr.addr[2]; b_hex2();
	b_b = uip_ethaddr.addr[3]; b_hex2();
	b_b = uip_ethaddr.addr[4]; b_hex2();
	b_b = uip_ethaddr.addr[5]; b_hex2();
	B_STR("\",\"fw\":\"");
	B_STR(VERSION_SW);
	B_STR("\"}");

	uip_udp_send(bptr - BEACON_P);
	beacon_rearm_if_unresolved(0);
}
