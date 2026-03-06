#include "pn_app.h"
#include "pn_ids.h"

#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static volatile sig_atomic_t running = 1;

static void on_signal (int sig)
{
   (void)sig;
   running = 0;
}

static void sleep_us (uint32_t us)
{
   struct timespec ts = {
      .tv_sec = us / 1000000U,
      .tv_nsec = (long)(us % 1000000U) * 1000L,
   };
   (void)nanosleep (&ts, NULL);
}

int main (int argc, char * argv[])
{
   const char * interface_name = "eth0";
   pn_app_t app = {0};

   if (argc > 1)
   {
      interface_name = argv[1];
   }

   signal (SIGINT, on_signal);
   signal (SIGTERM, on_signal);

   if (pn_app_init (&app, interface_name, PN_DEFAULT_NUM_PORTS) != 0)
   {
      fprintf (stderr, "Failed to initialize PROFINET endpoint\n");
      return EXIT_FAILURE;
   }

   pn_app_show (&app);
   printf (
      "Running PROFINET discovery endpoint on %s. Ctrl+C to stop.\n",
      interface_name);

   while (running)
   {
      pn_app_periodic (&app);
      sleep_us (app.tick_us);
   }

   return EXIT_SUCCESS;
}
