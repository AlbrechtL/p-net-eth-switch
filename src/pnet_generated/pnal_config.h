#ifndef PNAL_CONFIG_H
#define PNAL_CONFIG_H

#include <stdint.h>

typedef struct pnal_cfg
{
   struct
   {
      uint32_t prio;
      uint32_t stack_size;
   } bg_worker_thread;
} pnal_cfg_t;

#endif /* PNAL_CONFIG_H */
