#ifndef PNAL_SYS_H
#define PNAL_SYS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct pnal_buf
{
   uint8_t * payload;
   uint16_t len;
   uint16_t capacity;
   uint8_t * frame_start;
} pnal_buf_t;

#endif /* PNAL_SYS_H */
