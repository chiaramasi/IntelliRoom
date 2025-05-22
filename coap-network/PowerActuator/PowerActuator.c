// -----------------------------
// File: powerActuator.c
// -----------------------------
#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include <stdlib.h>
#include "sys/log.h"
#include <string.h>
#include <math.h>
#include "os/dev/button-hal.h"
#include "dev/leds.h"
#include "coap-blocking-api.h"
#include "global_variables/glob_var.h" 

#define SERVER_REGISTRATION_EP "coap://[fd00::1]:5683"     // dove registrarsi
#define SERVER_SENSOR_EP "coap://[fd00::202:2:2:2]:5683" // per osservare consumo
#define SERVER_SENSOR_EPL "coap://[fd00::203:3:3:3]:5683" // per osservare luminosità

#define LOG_MODULE "PowerActuator"
#define LOG_LEVEL LOG_LEVEL_APP

//#define SERVER_EP "coap://[fd00::1]:5683"
#define NODE_NAME_JSON "{\"name\":\"PowerActuator\",\"type\":\"actuator\",\"status\":\"ready\"}"
#define MAX_REGISTRATION_RETRY 3
//Risorse
extern coap_resource_t res_threshold_power;
extern coap_resource_t res_threshold_lux;
extern coap_resource_t res_shutdown;

//dichoarate come variabili globali
//static float threshold_power = 40.0;
//static float threshold_lux = 400.0;
//static int shutdown_flag = 0;

static int eco_mode_attivo = 0;
static int led_giallo_attivo = 0;
static float consumo_previsto = 0;
static float lux_attuale = 0;

static void aggiorna_stato_attuatore();
static void consumption_notification_handler(coap_observee_t *ep, void *notification, coap_notification_flag_t flag);
static void luminosity_notification_handler(coap_observee_t *ep, void *notification, coap_notification_flag_t flag);

PROCESS(power_actuator, "Power Actuator Process");
AUTOSTART_PROCESSES(&power_actuator);
//static struct etimer sample_timer;
static struct etimer sleep_timer;

static coap_endpoint_t server_ep;//consumo
static coap_message_t request[1];
static int max_registration_retry = MAX_REGISTRATION_RETRY;
static char *service_registration_url = "/registrationActuator";
static int registered = 0;

