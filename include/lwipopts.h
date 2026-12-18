#ifndef M65J_LWIPOPTS_H
#define M65J_LWIPOPTS_H

#define NO_SYS                          1
#define MEM_ALIGNMENT                   4

#define LWIP_IPV4                       1
#define LWIP_IPV6                       0
#define LWIP_ARP                        1
#define LWIP_ETHERNET                   1
#define LWIP_ICMP                       1
#define LWIP_DHCP                       1
#define LWIP_DHCP_DOES_ACD_CHECK        0
#define DHCP_DOES_ARP_CHECK             0
#define LWIP_DNS                        1
#define LWIP_RAW                        1
#define LWIP_TCP                        1
#define LWIP_UDP                        1
#define LWIP_SOCKET                     0
#define LWIP_NETCONN                    0
#define LWIP_NETIF_HOSTNAME             1
#define LWIP_NETIF_STATUS_CALLBACK      1
#define LWIP_NETIF_LINK_CALLBACK        1
#define LWIP_NETIF_EXT_STATUS_CALLBACK  1

// mDNS responder (<hostname>.local + DNS-SD), see src/net_name.c. It needs
// IGMP for the 224.0.0.251 group, one netif client-data slot, and the ext
// status callback to re-probe/announce after each Wi-Fi rejoin or new lease.
#define LWIP_IGMP                       1
#define LWIP_MDNS_RESPONDER             1
#define LWIP_NUM_NETIF_CLIENT_DATA      1
#define MDNS_MAX_SERVICES               2
#define MDNS_RESP_USENETIF_EXTCALLBACK  1
#define LWIP_MDNS_SEARCH                0
#define LWIP_NETIF_TX_SINGLE_PBUF       1
#define LWIP_STATS                      0
#define LWIP_PROVIDE_ERRNO              1

#define MEM_LIBC_MALLOC                 0
#define MEMP_MEM_MALLOC                 0
#define MEM_SIZE                        (24 * 1024)

#define MEMP_NUM_RAW_PCB                4
#define MEMP_NUM_UDP_PCB                8
#define MEMP_NUM_TCP_PCB                8
#define MEMP_NUM_TCP_PCB_LISTEN         4
#define MEMP_NUM_TCP_SEG                32
#define MEMP_NUM_ARP_QUEUE              10
#define PBUF_POOL_SIZE                  24

#define TCP_MSS                         1460
#define TCP_WND                         (8 * TCP_MSS)
#define TCP_SND_BUF                     (8 * TCP_MSS)
#define TCP_SND_QUEUELEN                ((4 * (TCP_SND_BUF) + (TCP_MSS - 1)) / (TCP_MSS))

// Default lwIP initial RTO is 3000ms, which makes brief WiFi loss look like a
// hang during core downloads. Keep the normal backoff behaviour, but start
// retransmission sooner on our local-control LAN use case.
#define LWIP_TCP_RTO_TIME               1000

// SNTP client for the Pico's wall clock (src/clock.c).
// The default timeout pool covers lwIP's core timers only: add one for the
// SNTP poll timer and eight for mDNS (probe/announce and delayed responses,
// see src/net_name.c).
#define MEMP_NUM_SYS_TIMEOUT            (LWIP_NUM_SYS_TIMEOUT_INTERNAL + 1 + 8)
#define SNTP_SERVER_DNS                 1
#define SNTP_STARTUP_DELAY              0
#define SNTP_UPDATE_DELAY               3600000
#if !defined(__ASSEMBLER__)
#include <stdint.h>
void m65_clock_sntp_set_utc(uint32_t utc_seconds);
#endif
#define SNTP_SET_SYSTEM_TIME(sec)       m65_clock_sntp_set_utc((uint32_t)(sec))

#endif
