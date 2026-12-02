/*
 * Copyright (c) 2004, Swedish Institute of Computer Science.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the Institute nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE INSTITUTE AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE INSTITUTE OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * This file is part of the uIP TCP/IP stack
 *
 * Author: Adam Dunkels <adam@sics.se>
 *
 * $Id: uip-split.c,v 1.2 2006/06/12 08:00:30 adam Exp $
 */

#include <stdint.h>

#include "../rtl837x_common.h"
#include "uip-split.h"
#include "uip.h"
#include "uip_arp.h"
#include "uip_arch.h"

#pragma codeseg BANK1
#pragma constseg BANK1

#define BUF ((__xdata struct uip_tcpip_hdr *)&uip_buf[UIP_LLH_LEN])
#define ETH ((__xdata struct uip_eth_hdr *)&uip_buf[RTL_FRAME_DESC_SIZE])
#define DATA (&uip_buf[UIP_LLH_LEN + UIP_TCPIP_HLEN])

/*-----------------------------------------------------------------------------*/
void
uip_split_output(void) __banked
{
  u16_t len1, len2;

  if(BUF->proto != UIP_PROTO_TCP || uip_len < UIP_TCPIP_HLEN + 2 ||
     BUF->tcpoffset != ((UIP_TCPH_LEN / 4) << 4)) {
    uip_arp_out();
    tcpip_output();
    return;
  }

  len2 = (uip_len - UIP_TCPIP_HLEN) / 2;
  len1 = uip_len - UIP_TCPIP_HLEN - len2;

  uip_len = len1 + UIP_TCPIP_HLEN;
  BUF->len[0] = uip_len >> 8;
  BUF->len[1] = uip_len & 0xff;
  uip_arp_out();
  tcpip_output();
  if(ETH->type == HTONS(UIP_ETHTYPE_ARP)) {
    return;
  }

  memcpy(DATA, DATA + len1, len2);
  uip_add32(BUF->seqno, len1);
  BUF->seqno[0] = uip_acc32[0];
  BUF->seqno[1] = uip_acc32[1];
  BUF->seqno[2] = uip_acc32[2];
  BUF->seqno[3] = uip_acc32[3];

  uip_len = len2 + UIP_TCPIP_HLEN;
  BUF->len[0] = uip_len >> 8;
  BUF->len[1] = uip_len & 0xff;
  uip_arp_out();
  tcpip_output();
}
/*-----------------------------------------------------------------------------*/