/*Callback alla risposta della registrazione */
void client_chunk_handler(coap_message_t *response) {
  if(response == NULL) {
    LOG_ERR("Timeout durante la registrazione\n");
  } else if(response->code != CREATED_2_01) {
    LOG_ERR("Registrazione fallita. Codice: %d\n", response->code);
  } else {
    LOG_INFO("Registrazione PowerActuator riuscita!\n");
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
PROCESS_THREAD(power_actuator, ev, data)
{

  static int pressed = 0;
  static coap_endpoint_t server_ep;//consumo
  static coap_endpoint_t server_ep1;//luminosita
  static coap_observee_t *obs_consumo;
  static coap_observee_t *obs_lux;

  PROCESS_BEGIN();

  LOG_INFO("PowerActuator Node avviato. Attendere pressione bottone...\n");


//#if PLATFORM_SUPPORTS_BUTTON_HAL
  //button_hal_button_t *btn = button_hal_get_by_index(0);
//#endif

  while(ev != button_hal_press_event || pressed == 0) {
    pressed = 1;
    PROCESS_YIELD();
  }

  coap_endpoint_parse(SERVER_SENSOR_EP, strlen(SERVER_EP), &server_ep);
  coap_endpoint_parse(SERVER_SENSOR_EPL, strlen(SERVER_EP), &server_epl);//luminosità

  LOG_INFO("Bottone premuto! Inizio registrazione...\n");

  while(max_registration_retry != 0 && registered == 0) {
    coap_endpoint_parse(SERVER_REGISTRATION_EP, strlen(SERVER_REGISTRATION_EP), &server_ep);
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
    static coap_observee_t *obs_consumo;
    //static coap_observee_t *obs_lux;  TODO: scommentare 
    //static coap_endpoint_t server_ep; // Endpoint del server per test su cooja
  
    printf("[powerActuator] Avvio processo.\n");
    coap_activate_resource(&res_threshold_power, "threshold-power");
    coap_activate_resource(&res_threshold_lux, "threshold-lux");
    coap_activate_resource(&res_shutdown, "shutdown");

    coap_endpoint_parse(SERVER_SENSOR_EP, strlen(SERVER_SENSOR_EP), &server_ep);

    printf("[powerActuator] Osservazione /predict-power\n");
    obs_consumo = coap_obs_request_registration( &server_ep, //(const uip_ipaddr_t *)NULL,UIP_HTONS(5683),
                                                "predict-power",
                                                consumption_notification_handler,
                                                NULL);

                                              
    coap_endpoint_parse(SERVER_SENSOR_EPL, strlen(SERVER_SENSOR_EPL), &server_ep);
    obs_lux = coap_obs_request_registration( &server_epl,    //(const uip_ipaddr_t *)NULL, UIP_HTONS(5683),
                                          "luminosity",
                                          luminosity_notification_handler,
                                          NULL);

  // per usare obs_consumo ed evitare warnings
  if(obs_consumo == NULL) {
      printf("[powerActuator] Errore registrazione risorsa consumo.\n");
    } else {
      printf("[powerActuator] Registrazione risorsa consumo avvenuta con successo.\n");
    }

    if(obs_lux == NULL) {
      printf("[powerActuator] Errore registrazione risorsa luminosità.\n");
    } else {
      printf("[powerActuator] Registrazione risorsa luminosità avvenuta con successo.\n");
    }


    while(1) {
      PROCESS_YIELD();
    }
    PROCESS_END();

}




static void aggiorna_stato_attuatore()
{
  if (shutdown_flag) {
    leds_off(LEDS_ALL);
    printf("[powerActuator] Shutdown attivo.\n");
    return;
  }

  // --- Controllo consumo ---
  if (consumo_previsto > threshold_power) {
    if (!eco_mode_attivo) {
      eco_mode_attivo = 1;
      printf("Eco-mode attivato (rosso).\n");
    } //else {
      //printf("Ancora consumo eccessivo.\n");
    //}
  } else {
    if (eco_mode_attivo) {
      eco_mode_attivo = 0;
      printf("Eco-mode disattivato, tutto ok.\n");
    } //else {
      //printf("Consumo nella norma.\n");
    //}
  }

  // --- Controllo luminosità ---
  if (lux_attuale > threshold_lux) {
    if (led_giallo_attivo) {
      led_giallo_attivo = 0;
      printf("Alta luminosità esterna: spegnimento luci (blu).\n");
    }
  } else {
    if (!led_giallo_attivo) {
      led_giallo_attivo = 1;
      printf("Bassa luminosità bassa: luci riattivate.\n");
    }
  }

  // --- Impostazione LED finale basata sullo stato ---
   // modifica per non far spegnera  ogni ciclo
  if (eco_mode_attivo) {
    leds_off(LEDS_GREEN);
    leds_on(LEDS_RED);
  } else {
    leds_off(LEDS_RED);
    leds_on(LEDS_GREEN);
  }

    // led per luce gialla
    //se giallo attivo, accendo luce gialla
  if(led_giallo_attivo){
    leds_single_on(0);
  }else{
    leds_single_off(0);
  }



}


static void consumption_notification_handler(coap_observee_t *ep, void *notification, coap_notification_flag_t flag)
{
  if(notification == NULL) {
    printf("[powerActuator] !!!!! CONSUMO nulla. Salto il payload.\n");
    return;
  }

  const uint8_t *payload = NULL;
  int len = coap_get_payload(notification, &payload);
  if (len > 0 && payload != NULL) {
    sscanf((const char *)payload, "%f", &consumo_previsto);
    printf("[powerActuator] Consumo ricevuto: %.2f Wh\n", consumo_previsto);
    aggiorna_stato_attuatore();
  }
}

static void luminosity_notification_handler(coap_observee_t *ep, void *notification, coap_notification_flag_t flag)
{

  if(notification == NULL) {
    printf("[powerActuator] !!!!! LUMINOSITà nulla. Salto il payload.\n");
    return;
  }
  const uint8_t *payload = NULL;
  int len = coap_get_payload(notification, &payload);
  if (len > 0 && payload != NULL) {
    sscanf((const char *)payload, "%f", &lux_attuale);
    printf("[powerActuator] Lux ricevuto: %.2f\n", lux_attuale);
    aggiorna_stato_attuatore();
  }
}

float *get_threshold_power_ptr() { return &threshold_power; }
float *get_threshold_lux_ptr() { return &threshold_lux; }
int *get_shutdown_flag_ptr() { return &shutdown_flag; }
