#include "pn_callbacks.h"

#include <assert.h>
#include <string.h>

extern int g_pnet_application_ready_calls;
extern uint32_t g_pnet_application_ready_last_arep;

int main (void)
{
   pnet_result_t result;
   pnet_data_cfg_t exp_data = {0};

   memset (&result, 0xA5, sizeof (result));
   assert (pn_connect_ind (NULL, NULL, 100, &result) == 0);

   memset (&result, 0xA5, sizeof (result));
   assert (pn_release_ind (NULL, NULL, 100, &result) == 0);

   memset (&result, 0xA5, sizeof (result));
   assert (pn_dcontrol_ind (NULL, NULL, 100, PNET_CONTROL_COMMAND_PRM_END, &result) == 0);

   g_pnet_application_ready_calls = 0;
   g_pnet_application_ready_last_arep = 0;
   assert (pn_state_ind (NULL, NULL, 42, PNET_EVENT_PRMEND) == 0);
   assert (g_pnet_application_ready_calls == 1);
   assert (g_pnet_application_ready_last_arep == 42);

   assert (pn_state_ind (NULL, NULL, 42, PNET_EVENT_DATA) == 0);

   assert (pn_exp_module_ind (NULL, NULL, 0, PNET_SLOT_DAP_IDENT, PNET_MOD_DAP_IDENT) == 0);
   assert (pn_exp_module_ind (NULL, NULL, 0, 1, PNET_MOD_DAP_IDENT) == -1);

   assert (
      pn_exp_submodule_ind (
         NULL,
         NULL,
         0,
         PNET_SLOT_DAP_IDENT,
         PNET_SUBSLOT_DAP_INTERFACE_1_PORT_4_IDENT,
         PNET_MOD_DAP_IDENT,
         PNET_SUBMOD_DAP_INTERFACE_1_PORT_4_IDENT,
         &exp_data) == 0);
   assert (
      pn_exp_submodule_ind (
         NULL,
         NULL,
         0,
         PNET_SLOT_DAP_IDENT,
         0x9000,
         PNET_MOD_DAP_IDENT,
         PNET_SUBMOD_DAP_INTERFACE_1_PORT_4_IDENT,
         &exp_data) == -1);

   assert (pn_reset_ind (NULL, NULL, false, 2) == 0);
   assert (pn_signal_led_ind (NULL, NULL, true) == 0);

   return 0;
}
