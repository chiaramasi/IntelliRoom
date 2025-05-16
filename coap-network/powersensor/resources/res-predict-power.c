#include "contiki.h"
#include "contiki-net.h"
#include "coap-engine.h"
#include "sys/log.h"
#include <stdio.h>
#include <string.h>
#include "machine-learning/power-prediction.h"
#include "global_variables/glob_var.h" //per memorizzare i campioni generati
#include <stdlib.h> 

#define LOG_MODULE "res_predict_power"
#define LOG_LEVEL LOG_LEVEL_INFO


static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset);
static void res_event_handler(void);

EVENT_RESOURCE(res_predict_power,
               "title=\"Power Prediction\";obs",
               res_get_handler,
               NULL,
               NULL,
               NULL,
               res_event_handler);

static void res_get_handler(coap_message_t *request, coap_message_t *response,
                            uint8_t *buffer, uint16_t preferred_size, int32_t *offset)
{
  char msg[64]; // Buffer locale per il messaggio
  int len;
  LOG_INFO("sto per predire\n");


  //if (power_samples[0] != 0 || power_samples[1] != 0 || power_samples[2] != 0 || power_samples[3] != 0) {
    //prendo i campioni dal meno al piu recente 
    float input[4];
    for (int i = 0; i < 4; i++) {
      input[i] = power_samples[(count + 3 - i + 4) % 4]; // buffer circolare che rispetta l'ordine degli inserimenti del modello
    }

    float prediction = predict_consumption(input, hour, weekday);
    LOG_INFO("Power prediction: %.2f Wh\n", prediction);

    // Prepara il payload della risposta
    len = snprintf(msg, sizeof(msg), "{\"prediction\": %.2f}", prediction);
    if (len < 0 || len >= sizeof(msg)) {
      LOG_ERR("Message truncated or error occurred\n");
      coap_set_status_code(response, INTERNAL_SERVER_ERROR_5_00);
      return;
    }



  // Verifica che il messaggio non superi il buffer
    if (len > preferred_size) {
      LOG_ERR("Message too large for buffer\n");
      coap_set_status_code(response, REQUEST_ENTITY_TOO_LARGE_4_13);
      return;
    }

    // Copia il messaggio nel buffer e imposta il payload
    memcpy(buffer, msg, len);
    coap_set_header_content_format(response, TEXT_PLAIN);
    coap_set_header_etag(response, (uint8_t *)&len, 1);
    coap_set_payload(response, (uint8_t *)buffer, len);
    LOG_INFO("teoricamente ho inviato predizione");


  /*} else { // Se i campioni di potenza sono vuoti
    LOG_ERR("Power samples error\n");
    const char *error_msg = "Power samples missing";
    len = strlen(error_msg);

    if (len > preferred_size) {
      LOG_ERR("Error message too large for buffer\n");
      coap_set_status_code(response, INTERNAL_SERVER_ERROR_5_00);
      return;
    }

    memcpy(buffer, error_msg, len);

    coap_set_header_content_format(response, TEXT_PLAIN);
    coap_set_header_etag(response, (uint8_t *)&len, 1);
    coap_set_payload(response, (uint8_t *)buffer, len);
   
  }*/



  
}





static void res_event_handler(void){
  LOG_INFO("Trigger res_predict_power attivato\n");

    coap_notify_observers(&res_predict_power);
  }


