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

#define SERVER_SENSOR_EP "coap://[fd00::204:4:4:4]:5683" //indirizzo per test su cooja 
/* ---------- Configurazione generale ---------- */
#define SERVER_REGISTRATION_EP "coap://[fd00::1]:5683"
#define NODE_NAME_JSON "{\"name\":\"ClimateActuator\",\"type\":\"actuator\",\"status\":\"ready\"}"
#define MAX_REGISTRATION_RETRY 3

#define LOG_MODULE "ClimateActuator"
#define LOG_LEVEL LOG_LEVEL_APP

// Risorse CoAP dichiarate esternamente
extern coap_resource_t res_threshold_temp;
extern coap_resource_t res_shutdown;
static float temp_value = 0;
// Soglia e flag locali
//static float threshold_temp = 22.0;
//static int shutdown_flag = 0;

// Handler notifiche temperatura
//void temp_notification_handler(coap_observee_t *obs,void *notification,coap_notification_flag_t flag);
static void aggiorna_stato_attuatore();
static void temp_notification_handler(coap_observee_t *obs, void *notification, coap_notification_flag_t flag);

PROCESS(climate_actuator, "Climate Actuator Process");
AUTOSTART_PROCESSES(&climate_actuator);
static struct etimer sleep_timer;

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
    LOG_INFO("Registrazione ClimateActuator riuscita!\n");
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
PROCESS_THREAD(climate_actuator, ev, data){
    static int pressed = 0;
    static coap_endpoint_t server_ep;
    static coap_endpoint_t server_ep_reg;
    static coap_observee_t *observee = NULL;
    PROCESS_BEGIN();

    LOG_INFO("ClimateActuator Node avviato. Attendere pressione bottone...\n");

    //#if PLATFORM_SUPPORTS_BUTTON_HAL
        //button_hal_button_t *btn = button_hal_get_by_index(0);
    //#endif

    while(ev != button_hal_press_event || pressed == 0) {
        pressed = 1;
        PROCESS_YIELD();
    }
     coap_endpoint_parse(SERVER_SENSOR_EP, strlen(SERVER_SENSOR_EP), &server_ep);
    LOG_INFO("Bottone premuto! Inizio registrazione...\n");

    while(max_registration_retry != 0 && registered == 0) {
        coap_endpoint_parse(SERVER_REGISTRATION_EP, strlen(SERVER_REGISTRATION_EP), &server_ep_reg);
        coap_init_message(request, COAP_TYPE_CON, COAP_POST, 0);
        coap_set_header_uri_path(request, service_registration_url);
        coap_set_payload(request, (uint8_t *)NODE_NAME_JSON, strlen(NODE_NAME_JSON));

        COAP_BLOCKING_REQUEST(&server_ep_reg, request, client_chunk_handler);

        if(max_registration_retry == -1) {
        LOG_WARN("Attesa prima di riprovare la registrazione\n");
        etimer_set(&sleep_timer, 10 * CLOCK_SECOND);
        PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&sleep_timer));
        max_registration_retry = MAX_REGISTRATION_RETRY;
        }
    }

    if(registered){
        //static coap_endpoint_t server_ep; // Endpoint del server per test su cooja 
        printf("[climateActuator] Avvio del processo.\n");

        coap_activate_resource(&res_threshold_temp, "threshold-temp");
        //coap_activate_resource(&res_shutdown, "shutdown");

        //parsing endopoint
        coap_endpoint_parse(SERVER_SENSOR_EP, strlen(SERVER_SENSOR_EP), &server_ep);

        // Osserva la risorsa temperatura
        printf("[climateActuator] Osservazione /predict-temp\n");
        observee = coap_obs_request_registration( &server_ep,   //(const uip_ipaddr_t *)NULL, UIP_HTONS(5683),
                                           "/predict-temp",
                                           temp_notification_handler,
                                           NULL);
        // if per evitare warning dovuto a variabile non usata
        if (observee == NULL) {
            printf("[climateActuator] Errore registrazione risorsa /predict-temp\n");
        } else {
            printf("[climateActuator] Registrazione risorsa /predict-temp avvenuta con successo.\n");
            LOG_INFO("Token: %02x\n", observee->token[0]);  // o più token se vuoi
        }
       
        while(1) {
            PROCESS_YIELD();
        }
    }
    PROCESS_END();
}

static void temp_notification_handler(coap_observee_t *obs, void *notification, coap_notification_flag_t flag){
    LOG_INFO("[climateActuator] Callback notifica ricevuta\n");
    const uint8_t *payload = NULL;
    LOG_INFO("[climateActuator] Ricevuta notifica con flag = %d\n", flag);
    if(notification && flag == NOTIFICATION_OK){
        LOG_INFO("[climateActuator] Notifica valida, parsing payload...\n");
        int len = coap_get_payload((coap_message_t *)notification, &payload); //cast necessario in quanto notification è di tipo void*
        if (len > 0 && payload != NULL){
            //float temp_value;
            sscanf((const char *)payload, "%f", &temp_value);
            printf("[climateActuator] Temperatura ricevuta: %.2f\n", temp_value);
            aggiorna_stato_attuatore();
        } else {
            LOG_WARN("[climateActuator] Payload nullo o lunghezza 0\n");
        }
    }else if(flag == 4) {
        LOG_WARN("Osservazione è stata cancellata!\n");
         /* Riavvio osservazione
        coap_endpoint_t ep;
        coap_endpoint_parse(SERVER_SENSOR_EP, strlen(SERVER_SENSOR_EP), &ep);
        coap_obs_request_registration(&ep, "/predict-temp", temp_notification_handler, NULL);
        */
    } else {
        LOG_WARN("Notifica non OK, flag: %d\n", flag);
    }
}
static void aggiorna_stato_attuatore(){
     LOG_INFO("[climateActuator] Aggiorno stato attuatore...\n");

    if (shutdown_flag) {
        leds_off(LEDS_ALL);
        printf("[climateActuator] Shutdown attivo. Nessuna azione.\n");
        return;
        }
        leds_off(LEDS_ALL);

        if (fabs(temp_value - threshold_temp) <= 0.2) {
            leds_on(LEDS_GREEN);
            printf("[climateActuator] Comfort (verde).\n");
        } else if (temp_value < threshold_temp) {
            leds_on(LEDS_RED);
            printf("[climateActuator] Riscaldamento (rosso).\n");
        } else {
            leds_on(LEDS_BLUE);
            printf("[climateActuator] Raffreddamento (blu).\n");
        }
}