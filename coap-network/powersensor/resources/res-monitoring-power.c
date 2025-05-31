#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include <string.h>
#include "../global_variables/glob_var.h"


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
  int index = (count + 3) % 4; 
  float pwr = power_samples[index]; 

  int pwrm = (int)(pwr * 100);
  snprintf(msg, sizeof(msg), "{\"power\": %d}", pwrm);

 
  coap_set_header_content_format(response, APPLICATION_JSON);
  memcpy(buffer, msg, strlen(msg));
  coap_set_payload(response, buffer, strlen(msg));
}

static void res_event_handler(void)
{
  coap_notify_observers(&res_monitoring_power);
}

