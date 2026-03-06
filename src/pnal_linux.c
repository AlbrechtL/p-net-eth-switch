#include "pnal.h"

#include "osal.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <linux/if_packet.h>
#include <net/if.h>
#include <netinet/ether.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#define PNAL_FRAME_HEADROOM 64U
#define PNAL_MAX_FRAME_SIZE 2000U
#define PNAL_ETHERTYPE_LLDP 0x88CCU

struct pnal_eth_handle
{
   int fd;
   char if_name[PNET_INTERFACE_NAME_MAX_SIZE];
   int if_index;
   pnal_eth_callback_t * callback;
   void * callback_arg;
   pthread_t thread;
   bool running;
};

static uint32_t pnal_ip_to_u32 (struct in_addr addr)
{
   return ntohl (addr.s_addr);
}

static struct in_addr pnal_u32_to_ip (pnal_ipaddr_t ip)
{
   struct in_addr addr;
   addr.s_addr = htonl (ip);
   return addr;
}

static int pnal_get_ipv4_with_ioctl (
   const char * interface_name,
   unsigned long request,
   pnal_ipaddr_t * out_value)
{
   int fd;
   struct ifreq ifr;
   struct sockaddr_in * addr;

   if (interface_name == NULL || out_value == NULL)
   {
      return -1;
   }

   fd = socket (AF_INET, SOCK_DGRAM, 0);
   if (fd < 0)
   {
      return -1;
   }

   memset (&ifr, 0, sizeof (ifr));
   strncpy (ifr.ifr_name, interface_name, sizeof (ifr.ifr_name) - 1);

   if (ioctl (fd, request, &ifr) != 0)
   {
      close (fd);
      return -1;
   }

   addr = (struct sockaddr_in *)&ifr.ifr_addr;
   *out_value = pnal_ip_to_u32 (addr->sin_addr);
   close (fd);

   return 0;
}

static int pnal_read_u64_file (const char * path, uint32_t * out_value)
{
   FILE * f;
   unsigned long long value = 0;

   if (path == NULL || out_value == NULL)
   {
      return -1;
   }

   f = fopen (path, "r");
   if (f == NULL)
   {
      return -1;
   }

   if (fscanf (f, "%llu", &value) != 1)
   {
      fclose (f);
      return -1;
   }

   fclose (f);
   *out_value = (uint32_t)value;
   return 0;
}

static int pnal_get_gateway_from_proc (const char * interface_name, pnal_ipaddr_t * p_gw)
{
   FILE * f;
   char ifname[128];
   unsigned int destination;
   unsigned int gateway;
   unsigned int flags;
   unsigned int refcnt;
   unsigned int use;
   unsigned int metric;
   unsigned int mask;

   if (interface_name == NULL || p_gw == NULL)
   {
      return -1;
   }

   f = fopen ("/proc/net/route", "r");
   if (f == NULL)
   {
      return -1;
   }

   if (fgets (ifname, sizeof (ifname), f) == NULL)
   {
      fclose (f);
      return -1;
   }

   while (
      fscanf (
         f,
         "%127s %x %x %x %u %u %u %x",
         ifname,
         &destination,
         &gateway,
         &flags,
         &refcnt,
         &use,
         &metric,
         &mask) == 8)
   {
      if (strcmp (ifname, interface_name) == 0 && destination == 0)
      {
         *p_gw = pnal_ip_to_u32 ((struct in_addr){.s_addr = gateway});
         fclose (f);
         return 0;
      }
   }

   fclose (f);
   return -1;
}

static pnal_buf_t * pnal_buf_alloc_internal (uint16_t length, uint16_t headroom)
{
   pnal_buf_t * p_buf;
   uint8_t * storage;

   p_buf = calloc (1, sizeof (*p_buf));
   if (p_buf == NULL)
   {
      return NULL;
   }

   storage = calloc (1, (size_t)headroom + length);
   if (storage == NULL)
   {
      free (p_buf);
      return NULL;
   }

   p_buf->frame_start = storage;
   p_buf->payload = storage + headroom;
   p_buf->capacity = length;
   p_buf->len = length;

   return p_buf;
}

