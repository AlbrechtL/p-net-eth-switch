#include "pn_app.h"

#include "pn_callbacks.h"
#include "pn_ids.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

static void pn_ensure_runtime_dir (void)
{
   (void)mkdir ("runtime", 0775);
}

static void pn_fill_cfg (
   pnet_cfg_t * cfg,
   const char * main_interface,
   uint8_t num_ports)
{
   memset (cfg, 0, sizeof (*cfg));

   cfg->tick_us = 1000;
   cfg->min_device_interval = 32; /* 1 ms */

   cfg->reset_cb = pn_reset_ind;
   cfg->signal_led_cb = pn_signal_led_ind;

   cfg->device_id.vendor_id_hi = PN_VENDOR_ID_HI;
   cfg->device_id.vendor_id_lo = PN_VENDOR_ID_LO;
   cfg->device_id.device_id_hi = PN_DEVICE_ID_HI;
   cfg->device_id.device_id_lo = PN_DEVICE_ID_LO;

   cfg->oem_device_id = cfg->device_id;

   strncpy (cfg->station_name, PN_STATION_NAME, sizeof (cfg->station_name) - 1);
   strncpy (cfg->product_name, PN_PRODUCT_NAME, sizeof (cfg->product_name) - 1);

   cfg->if_cfg.main_netif_name = main_interface;
   cfg->if_cfg.physical_ports[0].netif_name = main_interface;
   cfg->if_cfg.ip_cfg.dhcp_enable = false;

   cfg->num_physical_ports = num_ports;
   cfg->send_hello = true;
   cfg->use_qualified_diagnosis = true;

   cfg->im_0_data.im_vendor_id_hi = PN_VENDOR_ID_HI;
   cfg->im_0_data.im_vendor_id_lo = PN_VENDOR_ID_LO;
   strncpy (cfg->im_0_data.im_order_id, "PN-SWITCH-MVP", sizeof (cfg->im_0_data.im_order_id) - 1);
   strncpy (
      cfg->im_0_data.im_serial_number,
      "0000000000000001",
      sizeof (cfg->im_0_data.im_serial_number) - 1);
   cfg->im_0_data.im_hardware_revision = 1;
   cfg->im_0_data.im_sw_revision_prefix = 'V';
   cfg->im_0_data.im_sw_revision_functional_enhancement = 0;
   cfg->im_0_data.im_sw_revision_bug_fix = 0;
   cfg->im_0_data.im_sw_revision_internal_change = 1;
   cfg->im_0_data.im_revision_counter = 1;

   strncpy (cfg->file_directory, "./runtime", sizeof (cfg->file_directory) - 1);
}

int pn_app_init (pn_app_t * app, const char * main_interface, uint8_t num_ports)
{
   pnet_cfg_t cfg;

   if (app == NULL || main_interface == NULL)
   {
      return -1;
   }

   pn_fill_cfg (&cfg, main_interface, num_ports);
   pn_ensure_runtime_dir ();

   app->net = pnet_init (&cfg);
   if (app->net == NULL)
   {
      return -1;
   }

   app->tick_us = cfg.tick_us;

   return 0;
}

void pn_app_periodic (pn_app_t * app)
{
   if (app != NULL && app->net != NULL)
   {
      pnet_handle_periodic (app->net);
   }
}

void pn_app_show (pn_app_t * app)
{
   if (app != NULL && app->net != NULL)
   {
      pnet_show (app->net, 0);
   }
}
