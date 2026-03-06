#include "pnet_api.h"
#include "pnal.h"

#include <stddef.h>

struct pnet
{
   int unused;
};

int g_pnet_application_ready_calls = 0;
uint32_t g_pnet_application_ready_last_arep = 0;
int g_pnet_plug_module_calls = 0;
int g_pnet_plug_submodule_calls = 0;

pnet_t * pnet_init (const pnet_cfg_t * p_cfg)
{
   (void)p_cfg;
   return (pnet_t *)(uintptr_t)0x1;
}

void pnet_handle_periodic (pnet_t * net)
{
   (void)net;
}

void pnet_show (pnet_t * net, unsigned level)
{
   (void)net;
   (void)level;
}

int pnet_application_ready (pnet_t * net, uint32_t arep)
{
   (void)net;
   g_pnet_application_ready_calls++;
   g_pnet_application_ready_last_arep = arep;
   return 0;
}

int pnet_plug_module (pnet_t * net, uint32_t api, uint16_t slot, uint32_t module_ident)
{
   (void)net;
   (void)api;
   (void)slot;
   (void)module_ident;
   g_pnet_plug_module_calls++;
   return 0;
}

int pnet_plug_submodule (
   pnet_t * net,
   uint32_t api,
   uint16_t slot,
   uint16_t subslot,
   uint32_t module_ident,
   uint32_t submodule_ident,
   pnet_submodule_dir_t direction,
   uint16_t length_input,
   uint16_t length_output)
{
   (void)net;
   (void)api;
   (void)slot;
   (void)subslot;
   (void)module_ident;
   (void)submodule_ident;
   (void)direction;
   (void)length_input;
   (void)length_output;
   g_pnet_plug_submodule_calls++;
   return 0;
}

pnal_ipaddr_t pnal_get_ip_address (const char * interface_name)
{
   (void)interface_name;
   return PNAL_IPADDR_ANY;
}

pnal_ipaddr_t pnal_get_netmask (const char * interface_name)
{
   (void)interface_name;
   return PNAL_IPADDR_ANY;
}

pnal_ipaddr_t pnal_get_gateway (const char * interface_name)
{
   (void)interface_name;
   return PNAL_IPADDR_ANY;
}
