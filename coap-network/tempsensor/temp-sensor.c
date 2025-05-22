#include "contiki.h"
#include "coap-engine.h"
#include "sys/log.h"
#include <stdlib.h>
#include <stdio.h>
#include "random.h"
#include "contiki-net.h"
#include <string.h>
#include "os/dev/button-hal.h"
#include "coap-blocking-api.h"
#include "sys/etimer.h"
#include "global_variables/glob_var.h"      // Variabili condivise

/*-------------------------------da aggiungere registrazione---------------------------------*/

#define LOG_MODULE "tempSensor"
#define LOG_LEVEL LOG_LEVEL_INFO
#define SERVER_EP "coap://[fd00::1]:5683"
#define NODE_NAME_JSON "{\"name\":\"temp-Sensor\",\"type\":\"sensor\",\"status\":\"active\"}"
#define MAX_REGISTRATION_RETRY 3

//risorse esterne
extern coap_resource_t res_predict_temp; //osservabile
//extern coap_resource_t res_monitoring_temp; TODO: da attivare, non ho ancora inserito i temp alposto di consumption
void init_temp_samples() {
  for(int i = 0; i < 4; i++) {
    temp_samples[i] = (float)(rand() % 301) / 10.0 + 10.0;  // da 10.0 a 40.0
  }
}

PROCESS(temp_sensor_process, "Temp Sensor");
AUTOSTART_PROCESSES(&temp_sensor_process);
//REG

static struct etimer sample_timer;
static struct etimer sleep_timer;
static struct etimer inference_timer; //per predizione

static coap_endpoint_t server_ep;
static coap_message_t request[1];
static int max_registration_retry = MAX_REGISTRATION_RETRY;
static char *service_registration_url = "/registrationSensor";
static int registered = 0;

/*Callback alla risposta della registrazione */
void client_chunk_handler(coap_message_t *response) {
  if(response == NULL) {
    LOG_ERR("Timeout durante la registrazione\n");
  } else if(response->code != CREATED_2_01) {
    LOG_ERR("Registrazione fallita. Codice: %d\n", response->code);
  } else {
    LOG_INFO("Registrazione tempsensor riuscita!\n");
    registered = 1;
    max_registration_retry = 0;
  }

  if(!registered) {
    max_registration_retry--;
    if(max_registration_retry == 0) {
      max_registration_retry = -1;
    }
  }
}

PROCESS_THREAD(temp_sensor_process, ev, data)
{
  static int pressed = 0;

  PROCESS_BEGIN();LOG_INFO("Light Sensor Node avviato. Attendere pressione bottone...\n");
  LOG_INFO("Temp Sensor Node avviato. Attendere pressione bottone...\n");
//#if PLATFORM_SUPPORTS_BUTTON_HAL
//button_hal_button_t *btn = button_hal_get_by_index(0);
//#endif

  // Attesa pressione bottone per iniziare registrazione
  while(ev != button_hal_press_event || pressed == 0) {
    pressed = 1;
    PROCESS_YIELD();
  }

  LOG_INFO("Bottone premuto! Inizio registrazione...\n");

  while(max_registration_retry != 0 && registered == 0) {
    coap_endpoint_parse(SERVER_EP, strlen(SERVER_EP), &server_ep);
    coap_init_message(request, COAP_TYPE_CON, COAP_POST, 0);
    coap_set_header_uri_path(request, service_registration_url);
    coap_set_payload(request, (uint8_t *)NODE_NAME_JSON, strlen(NODE_NAME_JSON));

    COAP_BLOCKING_REQUEST(&server_ep, request, client_chunk_handler);

    if(max_registration_retry == -1) {
      LOG_WARN("Attesa prima di riprovare la registrazione\n");
      etimer_set(&sleep_timer, 10 * CLOCK_SECOND);
      PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&sleep_timer));
      max_registration_retry = MAX_REGISTRATION_RETRY;
    }
  }

  if(registered){
    init_temp_samples(); // Inizializza i campioni di temperatura per prrevisione iniziale
    //coap_engine_init();
    //attivo le risorse
    coap_activate_resource(&res_predict_temp, "predict-temp");
    // manca monitoring

    etimer_set(&sample_timer, CLOCK_SECOND * 300);      // Generazione campione ogni 5m
    etimer_set(&inference_timer, CLOCK_SECOND * 600);   // Inferenza ML ogni 10m

    while(1) {
      PROCESS_WAIT_EVENT();

      // Generazione valori ogni 10 secondi
      if(etimer_expired(&sample_timer)) {
        //generazione campione casuale
        temp_samples[count] = (float)(rand() % 301) / 10.0 + 10.0;   // da 10.0 a 40.0 gradi celsius
      
        temp_ext = (float)(rand() % 301) / 10.0 + 10.0;   // da 10.0 a 40.0 gradi celsius
        humid_ext = (float)(rand() % 61) + 30.0;          // da 30.0 a 90.0 % di umidità

        LOG_INFO("Valori generati: T_int; %.2f C, T_ext: %.0f, H_ext: %.0f\n", temp_samples[count],temp_ext, humid_ext);
        count = (count + 1) % 4; // buffer circolare
        etimer_reset(&sample_timer);
      }


     // Trigger risorsa
      if(etimer_expired(&inference_timer)) {
        LOG_INFO("timer inference scaduto\n");
        res_predict_temp.trigger();
        etimer_reset(&inference_timer);
      }
   }

  }

  PROCESS_END();
}

