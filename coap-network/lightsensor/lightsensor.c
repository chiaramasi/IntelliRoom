
// *************** SENSOR.C ******************//
// File: lightSensor/sensor.c

#include "contiki.h"
#include "coap-engine.h"
#include "random.h"
#include "sys/log.h"
#include "os/dev/leds.h"
//#include "global_variable/global_variables.h"
#include "os/dev/button-hal.h"
#include "coap-blocking-api.h"
#include <string.h>
#include "global_variables/glob_var.h" 
#include "sys/etimer.h"

#define LOG_MODULE "lightSensor"
#define LOG_LEVEL LOG_LEVEL_APP

#define SERVER_EP "coap://[fd00::1]:5683"
#define NODE_NAME_JSON "{\"name\":\"lightsensor\",\"type\":\"sensor\",\"status\":\"active\"}"
#define MAX_REGISTRATION_RETRY 3

//extern coap_resource_t res_luminosity;
extern coap_resource_t res_monitoring_lux;

PROCESS(light_sensor_process, "Light Sensor Node");
AUTOSTART_PROCESSES(&light_sensor_process);

static struct etimer sample_timer;
static struct etimer sleep_timer;
static int shutdown = 0;
//float current_lux = 0;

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
    LOG_INFO("Registrazione lightsensor riuscita!\n");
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

PROCESS_THREAD(light_sensor_process, ev, data)
{
  static int pressed = 0;

  PROCESS_BEGIN();

  LOG_INFO("Light Sensor Node avviato. Attendere pressione bottone...\n");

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

  if(registered) {
    LOG_INFO("Attivazione risorse\n");
    coap_activate_resource(&res_luminosity, "luminosity");
    coap_activate_resource(&res_monitoring_lux, "monitoring");
    LOG_INFO("Risorse attivate\n");

    etimer_set(&sample_timer, CLOCK_SECOND * 20);
    //inizializzo variabile current lux
    current_lux = 100 + (random_rand() % 900); // tra 100 e 1000

    while(1) {
      PROCESS_WAIT_EVENT();

      if (shutdown == 1) {
        LOG_INFO("Shutdown ricevuto. Terminazione processo.\n");
        process_exit(&light_sensor_process);
        PROCESS_EXIT();
      }

      if (etimer_expired(&sample_timer)) {
        current_lux = 100 + (random_rand() % 900); // tra 100 e 1000
        int lux_int = (int) current_lux;
        int lux_dec = (int)(current_lux * 100) % 100;

        LOG_INFO("Current luminosity: %d.%02d lux\n", lux_int, lux_dec);
        //res_luminosity.trigger();
        res_monitoring_lux.trigger();
        etimer_reset(&sample_timer);
      }
    }
  }

  PROCESS_END();
}
