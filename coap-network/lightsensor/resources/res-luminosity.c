// File: lightSensor/resources/res-luminosity.c

#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include <string.h>

extern float current_lux;

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset);
static void res_event_handler(void);

EVENT_RESOURCE(res_luminosity,
         "title=\"Luminosity\";rt=\"lux\"",
         res_get_handler,
         NULL,
         NULL,
         NULL,
         res_event_handler);

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset) {
  int length = snprintf((char *)buffer, preferred_size, "%.1f", current_lux);
  coap_set_header_content_format(response, TEXT_PLAIN);
  coap_set_payload(response, buffer, length);
}

static void res_event_handler(void) {
  coap_notify_observers(&res_luminosity);
}