static void * pnal_eth_thread_main (void * arg)
{
   struct pnal_eth_handle * handle = (struct pnal_eth_handle *)arg;

   while (handle != NULL && handle->running)
   {
      uint8_t frame[PNAL_MAX_FRAME_SIZE];
      struct sockaddr_ll src_addr;
      socklen_t src_addr_len = sizeof (src_addr);
      ssize_t received;
      pnal_buf_t * p_buf;
      int handled;

      memset (&src_addr, 0, sizeof (src_addr));
      received = recvfrom (
         handle->fd,
         frame,
         sizeof (frame),
         0,
         (struct sockaddr *)&src_addr,
         &src_addr_len);
      if (received <= 0)
      {
         if (errno == EINTR)
         {
            continue;
         }
         os_usleep (1000);
         continue;
      }

      /*
       * Keep same-host outgoing traffic for local integration (scanner and
       * device on one NIC), but suppress LLDP TX echoes to avoid self-peer churn.
       */
      if (src_addr.sll_pkttype == PACKET_OUTGOING && received >= 14)
      {
         uint16_t ethertype = (uint16_t)((frame[12] << 8) | frame[13]);
         if (ethertype == PNAL_ETHERTYPE_LLDP)
         {
            continue;
         }
      }

      p_buf = pnal_buf_alloc_internal ((uint16_t)received, 0);
      if (p_buf == NULL)
      {
         continue;
      }

      memcpy (p_buf->payload, frame, (size_t)received);
      p_buf->len = (uint16_t)received;

      handled = 0;
      if (handle->callback != NULL)
      {
         handled = handle->callback (handle, handle->callback_arg, p_buf);
      }

      if (handled == 0)
      {
         pnal_buf_free (p_buf);
      }
   }

   return NULL;
}

uint32_t pnal_get_system_uptime_10ms (void)
{
   struct timespec ts;

   if (clock_gettime (CLOCK_MONOTONIC, &ts) != 0)
   {
      return 0;
   }

   return (uint32_t)(ts.tv_sec * 100U + (uint64_t)ts.tv_nsec / 10000000U);
}

int pnal_load_file (
   const char * fullpath,
   void * object_1,
   size_t size_1,
   void * object_2,
   size_t size_2)
{
   FILE * f;

   if (fullpath == NULL)
   {
      return -1;
   }

   f = fopen (fullpath, "rb");
   if (f == NULL)
   {
      return -1;
   }

   if (size_1 > 0 && object_1 != NULL && fread (object_1, size_1, 1, f) != 1)
   {
      fclose (f);
      return -1;
   }

   if (size_2 > 0 && object_2 != NULL && fread (object_2, size_2, 1, f) != 1)
   {
      fclose (f);
      return -1;
   }

   fclose (f);
   return 0;
}

int pnal_save_file (
   const char * fullpath,
   const void * object_1,
   size_t size_1,
   const void * object_2,
   size_t size_2)
{
   FILE * f;

   if (fullpath == NULL)
   {
      return -1;
   }

   f = fopen (fullpath, "wb");
   if (f == NULL)
   {
      return -1;
   }

   if (size_1 > 0 && object_1 != NULL && fwrite (object_1, size_1, 1, f) != 1)
   {
      fclose (f);
      return -1;
   }

   if (size_2 > 0 && object_2 != NULL && fwrite (object_2, size_2, 1, f) != 1)
   {
      fclose (f);
      return -1;
   }

   fclose (f);
   return 0;
}

void pnal_clear_file (const char * fullpath)
{
   if (fullpath != NULL)
   {
      (void)unlink (fullpath);
   }
}

pnal_buf_t * pnal_buf_alloc (uint16_t length)
{
   return pnal_buf_alloc_internal (length, PNAL_FRAME_HEADROOM);
}

void pnal_buf_free (pnal_buf_t * p)
{
   if (p != NULL)
   {
      free (p->frame_start);
      free (p);
   }
}

