#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include <string.h>
#include "global_variables/glob_var.h" //per memorizzare i campioni generati
/*----------------------------------------- ancora da modificare -----------------------------------------*/
extern float power_samples[10];
extern int count;

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset);

RESOURCE(res_monitoring_temp,
         "title=\"temp Monitoring\"",
         res_get_handler,
         NULL,
         NULL,
         NULL);

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  char msg[64];
  snprintf(msg, sizeof(msg), "{\"temp\": %.2f}", temp_samples[(count + 9) % 10]); // ultimo valore
  memcpy(buffer, msg, strlen(msg));
  coap_set_payload(response, buffer, strlen(msg));
}

