#include "pnet_api.h"

#include <stdio.h>
#include <stdlib.h>

struct pnet
{
   pnet_cfg_t cfg;
};

pnet_t * pnet_init (const pnet_cfg_t * p_cfg)
{
   pnet_t * net = calloc (1, sizeof (*net));
   if (net == NULL)
   {
      return NULL;
   }

   if (p_cfg != NULL)
   {
      net->cfg = *p_cfg;
   }

   printf ("[pnet-stub] pnet_init called (no libpnet linked).\n");
   return net;
}

void pnet_handle_periodic (pnet_t * net)
{
   (void)net;
}

void pnet_show (pnet_t * net, unsigned level)
{
   (void)level;

   if (net == NULL)
   {
      return;
   }

   printf (
      "[pnet-stub] product=%s station=%s ports=%u\n",
      net->cfg.product_name,
      net->cfg.station_name,
      net->cfg.num_physical_ports);
}

   int pnet_application_ready (pnet_t * net, uint32_t arep)
   {
      (void)net;
      (void)arep;
      return 0;
   }

   int pnet_plug_module (pnet_t * net, uint32_t api, uint16_t slot, uint32_t module_ident)
   {
      (void)net;
      (void)api;
      (void)slot;
      (void)module_ident;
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
      return 0;
   }
