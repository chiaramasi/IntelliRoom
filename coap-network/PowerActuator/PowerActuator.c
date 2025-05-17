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

extern coap_resource_t res_threshold_power;
extern coap_resource_t res_threshold_lux;
extern coap_resource_t res_shutdown;

static float threshold_power = 300.0;
static float threshold_lux = 500.0;
static int shutdown_flag = 0;
static int eco_mode_attivo = 0;
static int led_blu_attivo = 0;
static float consumo_previsto = 0;
static float lux_attuale = 0;

static void aggiorna_stato_attuatore();
static void consumption_notification_handler(const coap_endpoint_t *ep, const coap_message_t *notification);
static void luminosity_notification_handler(const coap_endpoint_t *ep, const coap_message_t *notification);

PROCESS(power_actuator, "Power Actuator Process");
AUTOSTART_PROCESSES(&power_actuator);

PROCESS_THREAD(power_actuator, ev, data)
{
  static coap_observee_t *obs_consumo;
  static coap_observee_t *obs_lux;

  PROCESS_BEGIN();

  printf("[powerActuator] Avvio processo.\n");
  coap_activate_resource(&res_threshold_power, "threshold-power");
  coap_activate_resource(&res_threshold_lux, "threshold-lux");
  coap_activate_resource(&res_shutdown, "shutdown");

  obs_consumo = coap_obs_request_registration((const uip_ipaddr_t *)NULL,
                                              UIP_HTONS(5683),
                                              "predict-consumption",
                                              consumption_notification_handler,
                                              NULL);

  obs_lux = coap_obs_request_registration((const uip_ipaddr_t *)NULL,
                                          UIP_HTONS(5683),
                                          "luminosity",
                                          luminosity_notification_handler,
                                          NULL);

  PROCESS_END();
}

static void aggiorna_stato_attuatore()
{
  if (shutdown_flag) {
    leds_off(LEDS_ALL);
    printf("[powerActuator] Shutdown attivo.\n");
    return;
  }

  if (consumo_previsto > threshold_power) {
    if (!eco_mode_attivo) {
      leds_off(LEDS_ALL);
      leds_on(LEDS_RED);
      eco_mode_attivo = 1;
      printf("Eco-mode attivato (rosso).\n");
    }
    if (lux_attuale > threshold_lux && !led_blu_attivo) {
      leds_off(LEDS_ALL);
      leds_on(LEDS_BLUE);
      led_blu_attivo = 1;
      printf("Luci spente (blu) per luce esterna sufficiente.\n");
    }
  } else {
    if (eco_mode_attivo) {
      eco_mode_attivo = 0;
      leds_off(LEDS_ALL);
      leds_on(LEDS_GREEN);
      printf("Eco-mode disattivato, tutto ok (verde).\n");
    }
    if (led_blu_attivo && lux_attuale <= threshold_lux) {
      led_blu_attivo = 0;
      leds_off(LEDS_ALL);
      leds_on(LEDS_GREEN);
      printf("Luci riattivate, luminosit\xC3\xA0 bassa.\n");
    }
  }
}

static void consumption_notification_handler(const coap_endpoint_t *ep, const coap_message_t *notification)
{
  const uint8_t *payload = NULL;
  int len = coap_get_payload(notification, &payload);
  if (len > 0 && payload != NULL) {
    sscanf((const char *)payload, "%f", &consumo_previsto);
    printf("[powerActuator] Consumo ricevuto: %.2f\n", consumo_previsto);
    aggiorna_stato_attuatore();
  }
}

static void luminosity_notification_handler(const coap_endpoint_t *ep, const coap_message_t *notification)
{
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
