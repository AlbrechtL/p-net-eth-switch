#ifndef PN_CALLBACKS_H
#define PN_CALLBACKS_H

#include "pnet_api.h"

int pn_state_ind (pnet_t * net, void * arg, uint32_t arep, pnet_event_values_t state);
int pn_connect_ind (pnet_t * net, void * arg, uint32_t arep, pnet_result_t * p_result);
int pn_release_ind (pnet_t * net, void * arg, uint32_t arep, pnet_result_t * p_result);
int pn_dcontrol_ind (
   pnet_t * net,
   void * arg,
   uint32_t arep,
   pnet_control_command_t control_command,
   pnet_result_t * p_result);
int pn_exp_module_ind (
   pnet_t * net,
   void * arg,
   uint32_t api,
   uint16_t slot,
   uint32_t module_ident);
int pn_exp_submodule_ind (
   pnet_t * net,
   void * arg,
   uint32_t api,
   uint16_t slot,
   uint16_t subslot,
   uint32_t module_ident,
   uint32_t submodule_ident,
   const pnet_data_cfg_t * p_exp_data);

int pn_reset_ind (
   pnet_t * net,
   void * arg,
   bool should_reset_application,
   uint16_t reset_mode);

int pn_signal_led_ind (pnet_t * net, void * arg, bool led_state);

#endif /* PN_CALLBACKS_H */