uint8_t pnal_buf_header (pnal_buf_t * p, int16_t header_size_increment)
{
   if (p == NULL)
   {
      return 1;
   }

   if (header_size_increment > 0)
   {
      if ((size_t)header_size_increment > (size_t)(p->payload - p->frame_start))
      {
         return 1;
      }

      p->payload -= header_size_increment;
      p->len += (uint16_t)header_size_increment;
      return 0;
   }

   if (header_size_increment < 0)
   {
      uint16_t shrink = (uint16_t)(-header_size_increment);
      if (shrink > p->len)
      {
         return 1;
      }

      p->payload += shrink;
      p->len -= shrink;
      return 0;
   }

   return 0;
}

int pnal_eth_get_status (const char * interface_name, pnal_eth_status_t * status)
{
   int fd;
   struct ifreq ifr;

   if (interface_name == NULL || status == NULL)
   {
      return -1;
   }

   memset (status, 0, sizeof (*status));
   status->is_autonegotiation_supported = true;
   status->is_autonegotiation_enabled = true;
   status->autonegotiation_advertised_capabilities =
      PNAL_ETH_AUTONEG_CAP_10BaseT_HALF_DUPLEX |
      PNAL_ETH_AUTONEG_CAP_10BaseT_FULL_DUPLEX |
      PNAL_ETH_AUTONEG_CAP_100BaseTX_HALF_DUPLEX |
      PNAL_ETH_AUTONEG_CAP_100BaseTX_FULL_DUPLEX |
      PNAL_ETH_AUTONEG_CAP_1000BaseT_FULL_DUPLEX;
   status->operational_mau_type = PNAL_ETH_MAU_UNKNOWN;

   fd = socket (AF_INET, SOCK_DGRAM, 0);
   if (fd < 0)
   {
      return -1;
   }

   memset (&ifr, 0, sizeof (ifr));
   strncpy (ifr.ifr_name, interface_name, sizeof (ifr.ifr_name) - 1);

   if (ioctl (fd, SIOCGIFFLAGS, &ifr) != 0)
   {
      close (fd);
      return -1;
   }

   status->running = ((ifr.ifr_flags & IFF_RUNNING) != 0) && ((ifr.ifr_flags & IFF_UP) != 0);
   if (status->running)
   {
      status->operational_mau_type = PNAL_ETH_MAU_COPPER_1000BaseT_FULL_DUPLEX;
   }

   close (fd);
   return 0;
}

int pnal_get_interface_index (const char * interface_name)
{
   if (interface_name == NULL)
   {
      return 0;
   }

   return (int)if_nametoindex (interface_name);
}

int pnal_get_port_statistics (const char * interface_name, pnal_port_stats_t * port_stats)
{
   char path[256];

   if (interface_name == NULL || port_stats == NULL)
   {
      return -1;
   }

   memset (port_stats, 0, sizeof (*port_stats));

   (void)snprintf (path, sizeof (path), "/sys/class/net/%s/statistics/rx_bytes", interface_name);
   (void)pnal_read_u64_file (path, &port_stats->if_in_octets);
   (void)snprintf (path, sizeof (path), "/sys/class/net/%s/statistics/tx_bytes", interface_name);
   (void)pnal_read_u64_file (path, &port_stats->if_out_octets);
   (void)snprintf (path, sizeof (path), "/sys/class/net/%s/statistics/rx_dropped", interface_name);
   (void)pnal_read_u64_file (path, &port_stats->if_in_discards);
   (void)snprintf (path, sizeof (path), "/sys/class/net/%s/statistics/tx_dropped", interface_name);
   (void)pnal_read_u64_file (path, &port_stats->if_out_discards);
   (void)snprintf (path, sizeof (path), "/sys/class/net/%s/statistics/rx_errors", interface_name);
   (void)pnal_read_u64_file (path, &port_stats->if_in_errors);
   (void)snprintf (path, sizeof (path), "/sys/class/net/%s/statistics/tx_errors", interface_name);
   (void)pnal_read_u64_file (path, &port_stats->if_out_errors);

   return 0;
}

