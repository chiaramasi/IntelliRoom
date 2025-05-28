#include "contiki.h"
#include "contiki-net.h"
#include "coap-engine.h"
#include "sys/log.h"
#include <stdio.h>
#include <string.h>
#include "machine-learning/power-prediction.h"
#include "../global_variables/glob_var.h" //per memorizzare i campioni generati
#include <stdlib.h> 
#include "sys/clock.h"

#define LOG_MODULE "res_predict_power"
#define LOG_LEVEL LOG_LEVEL_INFO

//clock_time_t start_time, end_time;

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
  LOG_INFO("get handler power chiamato\n");

    //prendo i campioni dal meno al piu recente 
    float input[4];
    for (int i = 0; i < 4; i++) {
      input[i] = power_samples[(count + 3 - i + 4) % 4]; // buffer circolare che rispetta l'ordine degli inserimenti del modello
    }

    //start_time = clock_time();
    float prediction = predict_consumption(input, hour, weekday);
    //end_time = clock_time();
    int prediction_int= (int)(prediction * 100); // Conversione in fixed-point (esempio: 27.35 → 2735)


   // LOG_INFO("Tempo di esecuzione predizione: %lu ticks\n", (unsigned long)(end_time - start_time));
    //LOG_INFO("Tempo in secondi: %lu s\n", (unsigned long)(end_time - start_time) / CLOCK_SECOND);

    LOG_INFO("Previsione consumo effettuata\n");
    LOG_INFO("Previsione Intera: %d\n", prediction_int);
    LOG_INFO("Power prediction: %.2f Wh\n", prediction);

    

    // Prepara il payload della risposta
    len = snprintf(msg, sizeof(msg), "%d", prediction_int);

    /*
    // Conversione del valore in fixed-point (evita i float nei payload)
    int pred_int = (int)(prediction * 100);  // esempio: 27.35 → 2735

    // Creazione payload JSON
    len = snprintf(msg, sizeof(msg), "{\"power\": %d}", pred_int);

    */
  /*  
    //NUOVO
    int power_int = (int)prediction;
    int power_dec = (int)(prediction * 100) % 100;

    len = snprintf(msg, sizeof(msg), "{\"power\": %d.%02d}", power_int, power_dec);
*/
    //eventuale gestione errori:
    // Controlla se la lunghezza del messaggio è valida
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
    coap_set_header_content_format(response, APPLICATION_JSON);
    coap_set_header_etag(response, (uint8_t *)&len, 1);
    coap_set_payload(response, (uint8_t *)buffer, len);
    LOG_INFO("teoricamente ho inviato predizione, get handler terminato\n");
}

static void res_event_handler(void){
  LOG_INFO("res_event_handler power chiamato, notifico osservatori se ce ne sono\n");

    coap_notify_observers(&res_predict_power);
  }


