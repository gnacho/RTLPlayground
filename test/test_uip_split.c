#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "rtl837x_common.h"
#include "uip.h"
#include "uip_arp.h"
#include "uip-split.h"

#define IPH (&uip_buf[UIP_LLH_LEN])
#define TCPH (&uip_buf[UIP_LLH_LEN + 20])
#define DATA (&uip_buf[UIP_LLH_LEN + 40])
#define ETHTYPE (&uip_buf[RTL_FRAME_DESC_SIZE + 12])
#define MACS (&uip_buf[RTL_FRAME_DESC_SIZE])
#define MAXF 4

uint8_t uip_buf[UIP_CONF_BUFFER_ALLOC_SIZE];
uint16_t uip_len;
uint8_t uip_acc32[4];

static const uint8_t macs[12] = { 0x02, 0x00, 0x00, 0x00, 0x00, 0x0d, 0x02, 0x00, 0x00, 0x00, 0x00, 0x05 };
static uint16_t mgmt_vlan;
static int arp_miss;
static int nframes;
static struct {
	uint16_t len, iplen;
	uint32_t seq;
	uint8_t flags;
	uint16_t dlen;
	uint8_t macs[12];
	uint8_t data[1600];
} f[MAXF];
static int fails;

#define CHECK(c, msg) do { if (c) printf("PASS  %s\n", msg); else { printf("FAIL  %s\n", msg); fails++; } } while (0)

void uip_add32(uint8_t *op32, uint16_t op16)
{
	uint32_t v = ((uint32_t)op32[0] << 24 | (uint32_t)op32[1] << 16 | (uint32_t)op32[2] << 8 | op32[3]) + op16;

	uip_acc32[0] = v >> 24; uip_acc32[1] = v >> 16; uip_acc32[2] = v >> 8; uip_acc32[3] = v;
}

void uip_arp_out(void)
{
	if (arp_miss) {
		ETHTYPE[0] = 0x08; ETHTYPE[1] = 0x06;
		uip_len = 42;
		return;
	}
	memcpy(MACS, macs, sizeof(macs));
	ETHTYPE[0] = 0x08; ETHTYPE[1] = 0x00;
	uip_len += 14;
}

void tcpip_output(void)
{
	if (nframes >= MAXF)
		return;
	f[nframes].len = uip_len;
	f[nframes].iplen = (IPH[2] << 8) | IPH[3];
	f[nframes].seq = (uint32_t)TCPH[4] << 24 | (uint32_t)TCPH[5] << 16 | (uint32_t)TCPH[6] << 8 | TCPH[7];
	f[nframes].flags = TCPH[13];
	f[nframes].dlen = f[nframes].iplen > 40 ? f[nframes].iplen - 40 : 0;
	memcpy(f[nframes].macs, MACS, sizeof(macs));
	memcpy(f[nframes].data, DATA, f[nframes].dlen);
	nframes++;
	if (mgmt_vlan) {
		for (int i = 0; i < RTL_FRAME_DESC_SIZE - 4 + 12; i++)
			uip_buf[i] = uip_buf[i + 4];
		uip_buf[20] = 0x81; uip_buf[21] = 0x00;
		uip_buf[22] = mgmt_vlan >> 8; uip_buf[23] = mgmt_vlan;
	}
}

static uint8_t pat(uint16_t i) { return (uint8_t)(i * 7 + (i >> 8) * 3 + 1); }

static void build(uint8_t proto, uint8_t offset_words, uint16_t dlen, uint32_t seq)
{
	uint16_t i;

	memset(uip_buf, 0, sizeof(uip_buf));
	nframes = 0;
	uip_len = 40 + dlen;
	IPH[0] = 0x45; IPH[2] = uip_len >> 8; IPH[3] = uip_len; IPH[9] = proto;
	TCPH[4] = seq >> 24; TCPH[5] = seq >> 16; TCPH[6] = seq >> 8; TCPH[7] = seq;
	TCPH[12] = offset_words << 4; TCPH[13] = 0x18;
	for (i = 0; i < dlen; i++)
		DATA[i] = pat(i);
}

static int joined(uint16_t dlen)
{
	uint16_t i, n = 0;
	int k;

	for (k = 0; k < nframes; k++)
		for (i = 0; i < f[k].dlen; i++, n++)
			if (n >= dlen || f[k].data[i] != pat(n))
				return 0;
	return n == dlen;
}

int main(void)
{
	build(UIP_PROTO_TCP, 5, 1000, 0x0000fe00);
	uip_split_output();
	CHECK(nframes == 2 && f[0].dlen == 500 && f[1].dlen == 500, "1000 B of data leave as two segments of 500 B");
	CHECK(f[0].seq == 0x0000fe00 && f[1].seq == 0x0000fe00 + 500, "the second starts where the first ends, across a carry");
	CHECK(f[0].len == 554 && f[1].len == 554 && f[0].iplen == 540 && f[1].iplen == 540, "frame and IP lengths are those of each half");
	CHECK(joined(1000), "the two payloads joined are the original data");
	CHECK(f[0].flags == 0x18 && f[1].flags == 0x18, "both keep the flags");

	build(UIP_PROTO_TCP, 5, 1001, 0xffffff00);
	uip_split_output();
	CHECK(nframes == 2 && f[0].dlen == 501 && f[1].dlen == 500, "an odd length puts the extra byte in the first half");
	CHECK(f[1].seq == 0x000000f5 && joined(1001), "the sequence number wraps and the data stay whole");

	build(UIP_PROTO_TCP, 5, 1460, 1);
	uip_split_output();
	CHECK(nframes == 2 && f[0].dlen == 730 && f[1].dlen == 730 && joined(1460), "a full segment of 1460 B is split too");

	build(UIP_PROTO_TCP, 5, 2, 1);
	uip_split_output();
	CHECK(nframes == 2 && f[0].dlen == 1 && f[1].dlen == 1 && joined(2), "two bytes are the least that is split");

	build(UIP_PROTO_TCP, 5, 1, 1);
	uip_split_output();
	CHECK(nframes == 1 && f[0].dlen == 1 && f[0].iplen == 41, "one byte goes out as it is");

	build(UIP_PROTO_TCP, 5, 0, 1);
	uip_split_output();
	CHECK(nframes == 1 && f[0].len == 54, "a segment without data goes out once");

	build(UIP_PROTO_TCP, 6, 4, 1);
	uip_split_output();
	CHECK(nframes == 1 && f[0].iplen == 44, "a segment with TCP options goes out once");

	build(UIP_PROTO_ICMP, 5, 64, 1);
	uip_split_output();
	CHECK(nframes == 1 && f[0].iplen == 104, "a packet that is not TCP goes out once");

	build(UIP_PROTO_TCP, 5, 1000, 1);
	arp_miss = 1;
	uip_split_output();
	arp_miss = 0;
	CHECK(nframes == 1 && f[0].len == 42, "an ARP request in place of the first half is the only frame");

	build(UIP_PROTO_TCP, 5, 1000, 1);
	mgmt_vlan = 10;
	uip_split_output();
	mgmt_vlan = 0;
	CHECK(nframes == 2 && !memcmp(f[0].macs, macs, sizeof(macs)) && !memcmp(f[1].macs, macs, sizeof(macs)),
	      "the second half gets its MAC addresses back after a management VLAN tag moved them");
	CHECK(f[1].len == 554 && joined(1000), "and leaves with its own length and data");

	printf(fails ? "\n%d FAILED\n" : "\nALL PASS\n", fails);
	return fails != 0;
}
