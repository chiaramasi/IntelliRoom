// File: lightSensor/resources/res-luminosity.c

#include "contiki.h"
#include "contiki-net.h"
#include "sys/log.h"
#include "coap-engine.h"
#include <stdio.h>
#include <string.h>
#include "../global_variables/glob_var.h"
#include <stdlib.h> 
#include "sys/clock.h"
//extern float current_lux;

#define LOG_MODULE "res_luminosity"
#define LOG_LEVEL LOG_LEVEL_INFO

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

  printf("GET handler luminosity chiamato\n");
  int lux_int = (int) (current_lux*100);

  int length = snprintf((char *)buffer, preferred_size, "{\"prediction\": %d}", lux_int);

  //controlli per sicurezza aggiuntiva
  if (length < 0) {
    LOG_ERR("Errore in snprintf (current_lux)\n");
    coap_set_status_code(response, INTERNAL_SERVER_ERROR_5_00);
    return;
  }
  
  if (length >= preferred_size) {
    LOG_WARN("Output troncato: %.1f troppo lungo per il buffer (%d)\n", current_lux, preferred_size);
    length = preferred_size - 1; // prevenzione overflow
  }


  coap_set_header_content_format(response, APPLICATION_JSON);
  coap_set_payload(response, buffer, length);
  
}

static void res_event_handler(void) {
  LOG_INFO("res_event_handler light chiamato, notifico osservatori se ce ne sono\n");
  coap_notify_observers(&res_luminosity);
}