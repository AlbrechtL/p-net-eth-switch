#include "pn_callbacks.h"

#include <stdio.h>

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
