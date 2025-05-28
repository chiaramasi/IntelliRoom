#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include <string.h>
#include "../global_variables/glob_var.h"
/*----------------------------------------- ancora da modificare -----------------------------------------*/

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset);
static void res_event_handler(void);
EVENT_RESOURCE(res_monitoring_power,
         "title=\"Power Monitoring\";obs",
         res_get_handler,
         NULL,
         NULL,
         NULL,
         res_event_handler);

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  char msg[64];
  int index = (count + 3) % 4;  // se count è già stato incrementato
  float pwr = power_samples[index]; // ← o dove salvi la previsione

  int pwr_int = (int)pwr;
  int pwr_dec = (int)(pwr * 100) % 100;
  snprintf(msg, sizeof(msg), "{\"power\": %d.%02d}", pwr_int, pwr_dec);
  // Se vuoi includere anche ora e giorno:

  //snprintf(msg, sizeof(msg), "{\"power\": %.2f}", power_samples[(count + 9) % 10]); // ultimo valore
  coap_set_header_content_format(response, APPLICATION_JSON);
  memcpy(buffer, msg, strlen(msg));
  coap_set_payload(response, buffer, strlen(msg));
}

static void res_event_handler(void)
{
  coap_notify_observers(&res_monitoring_power);
}

