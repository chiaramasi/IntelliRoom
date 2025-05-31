#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include <string.h>
#include "glob_var.h"  // Esempio: se current_lux è lì


static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset);
static void res_event_handler(void);

EVENT_RESOURCE(res_monitoring_lux,
         "title=\"Lux Monitoring\";obs",
         res_get_handler,
         NULL,
         NULL,
         NULL,
         res_event_handler);

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  int lux = (int)(current_lux * 100);
  int len = snprintf((char *)buffer, preferred_size, "{\"lux\": %d}", lux);
  coap_set_header_content_format(response, APPLICATION_JSON);
  coap_set_payload(response, buffer, len);
}

static void res_event_handler(void)
{
  coap_notify_observers(&res_monitoring_lux);
}
