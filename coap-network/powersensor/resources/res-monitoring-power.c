#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include <string.h>
/*----------------------------------------- ancora da modificare -----------------------------------------*/
extern float power_samples[10];
extern int count;

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset);

RESOURCE(res_monitoring_power,
         "title=\"Power Monitoring\"",
         res_get_handler,
         NULL,
         NULL,
         NULL);

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  char msg[64];
  snprintf(msg, sizeof(msg), "{\"power\": %.2f}", power_samples[(count + 9) % 10]); // ultimo valore
  memcpy(buffer, msg, strlen(msg));
  coap_set_payload(response, buffer, strlen(msg));
}

