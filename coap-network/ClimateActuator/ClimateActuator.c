#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "dev/leds.h"
#include "sys/log.h"
#include "coap-blocking-api.h"
#include "os/dev/button-hal.h"
#include "global_variables/glob_var.h"

#define LOG_MODULE "ClimateActuator"
#define LOG_LEVEL LOG_LEVEL_APP

#define SERVER_EP "coap://[fd00::1]:5683"
#define REGISTRATION_URI "/registrationActuator"
#define SENSOR_URI "/getSensorIP"
#define NODE_JSON "{\"name\":\"ClimateActuator\",\"type\":\"actuator\",\"status\":\"ready\"}"

//extern coap_resource_t res_shutdown;
extern coap_resource_t res_threshold_temp;


PROCESS(climate_actuator, "Climate Actuator Process");
AUTOSTART_PROCESSES(&climate_actuator);

//static struct etimer retry_timer;
static coap_endpoint_t server_ep;
static coap_message_t request[1];
static int registered = 0;
static char ipv6_temp[100]; // URI CoAP del sensore temperatura
static int max_registration_retry = 3;


static float temp_value = 0;
static void aggiorna_stato_attuatore(void);

// Funzione di parsing JSON per {"ip":"..."}
void extract_ip_from_json(const char *json, char *dest, size_t size) {
    if(json == NULL || dest == NULL || size == 0) return;
  
    // Pattern: {"ip":"<indirizzo>"}
    sscanf(json, "{\"ip\":\"%99[^\"]\"}", dest);
  
    // Protezione da buffer overflow e aggiunta \0
    dest[size - 1] = '\0';
  }

// Handler per registrazione (POST)
void registration_handler(coap_message_t *response) {
  if(response && response->code == CREATED_2_01) {
    LOG_INFO("Registrazione ClimateActuator completata\n");
    registered = 1;
  } else {
    LOG_ERR("Registrazione fallita\n");
    max_registration_retry--;  // Decrementa il contatore

    if(max_registration_retry > 0) {
      LOG_WARN("Riprovare registrazione... Tentativi rimasti: %d\n", max_registration_retry);
    } else {
      LOG_ERR("Registrazione fallita dopo 3 tentativi\n");
    }
  }
}

// Handler per ottenere IP del sensore (GET)
void get_temp_handler(coap_message_t *response) {
    if(response == NULL) {
        printf("Errore: risposta nulla alla richiesta GET per ip temperatura\n");
        return;
      }
      
  const uint8_t *payload;
  int len = coap_get_payload(response, &payload);
  if(len > 0) {
    char json[len + 1];
    memcpy(json, payload, len);
     json[len] = '\0';
    char ip_raw[48];
    extract_ip_from_json(json, ip_raw, sizeof(ip_raw));
    snprintf(ipv6_temp, sizeof(ipv6_temp), "coap://[%s]:5683", ip_raw);
    printf("IP temperatura ricevuto: %s\n", ipv6_temp);
  }else{
    printf("Errore nella risposta del server per l'IP del sensore temperatura, len==0\n");
  }
}

// Handler per notifiche osservazione temperatura
static void temp_notification_handler(coap_observee_t *obs, void *notification, coap_notification_flag_t flag) {
    if(notification == NULL) {
        printf("[ClimateActuator] Notifica nulla temperatura ricevuta\n");
        return;
    }
  const uint8_t *payload;
  if(notification && coap_get_payload(notification, &payload) > 0) {
    printf("[ClimateActuator] Payload ricevuto: %s\n", (const char *)payload);
    int temp_int=0;
    //ricevo intero
    sscanf((const char *)payload, "%d", &temp_int);
    //converto in float 
    temp_value=temp_int / 100.0f;
    printf("[ClimateActuator] Valore intero ricevuto: %d\n", temp_int);
    printf("[ClimateActuator] Temperatura convertita: %.2f\n", temp_value);
    aggiorna_stato_attuatore();
  }
}

// Logica di attivazione LED in base alla temperatura
static void aggiorna_stato_attuatore() {
  if (shutdown_flag) {
    leds_off(LEDS_GREEN);
    leds_off(LEDS_RED);
    leds_off(LEDS_YELLOW);
    leds_off(LEDS_BLUE);
    printf("[climateActuator] Shutdown attivo\n");
    return;
  }
  //disattivo tutti i led
  leds_off(LEDS_GREEN);
  leds_off(LEDS_RED);
  leds_off(LEDS_YELLOW);
  leds_off(LEDS_BLUE);
  if (fabs(temp_value - threshold_temp) <= 0.2) {
    leds_on(LEDS_GREEN);
    printf("Comfort (verde)\n");
  } else if (temp_value < threshold_temp) {
    leds_on(LEDS_RED);
    printf("Riscaldamento (rosso)\n");
  } else {
    leds_on(LEDS_BLUE);
    printf("Raffreddamento (blu)\n");
  }
}

PROCESS_THREAD(climate_actuator, ev, data)
{
  //static int pressed = 0;
  static coap_observee_t *observee = NULL;
  static coap_endpoint_t ep_temp;

  PROCESS_BEGIN();

  coap_endpoint_parse(SERVER_EP, strlen(SERVER_EP), &server_ep);

 //POST per registrazione
   while(!registered && max_registration_retry > 0) {
    // Attesa pressione del bottone
    LOG_INFO("Attendere pressione bottone...\n");
    PROCESS_WAIT_EVENT_UNTIL(ev == button_hal_press_event);
    LOG_INFO("Bottone premuto. Inizio registrazione\n");


    coap_init_message(request, COAP_TYPE_CON, COAP_POST, 0);
    coap_set_header_uri_path(request, REGISTRATION_URI);
    coap_set_payload(request, (uint8_t *)NODE_JSON, strlen(NODE_JSON));
  
    COAP_BLOCKING_REQUEST(&server_ep, request, registration_handler);
  
    /*if(!registered && max_registration_retry > 0) {
      etimer_set(&retry_timer, CLOCK_SECOND * 5);
      PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&retry_timer));
    }*/
  }
  // se registrazione fallita, esci
  if(registered) {
    LOG_INFO("Conferma registrazione avvenuta con successo\n");
  } else {
    LOG_ERR("Registrazione fallita dopo 3 tentativi\n");
    PROCESS_EXIT();
  }

  
    coap_activate_resource(&res_threshold_temp, "threshold-temp");
  //coap_activate_resource(&res_shutdown, "shutdown");

 
  coap_init_message(request, COAP_TYPE_CON, COAP_GET, 0);
  coap_set_header_uri_path(request, REGISTRATION_URI);
  coap_set_header_uri_query(request, "type=temperature");
  COAP_BLOCKING_REQUEST(&server_ep, request, get_temp_handler);


  coap_endpoint_parse(ipv6_temp, strlen(ipv6_temp), &ep_temp);
  observee = coap_obs_request_registration(&ep_temp, "predict-temp", temp_notification_handler, NULL);

  if(observee == NULL) {
    printf("Errore osservazione /predict-temp\n");
  } else {
    printf("Registrato su /predict-temp\n");
  }

  while(1) {
    PROCESS_YIELD();
  }

  PROCESS_END();
}