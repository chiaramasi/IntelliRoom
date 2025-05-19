#include "contiki.h"
#include "coap-engine.h"
#include "sys/log.h"
#include <stdlib.h>
#include <stdio.h>
#include "random.h"
#include "contiki-net.h"
#include <string.h>
#include "sys/etimer.h"
#include "global_variables/glob_var.h"      // Variabili condivise

/*-------------------------------da aggiungere registrazione---------------------------------*/

#define LOG_MODULE "PowerSensor"
#define LOG_LEVEL LOG_LEVEL_INFO

//risorse esterne
extern coap_resource_t res_predict_power; //osservabile
//extern coap_resource_t res_monitoring_power;
void init_power_samples() {
  for(int i = 0; i < 4; i++) {
    power_samples[i] = (float)(rand() % 2501) / 100.0 + 20.0; //da 20.00 a 45.00 Wh

  }
}

PROCESS(power_sensor_process, "Power Sensor");
AUTOSTART_PROCESSES(&power_sensor_process);


PROCESS_THREAD(power_sensor_process, ev, data)
{
  static struct etimer sample_timer;
  static struct etimer inference_timer; //per predizione

  PROCESS_BEGIN();

  LOG_INFO("Avvio Power Sensor\n");

  init_power_samples(); // Inizializza i campioni di potenza per previsione iniziale
  //coap_engine_init();
  //attivo le risorse
  coap_activate_resource(&res_predict_power, "predict-power");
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

      LOG_INFO("Valori generati: %.2f Wh  [H: %.0f, D: %.0f]\n", power_samples[count],hour, weekday);
      count = (count + 1) % 4; // buffer circolare
      etimer_reset(&sample_timer);
    }

    // Trigger risorsa
    if(etimer_expired(&inference_timer)) {
      LOG_INFO("timer infrence scaduto\n");
      res_predict_power.trigger();
      etimer_reset(&inference_timer);
    }
  }

  PROCESS_END();
}
