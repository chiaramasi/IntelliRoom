// -----------------------------
// File: powerActuator.c
// -----------------------------
#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "dev/leds.h"
#include "coap-blocking-api.h"
#include "global_variables/glob_var.h" 

#define SERVER_EP "coap://[fd00::202:2:2:2]:5683" // per consumo
#define SERVER_EPL "coap://[fd00::203:3:3:3]:5683" // per luminosità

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

PROCESS_THREAD(power_actuator, ev, data)
{
  static coap_observee_t *obs_consumo;
  static coap_observee_t *obs_lux;
  static coap_endpoint_t server_ep; //consumo
  static coap_endpoint_t server_epl; // luminosità

  PROCESS_BEGIN();

  printf("[powerActuator] Avvio processo.\n");
  coap_activate_resource(&res_threshold_power, "threshold-power");
  coap_activate_resource(&res_threshold_lux, "threshold-lux");
  coap_activate_resource(&res_shutdown, "shutdown");

  coap_endpoint_parse(SERVER_EP, strlen(SERVER_EP), &server_ep);
  coap_endpoint_parse(SERVER_EPL, strlen(SERVER_EP), &server_epl);//luminosità

  printf("[powerActuator] Osservazione /predict-power\n");
  obs_consumo = coap_obs_request_registration( &server_ep, //(const uip_ipaddr_t *)NULL,UIP_HTONS(5683),
                                              "predict-power",
                                              consumption_notification_handler,
                                              NULL);

                                              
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