int pnal_eth_send (pnal_eth_handle_t * handle, pnal_buf_t * buf)
{
   ssize_t sent;

   if (handle == NULL || buf == NULL)
   {
      return -1;
   }

   sent = send (handle->fd, buf->payload, buf->len, 0);
   if (sent < 0)
   {
      return -1;
   }

   return (int)sent;
}

pnal_eth_handle_t * pnal_eth_init (
   const char * if_name,
   pnal_ethertype_t receive_type,
   const pnal_cfg_t * pnal_cfg,
   pnal_eth_callback_t * callback,
   void * arg)
{
   int fd;
   struct sockaddr_ll sll;
   struct pnal_eth_handle * handle;
   int protocol;

   (void)pnal_cfg;

   if (if_name == NULL)
   {
      return NULL;
   }

   /*
    * Use ETH_P_ALL for RX capture and let pf_eth_recv() do protocol dispatch.
    * This avoids missing valid discovery traffic variants (for example VLAN-tagged
    * frames) while still preserving stack-level filtering behavior.
    */
   (void)receive_type;
   protocol = ETH_P_ALL;
   fd = socket (AF_PACKET, SOCK_RAW, htons ((uint16_t)protocol));
   if (fd < 0)
   {
      return NULL;
   }

   memset (&sll, 0, sizeof (sll));
   sll.sll_family = AF_PACKET;
   sll.sll_protocol = htons ((uint16_t)protocol);
   sll.sll_ifindex = (int)if_nametoindex (if_name);
   if (sll.sll_ifindex <= 0)
   {
      close (fd);
      return NULL;
   }

   if (bind (fd, (struct sockaddr *)&sll, sizeof (sll)) != 0)
   {
      close (fd);
      return NULL;
   }

   handle = calloc (1, sizeof (*handle));
   if (handle == NULL)
   {
      close (fd);
      return NULL;
   }

   handle->fd = fd;
   handle->if_index = sll.sll_ifindex;
   handle->callback = callback;
   handle->callback_arg = arg;
   handle->running = true;
   strncpy (handle->if_name, if_name, sizeof (handle->if_name) - 1);

   if (pthread_create (&handle->thread, NULL, pnal_eth_thread_main, handle) != 0)
   {
      close (fd);
      free (handle);
      return NULL;
   }

   return handle;
}

int pnal_udp_open (pnal_ipaddr_t addr, pnal_ipport_t port)
{
   int fd;
   struct sockaddr_in local;

   fd = socket (AF_INET, SOCK_DGRAM, 0);
   if (fd < 0)
   {
      return -1;
   }

   memset (&local, 0, sizeof (local));
   local.sin_family = AF_INET;
   local.sin_port = htons (port);
   local.sin_addr = pnal_u32_to_ip (addr);

   if (bind (fd, (struct sockaddr *)&local, sizeof (local)) != 0)
   {
      close (fd);
      return -1;
   }

   (void)fcntl (fd, F_SETFL, O_NONBLOCK);
   return fd;
}

int pnal_udp_sendto (
   uint32_t id,
   pnal_ipaddr_t dst_addr,
   pnal_ipport_t dst_port,
   const uint8_t * data,
   int size)
{
   struct sockaddr_in dst;
   ssize_t sent;

   memset (&dst, 0, sizeof (dst));
   dst.sin_family = AF_INET;
   dst.sin_port = htons (dst_port);
   dst.sin_addr = pnal_u32_to_ip (dst_addr);

   sent = sendto ((int)id, data, (size_t)size, 0, (struct sockaddr *)&dst, sizeof (dst));
   if (sent < 0)
   {
      if (errno == EWOULDBLOCK || errno == EAGAIN)
      {
         return 0;
      }
      return -1;
   }

   return (int)sent;
}

int pnal_udp_recvfrom (
   uint32_t id,
   pnal_ipaddr_t * src_addr,
   pnal_ipport_t * src_port,
   uint8_t * data,
   int size)
{
   struct sockaddr_in src;
   socklen_t addrlen = sizeof (src);
   ssize_t received;

   received = recvfrom ((int)id, data, (size_t)size, 0, (struct sockaddr *)&src, &addrlen);
   if (received < 0)
   {
      if (errno == EWOULDBLOCK || errno == EAGAIN)
      {
         return 0;
      }
      return -1;
   }

   if (src_addr != NULL)
   {
      *src_addr = pnal_ip_to_u32 (src.sin_addr);
   }
   if (src_port != NULL)
   {
      *src_port = ntohs (src.sin_port);
   }

   return (int)received;
}

