#ifndef PN_APP_H
#define PN_APP_H

#include <stdbool.h>
#include <stdint.h>

#include "pnet_api.h"

typedef struct pn_app
{
   pnet_t * net;
   uint32_t tick_us;
} pn_app_t;

int pn_app_build_cfg (
   pnet_cfg_t * cfg,
   const char * main_interface,
   uint8_t num_ports);
int pn_app_init (pn_app_t * app, const char * main_interface, uint8_t num_ports);
void pn_app_periodic (pn_app_t * app);
void pn_app_show (pn_app_t * app);

#endif /* PN_APP_H */
