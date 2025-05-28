#include "contiki.h"
#include "coap-engine.h"
#include "sys/log.h"
#include <stdlib.h>
#include <stdio.h>
#include "random.h"
#include "contiki-net.h"
#include <string.h>
#include "sys/etimer.h"
#include "os/dev/button-hal.h"
#include "coap-blocking-api.h"
#include "global_variables/glob_var.h"      // Variabili condivise

/*-------------------------------da aggiungere registrazione---------------------------------*/

#define LOG_MODULE "PowerSensor"
#define LOG_LEVEL LOG_LEVEL_INFO
#define SERVER_EP "coap://[fd00::1]:5683"
#define NODE_NAME_JSON "{\"name\":\"powerSensor\",\"type\":\"sensor\",\"status\":\"active\"}"
#define MAX_REGISTRATION_RETRY 3

//risorse esterne
extern coap_resource_t res_predict_power; //osservabile
extern coap_resource_t res_monitoring_power;

void init_power_samples() {
  for(int i = 0; i < 4; i++) {
    power_samples[i] = (float)(rand() % 2501) / 100.0 + 20.0; //da 20.00 a 45.00 Wh

  }
}

PROCESS(power_sensor_process, "Power Sensor");
AUTOSTART_PROCESSES(&power_sensor_process);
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
    LOG_INFO("Registrazione powersensor riuscita!\n");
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


PROCESS_THREAD(power_sensor_process, ev, data)
{
   static int pressed = 0;

  PROCESS_BEGIN();

  LOG_INFO("powerSensor Node avviato. Attendere pressione bottone...\n");

//#if PLATFORM_SUPPORTS_BUTTON_HAL
  //button_hal_button_t *btn = button_hal_get_by_index(0);
//#endif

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
    init_power_samples(); // Inizializza i campioni di potenza per previsione iniziale
    //coap_engine_init();
    //attivo le risorse
    coap_activate_resource(&res_predict_power, "predict-power");
    coap_activate_resource(&res_monitoring_power, "monitoring");
    // manca monitoring

    etimer_set(&sample_timer, CLOCK_SECOND * 60);      // Generazione campione ogni 1m
    etimer_set(&inference_timer, CLOCK_SECOND * 120);   // Inferenza ML ogni 2m

    while(1) {
      PROCESS_WAIT_EVENT();

      // Generazione valori ogni 10 secondi
      if(etimer_expired(&sample_timer)) {
        //generazione campione casuale
        power_samples[count] = (float)(rand() % 2501) / 100.0 + 20.0;

      
        hour = (float)(rand() % 24); // ora
        weekday = (float)(rand() % 7);  // giorno

        int power_int = (int) power_samples[count];
        int power_dec = (int)(power_samples[count] * 100) % 100;
        LOG_INFO("Valori generati: %d.%02d Wh\n", power_int, power_dec);

        //LOG_INFO("Valori generati: %.2f Wh  [H: %.0f, D: %.0f]\n", power_samples[count],hour, weekday);
        count = (count + 1) % 4; // buffer circolare
        res_monitoring_power.trigger();
        etimer_reset(&sample_timer);
      }

      // Trigger risorsa
      if(etimer_expired(&inference_timer)) {
        LOG_INFO("timer infrence scaduto\n");
        res_predict_power.trigger();
        etimer_reset(&inference_timer);
      }
    }
  }
  
  PROCESS_END();
}
