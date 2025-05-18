#include "contiki.h"
#include "coap-engine.h"
#include "dev/leds.h"
#include <stdio.h>
#include "../global_variables/glob_var.h"
//extern int shutdown_flag;

static void res_post_shutdown_handler(coap_message_t *request, coap_message_t *response,
                                      uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  shutdown_flag = 1;
  leds_off(LEDS_ALL);
  printf("[res-shutdown] Nodo spento.\n");
  const char *msg = "Shutdown OK";
  coap_set_payload(response, msg, strlen(msg));
}

RESOURCE(res_shutdown,
         "title=\"Shutdown\";rt=\"Control\"",
         NULL,
         res_post_shutdown_handler,
         NULL,
         NULL);
