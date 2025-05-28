#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include <string.h>
#include "../global_variables/glob_var.h" //per memorizzare i campioni generati
/*----------------------------------------- ancora da modificare -----------------------------------------*/

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset);
static void res_event_handler(void);

EVENT_RESOURCE(res_monitoring_temp,
         "title=\"temp Monitoring\"",
         res_get_handler,
         NULL,
         NULL,
         NULL,
        res_event_handler);

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  printf("get handler monitoring temp chiamato\n");
  char msg[64];
  int index = (count +3)%4;
  float temp = temp_samples[index]; // ← o dove salvi la previsione
  // usa temp_ext e humid_ext da glob_var.h

  int temp_int = (int)(temp * 100);
  int temp_ext_int = (int)(temp_ext * 100);
  int humid_ext_int = (int)(humid_ext * 100);

  snprintf(msg, sizeof(msg),
  "{\"temp\": %d, \"temp_ext\": %d, \"humid_ext\": %d}",
  temp_int, temp_ext_int, humid_ext_int);

/* snprintf(msg, sizeof(msg),
           "{\"temp\": %.2f, \"temp_ext\": %.2f, \"humid_ext\": %.2f}",
           temp, temp_ext, humid_ext);*/

  coap_set_header_content_format(response, APPLICATION_JSON);
  memcpy(buffer, msg, strlen(msg));
  coap_set_payload(response, buffer, strlen(msg));
}
static void res_event_handler(void)
{
  //LOG_INFO("Event handler monitoring temp chiamato\n");
  coap_notify_observers(&res_monitoring_temp);
}

