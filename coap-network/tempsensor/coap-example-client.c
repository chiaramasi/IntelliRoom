#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "contiki.h"
#include "contiki-net.h"
#include "coap-engine.h"
#include "sys/log.h"
#include "coap-observe-client.h"


#define LOG_MODULE "ObserveClient"
#define LOG_LEVEL LOG_LEVEL_INFO

#define SERVER_EP "coap://[fd00::202:2:2:2]"
#define OBS_RESOURCE_URI "predict-power"

static coap_observee_t *obs = NULL;
//static struct etimer reconnect_timer;

PROCESS(coap_observe_client, "CoAP Observe Client");
AUTOSTART_PROCESSES(&coap_observe_client);

/* Callback quando arriva una notifica */
static void notification_callback(coap_observee_t *observee,
                                  void *notification,
                                  coap_notification_flag_t flag)
{
  const uint8_t *payload = NULL;
  int len = 0;

  if(notification) {
    len = coap_get_payload(notification, &payload);
  }

  switch(flag) {
    case NOTIFICATION_OK:
    case OBSERVE_OK:
      LOG_INFO("Notifica ricevuta: %.*s\n", len, (char *)payload);
      break;
    case OBSERVE_NOT_SUPPORTED:
      LOG_WARN("Osservazione non supportata\n");
      obs = NULL;
      break;
    case ERROR_RESPONSE_CODE:
      LOG_ERR("Errore dal server\n");
      obs = NULL;
      break;
    case NO_REPLY_FROM_SERVER:
      LOG_WARN("Nessuna risposta dal server. Rimuovo osservazione.\n");
      obs=NULL; //coap_remove_observer(obs);
      obs = NULL;
      break;
  }
}

PROCESS_THREAD(coap_observe_client, ev, data)
{
  static coap_endpoint_t server_ep;

  PROCESS_BEGIN();

  LOG_INFO("Client di osservazione CoAP avviato\n");

  /* Parsing dell'endpoint del server */
  coap_endpoint_parse(SERVER_EP, strlen(SERVER_EP), &server_ep);

  /* Tentativo di registrazione */
  obs = coap_obs_request_registration(&server_ep,
                                      OBS_RESOURCE_URI,
                                      notification_callback,
                                      NULL);

  if(obs != NULL) {
    LOG_INFO("Registrazione osservazione inviata a %s\n", SERVER_EP);
  } else {
    LOG_ERR("Errore nella richiesta di osservazione\n");
  }

  while(1) {
    PROCESS_YIELD();
    // Potresti gestire ri-registrazione o altri eventi qui
  }

  PROCESS_END();
}