void pnal_udp_close (uint32_t id)
{
   (void)close ((int)id);
}

int pnal_snmp_init (pnet_t * net, const pnal_cfg_t * pnal_cfg)
{
   (void)net;
   (void)pnal_cfg;
   return 0;
}

int pnal_get_ip_suite (
   const char * interface_name,
   pnal_ipaddr_t * p_ipaddr,
   pnal_ipaddr_t * p_netmask,
   pnal_ipaddr_t * p_gw,
   char * hostname)
{
   if (p_ipaddr != NULL)
   {
      if (pnal_get_ipv4_with_ioctl (interface_name, SIOCGIFADDR, p_ipaddr) != 0)
      {
         *p_ipaddr = PNAL_IPADDR_ANY;
      }
   }

   if (p_netmask != NULL)
   {
      if (pnal_get_ipv4_with_ioctl (interface_name, SIOCGIFNETMASK, p_netmask) != 0)
      {
         *p_netmask = PNAL_IPADDR_ANY;
      }
   }

   if (p_gw != NULL)
   {
      if (pnal_get_gateway_from_proc (interface_name, p_gw) != 0)
      {
         *p_gw = PNAL_IPADDR_ANY;
      }
   }

   if (hostname != NULL)
   {
      (void)pnal_get_hostname (hostname);
   }

   return 0;
}

pnal_ipaddr_t pnal_get_ip_address (const char * interface_name)
{
   pnal_ipaddr_t ip = PNAL_IPADDR_ANY;
   (void)pnal_get_ipv4_with_ioctl (interface_name, SIOCGIFADDR, &ip);
   return ip;
}

pnal_ipaddr_t pnal_get_netmask (const char * interface_name)
{
   pnal_ipaddr_t netmask = PNAL_IPADDR_ANY;
   (void)pnal_get_ipv4_with_ioctl (interface_name, SIOCGIFNETMASK, &netmask);
   return netmask;
}

pnal_ipaddr_t pnal_get_gateway (const char * interface_name)
{
   pnal_ipaddr_t gateway = PNAL_IPADDR_ANY;
   (void)pnal_get_gateway_from_proc (interface_name, &gateway);
   return gateway;
}

int pnal_get_macaddress (const char * interface_name, pnal_ethaddr_t * p_mac)
{
   int fd;
   struct ifreq ifr;

   if (interface_name == NULL || p_mac == NULL)
   {
      return -1;
   }

   fd = socket (AF_INET, SOCK_DGRAM, 0);
   if (fd < 0)
   {
      return -1;
   }

   memset (&ifr, 0, sizeof (ifr));
   strncpy (ifr.ifr_name, interface_name, sizeof (ifr.ifr_name) - 1);

   if (ioctl (fd, SIOCGIFHWADDR, &ifr) != 0)
   {
      close (fd);
      return -1;
   }

   memcpy (p_mac->addr, ifr.ifr_hwaddr.sa_data, sizeof (p_mac->addr));
   close (fd);

   return 0;
}

int pnal_get_hostname (char * hostname)
{
   if (hostname == NULL)
   {
      return -1;
   }

   if (gethostname (hostname, PNAL_HOSTNAME_MAX_SIZE) != 0)
   {
      return -1;
   }

   hostname[PNAL_HOSTNAME_MAX_SIZE - 1] = '\0';
   return 0;
}

int pnal_set_ip_suite (
   const char * interface_name,
   const pnal_ipaddr_t * p_ipaddr,
   const pnal_ipaddr_t * p_netmask,
   const pnal_ipaddr_t * p_gw,
   const char * hostname,
   bool permanent)
{
   (void)interface_name;
   (void)p_ipaddr;
   (void)p_netmask;
   (void)p_gw;
   (void)hostname;
   (void)permanent;

   return 0;
}
