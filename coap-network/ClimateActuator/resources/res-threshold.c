#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include "../global_variables/glob_var.h"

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

  if (len > 0 && len < 64) {
    char temp_buf[64];
    memcpy(temp_buf, payload, len);
    temp_buf[len] = '\0';
 
    int intero;
    if (sscanf(temp_buf, "%d", &intero) == 1) {
      threshold_temp = intero / 100.0f;
      printf("[res-threshold-temp] Soglia aggiornata con successo\n");
      coap_set_status_code(response, CHANGED_2_04);
    } else {
      printf("[res-threshold-temp] Payload non valido\n");
      coap_set_status_code(response, BAD_REQUEST_4_00);
    }
  } else {
    printf("[res-threshold-temp] Lunghezza payload non valida: %d\n", len);
    coap_set_status_code(response, BAD_REQUEST_4_00);
  }
}

RESOURCE(res_threshold_temp,
         "title=\"Threshold Temp\";rt=\"Control\"",
         res_get_handler,
         res_post_handler,
         NULL,
         NULL);

