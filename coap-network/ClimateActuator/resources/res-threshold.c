#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include "../global_variables/glob_var.h"
//extern float threshold_temp;

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  int t_int = (int)(threshold_temp * 100); // Convert to integer representation
  int len = snprintf((char *)buffer, preferred_size,
                     "%d", t_int);
  coap_set_header_content_format(response, TEXT_PLAIN);
  coap_set_payload(response, buffer, len);
}

static void res_post_handler(coap_message_t *request, coap_message_t *response,
                             uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  const uint8_t *payload = NULL;
  int len = coap_get_payload(request, &payload);
  int intero;
  if (len > 0 && sscanf((const char *)payload, "%d", &intero) == 1) {
    threshold_temp = intero / 100.0f; // Convert to float for the threshold
    printf("[res-threshold-temp] Soglia aggiornata a: %.2f (da intero: %d)\n", threshold_temp, intero);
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

