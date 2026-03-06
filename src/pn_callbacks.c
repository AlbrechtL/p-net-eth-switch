#include "pn_callbacks.h"

#include <stdio.h>
#include <string.h>

static const char * pn_event_to_string (pnet_event_values_t state)
{
   switch (state)
   {
   case PNET_EVENT_ABORT:
      return "ABORT";
   case PNET_EVENT_STARTUP:
      return "STARTUP";
   case PNET_EVENT_PRMEND:
      return "PRMEND";
   case PNET_EVENT_APPLRDY:
      return "APPLRDY";
   case PNET_EVENT_DATA:
      return "DATA";
   default:
      return "UNKNOWN";
   }
}

int pn_state_ind (pnet_t * net, void * arg, uint32_t arep, pnet_event_values_t state)
{
   (void)arg;

   printf ("[p-net] state indication: arep=%u event=%s\n", arep, pn_event_to_string (state));

   if (state == PNET_EVENT_PRMEND)
   {
      if (pnet_application_ready (net, arep) != 0)
      {
         fprintf (stderr, "[p-net] failed to set application-ready for arep=%u\n", arep);
      }
   }

   return 0;
}

int pn_connect_ind (pnet_t * net, void * arg, uint32_t arep, pnet_result_t * p_result)
{
   (void)net;
   (void)arg;

   if (p_result != NULL)
   {
      memset (p_result, 0, sizeof (*p_result));
   }

   printf ("[p-net] connect indication: arep=%u\n", arep);
   return 0;
}

int pn_release_ind (pnet_t * net, void * arg, uint32_t arep, pnet_result_t * p_result)
{
   (void)net;
   (void)arg;

   if (p_result != NULL)
   {
      memset (p_result, 0, sizeof (*p_result));
   }

   printf ("[p-net] release indication: arep=%u\n", arep);
   return 0;
}

int pn_dcontrol_ind (
   pnet_t * net,
   void * arg,
   uint32_t arep,
   pnet_control_command_t control_command,
   pnet_result_t * p_result)
{
   (void)net;
   (void)arg;

   if (p_result != NULL)
   {
      memset (p_result, 0, sizeof (*p_result));
   }

   printf ("[p-net] dcontrol indication: arep=%u command=%u\n", arep, (unsigned)control_command);
   return 0;
}

int pn_exp_module_ind (
   pnet_t * net,
   void * arg,
   uint32_t api,
   uint16_t slot,
   uint32_t module_ident)
{
   (void)net;
   (void)arg;

   if (api == 0 && slot == PNET_SLOT_DAP_IDENT && module_ident == PNET_MOD_DAP_IDENT)
   {
      printf ("[p-net] expected module accepted: api=%u slot=%u ident=0x%08x\n", api, slot, module_ident);
      return 0;
   }

   fprintf (
      stderr,
      "[p-net] expected module rejected: api=%u slot=%u ident=0x%08x\n",
      api,
      slot,
      module_ident);
   return -1;
}

int pn_exp_submodule_ind (
   pnet_t * net,
   void * arg,
   uint32_t api,
   uint16_t slot,
   uint16_t subslot,
   uint32_t module_ident,
   uint32_t submodule_ident,
   const pnet_data_cfg_t * p_exp_data)
{
   bool accepted = false;

   (void)net;
   (void)arg;
   (void)p_exp_data;

   if (api == 0 && slot == PNET_SLOT_DAP_IDENT && module_ident == PNET_MOD_DAP_IDENT)
   {
      if (
         (subslot == PNET_SUBSLOT_DAP_IDENT && submodule_ident == PNET_SUBMOD_DAP_IDENT) ||
         (subslot == PNET_SUBSLOT_DAP_INTERFACE_1_IDENT &&
          submodule_ident == PNET_SUBMOD_DAP_INTERFACE_1_IDENT) ||
         (subslot == PNET_SUBSLOT_DAP_INTERFACE_1_PORT_1_IDENT &&
          submodule_ident == PNET_SUBMOD_DAP_INTERFACE_1_PORT_1_IDENT) ||
         (subslot == PNET_SUBSLOT_DAP_INTERFACE_1_PORT_2_IDENT &&
          submodule_ident == PNET_SUBMOD_DAP_INTERFACE_1_PORT_2_IDENT) ||
         (subslot == PNET_SUBSLOT_DAP_INTERFACE_1_PORT_3_IDENT &&
          submodule_ident == PNET_SUBMOD_DAP_INTERFACE_1_PORT_3_IDENT) ||
         (subslot == PNET_SUBSLOT_DAP_INTERFACE_1_PORT_4_IDENT &&
          submodule_ident == PNET_SUBMOD_DAP_INTERFACE_1_PORT_4_IDENT))
      {
         accepted = true;
      }
   }

   if (accepted)
   {
      printf (
         "[p-net] expected submodule accepted: api=%u slot=%u subslot=0x%04x ident=0x%08x\n",
         api,
         slot,
         subslot,
         submodule_ident);
      return 0;
   }

   fprintf (
      stderr,
      "[p-net] expected submodule rejected: api=%u slot=%u subslot=0x%04x module=0x%08x submodule=0x%08x\n",
      api,
      slot,
      subslot,
      module_ident,
      submodule_ident);
   return -1;
}

int pn_reset_ind (
   pnet_t * net,
   void * arg,
   bool should_reset_application,
   uint16_t reset_mode)
{
   (void)net;
   (void)arg;

   printf (
      "[p-net] reset indication: should_reset_application=%s mode=%u\n",
      should_reset_application ? "true" : "false",
      reset_mode);

   return 0;
}

int pn_signal_led_ind (pnet_t * net, void * arg, bool led_state)
{
   (void)net;
   (void)arg;

   printf ("[p-net] signal LED: %s\n", led_state ? "ON" : "OFF");

   return 0;
}
