// -----------------------------
// File: res-threshold-lux.c
// -----------------------------
#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include "../global_variables/glob_var.h"
//extern float *get_threshold_lux_ptr();

static void res_lux_get(coap_message_t *request, coap_message_t *response,
                        uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  int len = snprintf((char *)buffer, preferred_size,
                     "Lux threshold: %.2f", threshold_lux);
  coap_set_header_content_format(response, TEXT_PLAIN);
  coap_set_payload(response, buffer, len);
}

static void res_lux_post(coap_message_t *request, coap_message_t *response,
                         uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  const uint8_t *payload = NULL;
  int len = coap_get_payload(request, &payload);
  int intero;
  if (len > 0 && sscanf((const char *)payload, "%d", &intero) == 1) {
    threshold_lux = intero / 100.0f; // Convert to float for the threshold
    printf("[res-threshold-lux] Soglia aggiornata a: %.2f (da intero: %d)\n", threshold_lux, intero);
    coap_set_status_code(response, CHANGED_2_04);
  } else {
    coap_set_status_code(response, BAD_REQUEST_4_00);
  }
}

RESOURCE(res_threshold_lux,
         "title=\"Lux Threshold\";rt=\"Control\"",
         res_lux_get,
         res_lux_post,
         NULL,
         NULL);
