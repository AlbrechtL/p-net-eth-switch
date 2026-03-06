#include "pn_app.h"
#include "pn_ids.h"

#include <assert.h>
#include <string.h>

extern int g_pnet_plug_module_calls;
extern int g_pnet_plug_submodule_calls;

int main (void)
{
   pnet_cfg_t cfg;
   pn_app_t app = {0};

   assert (pn_app_build_cfg (&cfg, "eth0", PN_DEFAULT_NUM_PORTS) == 0);
   assert (cfg.tick_us == 1000);
   assert (cfg.min_device_interval == 32);
   assert (cfg.send_hello == true);
   assert (cfg.use_qualified_diagnosis == true);

   assert (cfg.device_id.vendor_id_hi == PN_VENDOR_ID_HI);
   assert (cfg.device_id.vendor_id_lo == PN_VENDOR_ID_LO);
   assert (cfg.device_id.device_id_hi == PN_DEVICE_ID_HI);
   assert (cfg.device_id.device_id_lo == PN_DEVICE_ID_LO);

   assert (strcmp (cfg.product_name, PN_PRODUCT_NAME) == 0);
   assert (strcmp (cfg.im_0_data.im_order_id, PN_ORDER_ID) == 0);
   assert (strcmp (cfg.im_0_data.im_serial_number, PN_SERIAL_NUMBER) == 0);

   assert (cfg.num_physical_ports == PN_DEFAULT_NUM_PORTS);
   assert (cfg.if_cfg.main_netif_name != NULL);
   assert (strcmp (cfg.if_cfg.main_netif_name, "eth0") == 0);

   for (uint8_t i = 0; i < cfg.num_physical_ports; i++)
   {
      assert (cfg.if_cfg.physical_ports[i].netif_name != NULL);
      assert (strcmp (cfg.if_cfg.physical_ports[i].netif_name, "eth0") == 0);
   }

   assert (strcmp (cfg.file_directory, "./runtime") == 0);

   g_pnet_plug_module_calls = 0;
   g_pnet_plug_submodule_calls = 0;
   assert (pn_app_init (&app, "eth0", PN_DEFAULT_NUM_PORTS) == 0);
   assert (g_pnet_plug_module_calls == 1);
   assert (g_pnet_plug_submodule_calls == 6);

   return 0;
}
