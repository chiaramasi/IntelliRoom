// -----------------------------
// File: res-threshold-power.c
// -----------------------------
#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include "../global_variables/glob_var.h"
extern float *get_threshold_power_ptr();

static void res_power_get(coap_message_t *request, coap_message_t *response,
                          uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  int len = snprintf((char *)buffer, preferred_size,
                     "Power threshold: %.2f", *get_threshold_power_ptr());
  coap_set_header_content_format(response, TEXT_PLAIN);
  coap_set_payload(response, buffer, len);
}

static void res_power_post(coap_message_t *request, coap_message_t *response,
                           uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  const uint8_t *payload = NULL;
  int len = coap_get_payload(request, &payload);
  float nuova;
  if (len > 0 && sscanf((const char *)payload, "%f", &nuova) == 1) {
    *get_threshold_power_ptr() = nuova;
    printf("[res-threshold-power] Soglia aggiornata a: %.2f\n", nuova);
    coap_set_status_code(response, CHANGED_2_04);
  } else {
    coap_set_status_code(response, BAD_REQUEST_4_00);
  }
}

RESOURCE(res_threshold_power,
         "title=\"Power Threshold\";rt=\"Control\"",
         res_power_get,
         res_power_post,
         NULL,
         NULL);