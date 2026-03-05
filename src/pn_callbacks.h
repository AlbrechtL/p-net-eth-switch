#ifndef PN_CALLBACKS_H
#define PN_CALLBACKS_H

#include "pnet_api.h"

int pn_reset_ind (
   pnet_t * net,
   void * arg,
   bool should_reset_application,
   uint16_t reset_mode);

int pn_signal_led_ind (pnet_t * net, void * arg, bool led_state);

#endif /* PN_CALLBACKS_H */
