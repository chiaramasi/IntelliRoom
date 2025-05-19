// -----------------------------
// File: res-shutdown.c
// -----------------------------
#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include "dev/leds.h"
#include "../global_variables/glob_var.h"
extern int *get_shutdown_flag_ptr();

static void res_shutdown_handler(coap_message_t *request, coap_message_t *response,
                                 uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  *get_shutdown_flag_ptr() = 1;
  leds_off(LEDS_ALL);
  printf("[res-shutdown] Nodo spento.\n");
  const char *msg = "Shutdown OK";
  coap_set_payload(response, msg, strlen(msg));
}

RESOURCE(res_shutdown,
         "title=\"Shutdown\";rt=\"Control\"",
         NULL,
         res_shutdown_handler,
         NULL,
         NULL);
