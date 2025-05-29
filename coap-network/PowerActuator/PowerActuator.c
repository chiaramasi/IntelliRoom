#include "contiki.h"
#include "coap-engine.h"
#include "coap-blocking-api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sys/log.h"
#include "os/dev/button-hal.h"
#include "dev/leds.h"
#include "global_variables/glob_var.h"

#define LOG_MODULE "PowerActuator"
#define LOG_LEVEL LOG_LEVEL_APP

#define SERVER_EP "coap://[fd00::1]:5683"
#define REGISTRATION_URI "/registrationActuator"
#define SENSOR_IP_URI "/getSensorIP"
#define NODE_JSON "{\"name\":\"PowerActuator\",\"type\":\"actuator\",\"status\":\"ready\"}"


//extern coap_resource_t res_shutdown;
extern coap_resource_t res_threshold_lux;
extern coap_resource_t res_threshold_power;


PROCESS(power_actuator, "Power Actuator");
AUTOSTART_PROCESSES(&power_actuator);

//static struct etimer retry_timer;
static coap_endpoint_t server_ep;
static coap_message_t request[1];
static int registered = 0;
static char ipv6_consumo[100];
static char ipv6_lux[100];
static int max_registration_retry = 3;

static float pwr_value = 0; // Valore di potenza previsto
static float lux_value = 0; // Valore di luminosità attuale

void extract_ip_from_json(const char *json, char *dest, size_t size) {
  if(json == NULL || dest == NULL || size == 0) return;

  // Pattern: {"ip":"<indirizzo>"}
  sscanf(json, "{\"ip\":\"%99[^\"]\"}", dest);

  // Protezione da buffer overflow e aggiunta \0
  dest[size - 1] = '\0';
}


// Funzioni handler
void registration_handler(coap_message_t *response);
void get_consumo_handler(coap_message_t *response);
void get_lux_handler(coap_message_t *response);

// Notifiche CoAP
static void consumption_notification_handler(coap_observee_t *obs, void *notification, coap_notification_flag_t flag);
static void luminosity_notification_handler(coap_observee_t *obs, void *notification, coap_notification_flag_t flag);

static void aggiorna_stato_attuatore();
//static float consumo_previsto = 0;
//static float lux_attuale = 0;
static int eco_mode_attivo = 0;
static int led_giallo_attivo = 0;

PROCESS_THREAD(power_actuator, ev, data)
{
  static coap_observee_t *obs_c = NULL, *obs_l = NULL;
  static coap_endpoint_t ep_c, ep_l;
  //static int step = 0;

  PROCESS_BEGIN();

  // Parsing endpoint server
  coap_endpoint_parse(SERVER_EP, strlen(SERVER_EP), &server_ep);

  //POST per registrazione
  while(!registered && max_registration_retry > 0) {
    // Attesa bottone
    LOG_INFO("Attendere pressione bottone...\n");
    PROCESS_WAIT_EVENT_UNTIL(ev == button_hal_press_event);
    LOG_INFO("Bottone premuto! Registrazione in corso...\n");

    coap_init_message(request, COAP_TYPE_CON, COAP_POST, 0);
    coap_set_header_uri_path(request, REGISTRATION_URI);
    coap_set_payload(request, (uint8_t *)NODE_JSON, strlen(NODE_JSON));
  
    COAP_BLOCKING_REQUEST(&server_ep, request, registration_handler);
  
    /*if(!registered && max_registration_retry > 0) {
      etimer_set(&retry_timer, CLOCK_SECOND * 5);
      PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&retry_timer));
    }*/
  }

  if(registered) {
    LOG_INFO("Conferma registrazione avvenuta con successo\n");
  } else {
    LOG_ERR("Registrazione fallita dopo 3 tentativi\n");
    //termino il processo dopo 3 tentativi falliti
    PROCESS_EXIT();
  }

  // Attivazione risorse
  coap_activate_resource(&res_threshold_power, "threshold-power");
  coap_activate_resource(&res_threshold_lux, "threshold-lux");
  //coap_activate_resource(&res_shutdown, "shutdown");
  

  //GET per IP consumo
  coap_init_message(request, COAP_TYPE_CON, COAP_GET, 0);
  coap_set_header_uri_path(request, REGISTRATION_URI);
  coap_set_header_uri_query(request, "type=consumption");
  COAP_BLOCKING_REQUEST(&server_ep, request, get_consumo_handler);

  //GET per IP lux
  coap_init_message(request, COAP_TYPE_CON, COAP_GET, 0);
  coap_set_header_uri_path(request, REGISTRATION_URI);
  coap_set_header_uri_query(request, "type=light");
  COAP_BLOCKING_REQUEST(&server_ep, request, get_lux_handler);

  // osservazioni
  coap_endpoint_parse(ipv6_consumo, strlen(ipv6_consumo), &ep_c);
  coap_endpoint_parse(ipv6_lux, strlen(ipv6_lux), &ep_l);

  obs_c = coap_obs_request_registration(&ep_c, "predict-power", consumption_notification_handler, NULL);
  obs_l = coap_obs_request_registration(&ep_l, "luminosity", luminosity_notification_handler, NULL);
  //debug per evitare errori di unused variables
  if(obs_c == NULL) {
    printf("Errore osservazione /predict-power\n");
  } else {
    printf("Registrato su /predict-power\n");
  }
  if(obs_l == NULL) {
    printf("Errore osservazione /monitoring\n");
  } else {
    printf("Registrato su /monitoring\n");
  }


  while(1) {
    PROCESS_YIELD();
  }

  PROCESS_END();
}

