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
