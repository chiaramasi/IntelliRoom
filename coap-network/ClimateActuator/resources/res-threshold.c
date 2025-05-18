#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include "../global_variables/glob_var.h"
//extern float threshold_temp;

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  int len = snprintf((char *)buffer, preferred_size,
                     "Threshold: %.2f", threshold_temp);
  coap_set_header_content_format(response, TEXT_PLAIN);
  coap_set_payload(response, buffer, len);
}

static void res_post_handler(coap_message_t *request, coap_message_t *response,
                             uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  const uint8_t *payload = NULL;
  int len = coap_get_payload(request, &payload);
  float nuova_soglia;

  if (len > 0 && sscanf((const char *)payload, "%f", &nuova_soglia) == 1) {
    threshold_temp = nuova_soglia;
    printf("[res-threshold-temp] Soglia aggiornata: %.2f\n", threshold_temp);
    coap_set_status_code(response, CHANGED_2_04);
  } else {
    coap_set_status_code(response, BAD_REQUEST_4_00);
  }
}

RESOURCE(res_threshold_temp,
         "title=\"Threshold Temp\";rt=\"Control\"",
         res_get_handler,
         res_post_handler,
         NULL,
         NULL);

