// File: lightSensor/resources/res-shutdown.c

#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include <string.h>

extern int shutdown;

/* Handler for GET request on /shutdown */
static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset);

RESOURCE(res_shutdown,
         "title=\"Shutdown\";rt=\"Control\"",
         res_get_handler,
         NULL,
         NULL,
         NULL);

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset) {

  printf("Shutdown request received via /shutdown\n");
  shutdown = 1;

  const char *msg = "Node shutting down.";
  memcpy(buffer, msg, strlen(msg));
  coap_set_header_content_format(response, TEXT_PLAIN);
  coap_set_payload(response, buffer, strlen(msg));
}
