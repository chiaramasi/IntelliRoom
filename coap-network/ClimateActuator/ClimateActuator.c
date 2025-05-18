#include "contiki.h"
#include "coap-engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "dev/leds.h"
#include "coap-blocking-api.h"
#include "global_variables/glob_var.h"

#define SERVER_EP "coap://[fd00::202:2:2:2]:5683" //indirizzo per test su cooja 

// Risorse CoAP dichiarate esternamente
extern coap_resource_t res_threshold_temp;
extern coap_resource_t res_shutdown;


// Soglia e flag locali
//static float threshold_temp = 22.0;
//static int shutdown_flag = 0;

// Handler notifiche temperatura
//void temp_notification_handler(coap_observee_t *obs,void *notification,coap_notification_flag_t flag);



static void temp_notification_handler(coap_observee_t *obs,
  void *notification,
  coap_notification_flag_t flag)
{
const uint8_t *payload = NULL;
if(notification && flag == NOTIFICATION_OK){
int len = coap_get_payload((coap_message_t *)notification, &payload); //cast necessario in quanto notification è di tipo void*

if (shutdown_flag) {
leds_off(LEDS_ALL);
printf("[climateActuator] Shutdown attivo. Nessuna azione.\n");
return;
}

if (len > 0 && payload != NULL) {
float temp_value;
sscanf((const char *)payload, "%f", &temp_value);
printf("[climateActuator] Temperatura ricevuta: %.2f\n", temp_value);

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
}else{
printf("[climateActuator] Errore: payload nullo o di lunghezza zero.\n");
}
}else {
printf("[climateActuator] Notifica ignorata o non valida (flag: %d)\n", flag);
}
}



PROCESS(climate_actuator, "Climate Actuator Process");
AUTOSTART_PROCESSES(&climate_actuator);
PROCESS_THREAD(climate_actuator, ev, data){
  static coap_observee_t *observee;
  static const coap_endpoint_t server_ep; // Endpoint del server per test su cooja 
  PROCESS_BEGIN();
  printf("[climateActuator] Avvio del processo.\n");

  //coap_activate_resource(&res_threshold_temp, "threshold-temp");
  //coap_activate_resource(&res_shutdown, "shutdown");
  //parsing endopoint
  coap_endpoint_parse(SERVER_EP, strlen(SERVER_EP), &server_ep);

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
  }

  PROCESS_END();
}
