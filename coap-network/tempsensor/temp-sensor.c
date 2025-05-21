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

#define LOG_MODULE "TempSensor"
#define LOG_LEVEL LOG_LEVEL_INFO

//risorse esterne
extern coap_resource_t res_predict_temp; //osservabile
//extern coap_resource_t res_monitoring_temp; TODO: da attivare, non ho ancora inserito i temp alposto di consumption
void init_temp_samples() {
  for(int i = 0; i < 4; i++) {
    temp_samples[i] = (float)(rand() % 301) / 10.0 + 10.0;  // da 10.0 a 40.0
  }
}

PROCESS(temp_sensor_process, "Temp Sensor");
AUTOSTART_PROCESSES(&temp_sensor_process);


PROCESS_THREAD(temp_sensor_process, ev, data)
{
  static struct etimer sample_timer;
  static struct etimer inference_timer; //per predizione

  PROCESS_BEGIN();

  LOG_INFO("Avvio Temp Sensor\n");

  init_temp_samples(); // Inizializza i campioni di temperatura per prrevisione iniziale
  //coap_engine_init();
  //attivo le risorse
  coap_activate_resource(&res_predict_temp, "predict-temp");
  // manca monitoring

  etimer_set(&sample_timer, CLOCK_SECOND * 300);      // Generazione campione ogni 5m
  etimer_set(&inference_timer, CLOCK_SECOND * 600);   // Inferenza ML ogni 10m

  while(1) {
    PROCESS_WAIT_EVENT();

    // Generazione valori ogni 10 secondi
    if(etimer_expired(&sample_timer)) {
      //generazione campione casuale
      temp_samples[count] = (float)(rand() % 301) / 10.0 + 10.0;   // da 10.0 a 40.0 gradi celsius
      
      temp_ext = (float)(rand() % 301) / 10.0 + 10.0;   // da 10.0 a 40.0 gradi celsius
      humid_ext = (float)(rand() % 61) + 30.0;          // da 30.0 a 90.0 % di umidità

      LOG_INFO("Valori generati: T_int; %.2f C, T_ext: %.0f, H_ext: %.0f\n", temp_samples[count],temp_ext, humid_ext);
      count = (count + 1) % 4; // buffer circolare
      etimer_reset(&sample_timer);
    }

    // Trigger risorsa prredizione
    if(etimer_expired(&inference_timer)) {
      LOG_INFO("timer inference scaduto\n");
      res_predict_temp.trigger();
      etimer_reset(&inference_timer);
    }
  }

  PROCESS_END();
}
