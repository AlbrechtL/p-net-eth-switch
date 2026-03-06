#include "pn_app.h"

#include "pn_callbacks.h"
#include "pn_ids.h"
#include "pnal.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#define PN_API_DEFAULT 0

static void pn_set_ip_cfg_from_u32 (pnet_cfg_ip_addr_t * dst, pnal_ipaddr_t ip)
{
   if (dst == NULL)
   {
      return;
   }

   dst->a = (uint8_t)((ip >> 24) & 0xFFU);
   dst->b = (uint8_t)((ip >> 16) & 0xFFU);
   dst->c = (uint8_t)((ip >> 8) & 0xFFU);
   dst->d = (uint8_t)(ip & 0xFFU);
}

static void pn_set_default_ip_suite (pnet_cfg_t * cfg, const char * main_interface)
{
   pnal_ipaddr_t ip = PNAL_IPADDR_ANY;
   pnal_ipaddr_t mask = PNAL_IPADDR_ANY;
   pnal_ipaddr_t gw = PNAL_IPADDR_ANY;

   if (cfg == NULL || main_interface == NULL)
   {
      return;
   }

   ip = pnal_get_ip_address (main_interface);
   mask = pnal_get_netmask (main_interface);
   gw = pnal_get_gateway (main_interface);

   pn_set_ip_cfg_from_u32 (&cfg->if_cfg.ip_cfg.ip_addr, ip);
   pn_set_ip_cfg_from_u32 (&cfg->if_cfg.ip_cfg.ip_mask, mask);
   pn_set_ip_cfg_from_u32 (&cfg->if_cfg.ip_cfg.ip_gateway, gw);
}

static void pn_ensure_runtime_dir (void)
{
   (void)mkdir ("runtime", 0775);
}

static int pn_app_plug_default_submodules (pnet_t * net, uint8_t num_ports)
{
   const uint16_t port_subslots[] = {
      PNET_SUBSLOT_DAP_INTERFACE_1_PORT_1_IDENT,
      PNET_SUBSLOT_DAP_INTERFACE_1_PORT_2_IDENT,
      PNET_SUBSLOT_DAP_INTERFACE_1_PORT_3_IDENT,
      PNET_SUBSLOT_DAP_INTERFACE_1_PORT_4_IDENT,
   };
   const uint32_t port_submodule_idents[] = {
      PNET_SUBMOD_DAP_INTERFACE_1_PORT_1_IDENT,
      PNET_SUBMOD_DAP_INTERFACE_1_PORT_2_IDENT,
      PNET_SUBMOD_DAP_INTERFACE_1_PORT_3_IDENT,
      PNET_SUBMOD_DAP_INTERFACE_1_PORT_4_IDENT,
   };
   uint8_t port_count;
   uint8_t i;

   if (net == NULL)
   {
      return -1;
   }

   if (pnet_plug_module (net, PN_API_DEFAULT, PNET_SLOT_DAP_IDENT, PNET_MOD_DAP_IDENT) != 0)
   {
      return -1;
   }

   if (
      pnet_plug_submodule (
         net,
         PN_API_DEFAULT,
         PNET_SLOT_DAP_IDENT,
         PNET_SUBSLOT_DAP_IDENT,
         PNET_MOD_DAP_IDENT,
         PNET_SUBMOD_DAP_IDENT,
         PNET_DIR_NO_IO,
         0,
         0) != 0)
   {
      return -1;
   }

   if (
      pnet_plug_submodule (
         net,
         PN_API_DEFAULT,
         PNET_SLOT_DAP_IDENT,
         PNET_SUBSLOT_DAP_INTERFACE_1_IDENT,
         PNET_MOD_DAP_IDENT,
         PNET_SUBMOD_DAP_INTERFACE_1_IDENT,
         PNET_DIR_NO_IO,
         0,
         0) != 0)
   {
      return -1;
   }

   port_count = (num_ports > 4U) ? 4U : num_ports;
   for (i = 0; i < port_count; i++)
   {
      if (
         pnet_plug_submodule (
            net,
            PN_API_DEFAULT,
            PNET_SLOT_DAP_IDENT,
            port_subslots[i],
            PNET_MOD_DAP_IDENT,
            port_submodule_idents[i],
            PNET_DIR_NO_IO,
            0,
            0) != 0)
      {
         return -1;
      }
   }

   return 0;
}

int pn_app_build_cfg (
   pnet_cfg_t * cfg,
   const char * main_interface,
   uint8_t num_ports)
{
   uint8_t port;

   if (cfg == NULL || main_interface == NULL)
   {
      return -1;
   }

   memset (cfg, 0, sizeof (*cfg));

   cfg->tick_us = 1000;
   cfg->min_device_interval = 32; /* 1 ms */

   cfg->state_cb = pn_state_ind;
   cfg->connect_cb = pn_connect_ind;
   cfg->release_cb = pn_release_ind;
   cfg->dcontrol_cb = pn_dcontrol_ind;
   cfg->exp_module_cb = pn_exp_module_ind;
   cfg->exp_submodule_cb = pn_exp_submodule_ind;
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
   for (port = 0; port < PNET_MAX_PHYSICAL_PORTS; port++)
   {
      cfg->if_cfg.physical_ports[port].netif_name =
         (port < num_ports) ? main_interface : "";
   }
   cfg->if_cfg.ip_cfg.dhcp_enable = false;
   pn_set_default_ip_suite (cfg, main_interface);

   cfg->num_physical_ports =
      (num_ports > PNET_MAX_PHYSICAL_PORTS) ? PNET_MAX_PHYSICAL_PORTS : num_ports;
   cfg->send_hello = true;
   cfg->use_qualified_diagnosis = true;

   cfg->im_0_data.im_vendor_id_hi = PN_VENDOR_ID_HI;
   cfg->im_0_data.im_vendor_id_lo = PN_VENDOR_ID_LO;
   strncpy (
      cfg->im_0_data.im_order_id,
      PN_ORDER_ID,
      sizeof (cfg->im_0_data.im_order_id) - 1);
   strncpy (
      cfg->im_0_data.im_serial_number,
      PN_SERIAL_NUMBER,
      sizeof (cfg->im_0_data.im_serial_number) - 1);
   cfg->im_0_data.im_hardware_revision = PN_HW_REVISION;
   cfg->im_0_data.im_sw_revision_prefix = PN_SW_REVISION_PREFIX;
   cfg->im_0_data.im_sw_revision_functional_enhancement =
      PN_SW_REVISION_FUNCTIONAL_ENHANCEMENT;
   cfg->im_0_data.im_sw_revision_bug_fix = PN_SW_REVISION_BUG_FIX;
   cfg->im_0_data.im_sw_revision_internal_change = PN_SW_REVISION_INTERNAL_CHANGE;
   cfg->im_0_data.im_revision_counter = 1;

   strncpy (cfg->file_directory, "./runtime", sizeof (cfg->file_directory) - 1);

   return 0;
}

int pn_app_init (pn_app_t * app, const char * main_interface, uint8_t num_ports)
{
   pnet_cfg_t cfg;

   if (app == NULL || main_interface == NULL)
   {
      return -1;
   }

   if (pn_app_build_cfg (&cfg, main_interface, num_ports) != 0)
   {
      return -1;
   }

   pn_ensure_runtime_dir ();

   app->net = pnet_init (&cfg);
   if (app->net == NULL)
   {
      return -1;
   }

   if (pn_app_plug_default_submodules (app->net, cfg.num_physical_ports) != 0)
   {
      fprintf (stderr, "Failed to plug default DAP/interface/port submodules\n");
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