// ---------- HANDLER REGISTRAZIONE ----------
void registration_handler(coap_message_t *response) {
  if(response && response->code == CREATED_2_01) {
    LOG_INFO("Registrazione avvenuta con successo\n");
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

// ---------- HANDLER IP CONSUMO ----------
void get_consumo_handler(coap_message_t *response) {
  if(response == NULL) {
    printf("Errore: risposta nulla alla richiesta GET per ip consumo\n");
    return;
  }
  
  const uint8_t *payload;
  int len = coap_get_payload(response, &payload);
  if (len > 0) {
    char json[len + 1];
    memcpy(json, payload, len);
    json[len] = '\0';
    char ip_raw[48];
    extract_ip_from_json(json, ip_raw, sizeof(ip_raw));
    snprintf(ipv6_consumo, sizeof(ipv6_consumo), "coap://[%s]:5683", ip_raw);
    printf("Ricevuto IP consumo: %s\n", ipv6_consumo);
  }else{
    printf("Errore nella risposta del server per l'IP del sensore consumo\n");
  }
}

// ---------- HANDLER IP LUX ----------
void get_lux_handler(coap_message_t *response) {
  if(response == NULL) {
    printf("Errore: risposta nulla alla richiesta GET per ip luminosità\n");
    return;
  }
  const uint8_t *payload;
  int len = coap_get_payload(response, &payload);
  if (len > 0) {
    char json[len + 1];
    memcpy(json, payload, len); 
    json[len] = '\0';
    char ip_raw[48];
    extract_ip_from_json(json, ip_raw, sizeof(ip_raw));
    snprintf(ipv6_lux, sizeof(ipv6_lux), "coap://[%s]:5683", ip_raw);
    printf("Ricevuto IP lux: %s\n", ipv6_lux);
  }else{
    printf("Errore nella risposta del server per l'IP del sensore luminosità\n");
  }
}

// ---------- HANDLER NOTIFICHE ----------

static void consumption_notification_handler(coap_observee_t *obs, void *notification, coap_notification_flag_t flag) {
  if(notification == NULL) {
    printf("Notifica nulla consumo  ricevuta\n");
    return;
  }
 
  const uint8_t *payload;

  if(notification && coap_get_payload(notification, &payload) > 0) {
    printf("[PowerActuator] Payload predict-pwr ricevuto: %s\n", (const char *)payload);
    int pwr_int=0;
    //ricevo intero
    sscanf((const char *)payload, "%d", &pwr_int);
    //converto in float
    pwr_value=pwr_int / 100.0f;
    printf("[PowerActuator] Valore intero pwr ricevuto: %d\n", pwr_int);
    printf("[PowerActuator] Consumo convertito: %.2f\n", pwr_value);
    aggiorna_stato_attuatore();
  }

/*
  int power_i = 0, power_d = 0;
  if (sscanf((const char *)payload, "{\"power_int\": %d, \"power_dec\": %d}", &power_i, &power_d) == 2) {
    consumo_previsto = power_i + (power_d / 100.0f);
    printf("Notifica consumo: %.2f\n", consumo_previsto);
    aggiorna_stato_attuatore();
  } else {
    printf("Errore parsing JSON consumo: %s\n", (const char *)payload);
  }*/
}

static void luminosity_notification_handler(coap_observee_t *obs, void *notification, coap_notification_flag_t flag) {
  if(notification == NULL) {
    printf("Notifica nulla luminosità ricevuta\n");
    return;
  }
  const uint8_t *payload;

  if(notification && coap_get_payload(notification, &payload) > 0) {
    printf("[PowerActuator] Payload  luminosity ricevuto: %s\n", (const char *)payload);
     int lux_int=0;
     //ricevo intero
    sscanf((const char *)payload, "%d", &lux_int);
    //converto in float
    lux_value=lux_int / 100.0f;
    printf("[PowerActuator] Valore intero lux ricevuto: %d\n", lux_int);
    printf("[PowerActuator] Luminosità convertita: %.2f\n", lux_value);
    aggiorna_stato_attuatore();
     
     
     
     /*
    if (sscanf((const char *)payload, "{\"lux\": %f}", &lux_temp) == 1) {
      lux_attuale = lux_temp; /// 100.0f;  // Converti se il JSON è "fixed-point"
      printf("Notifica lux: %.2f\n", lux_attuale);
      aggiorna_stato_attuatore();
    } else {
      printf("Errore parsing JSON lux: %s\n", (const char *)payload);
    }*/
}
}
// ---------- LOGICA ATTUATORE ----------
static void aggiorna_stato_attuatore() {
  if(shutdown_flag) {
    leds_off(LEDS_ALL);
    printf("Shutdown attivo\n");
    return;
  }
 //disattivo tutti i led
  leds_off(LEDS_GREEN);
  leds_off(LEDS_RED);
  leds_off(LEDS_YELLOW);
  leds_off(LEDS_BLUE);
  
  // Valori
  if ( pwr_value > threshold_power) {
    if (!eco_mode_attivo) {
      eco_mode_attivo = 1;
      printf("Eco-mode attivo\n");
    }
  } else if (eco_mode_attivo) {
    eco_mode_attivo = 0;
    printf("Eco-mode disattivato\n");
  }

  if (lux_value > threshold_lux) {
    led_giallo_attivo = 0;
    printf("Spegni luci (lux alto)\n");
  } else {
    led_giallo_attivo = 1;
    printf("Accendi luci (lux basso)\n");
  }

  if (eco_mode_attivo) {
    leds_off(LEDS_GREEN); 
    leds_on(LEDS_RED);
  } else {
    leds_off(LEDS_RED);
     leds_on(LEDS_GREEN);
  }

  if (led_giallo_attivo) {
    leds_single_on(0);
  } else {
    leds_single_off(0);
  }
}
