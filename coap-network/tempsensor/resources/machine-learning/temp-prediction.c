#include "temp-prediction.h"
#include "contiki.h"
#include "random.h"
#include "temperature_model.h"  // emlearn generated model
#include "eml_trees.h" // Correct header for tree-based models
#include <stdio.h>



float predict_temperature(float temp[], float temp_ext, float humid_ext){
    //prepara array per funzione di previsione
    printf("printf nella funz di predict per no errori: %p\n", (void *)eml_error_str);


    int16_t input[6];
    input[0] = (int16_t)temp[0];
    input[1] = (int16_t)temp[1];
    input[2] = (int16_t)temp[2];
    input[3] = (int16_t)temp[3];
    input[4] = (int16_t)temp_ext;
    input[5] = (int16_t)humid_ext;

    float prediction = eml_trees_regress1(&temperature_model, input, 6);

    return prediction;

}
