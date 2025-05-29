package iot.unipi.it;

import iot.unipi.it.DatabaseManager;
import org.eclipse.californium.core.CoapClient;
import org.eclipse.californium.core.CoapHandler;
import org.eclipse.californium.core.CoapObserveRelation;
import org.eclipse.californium.core.CoapResponse;
import org.json.simple.JSONObject;
import org.json.simple.parser.JSONParser;

public class Observer implements Runnable {

    private final String ipv6;
    private final String name; // es: "tempSensor", "lightSensor", "powerSensor"
    private CoapObserveRelation relation;

    public Observer(String ipv6, String name) {
        this.ipv6 = ipv6;
        this.name = name;
    }

    public void startObserving() {
        String uri = "coap://[" + ipv6 + "]:5683/monitoring";
        CoapClient client = new CoapClient(uri);

        relation = client.observe(new CoapHandler() {
            @Override
            public void onLoad(CoapResponse response) {
                try {
                    String payload = response.getResponseText();
                    System.out.println("[" + name + "] Notification received: " + payload);

        

                    switch (name) {
                        case "lightSensor":
                            // Correggi la virgola PRIMA del parsing JSON
                            payload = payload.replace(",", ".");

                            JSONParser parserL = new JSONParser();
                            JSONObject jsonL = (JSONObject) parserL.parse(payload);
                            Object rawL = jsonL.get("lux");
                            System.out.println("[DEBUG] Valore 'lux raw: " + rawL);

                            if (rawL != null) {
                                float lux = Float.parseFloat(jsonL.get("lux").toString())/100.0f;
                                System.out.println("[DEBUG] Valore 'lux' convertito, inserisco in DB: " + lux);
                                DatabaseManager.insertLightSensorData(lux);
                            } else {
                                System.err.println("[ERROR] Campo 'lux' mancante nel JSON!");
                            }
                            break;

                        case "powerSensor":

                            // Correggi la virgola PRIMA del parsing JSON
                            payload = payload.replace(",", ".");

                            JSONParser parserP = new JSONParser();
                            JSONObject jsonP = (JSONObject) parserP.parse(payload);
                            Object raw = jsonP.get("power");
                            System.out.println("[DEBUG] Valore 'power' raw: " + raw);

                            if (raw != null) {
                                float power = Float.parseFloat(jsonP.get("power").toString())/100.0f;
                                System.out.println("[DEBUG] Valore 'power' convertito, inserisco in DB: " + power);
                                DatabaseManager.insertPowerSensorData(power);
                            } else {
                                System.err.println("[ERROR] Campo 'power' mancante nel JSON!");
                            }
                            break;

                        case "tempSensor":
                            try {
                                JSONParser parserT = new JSONParser();
                                JSONObject jsonT = (JSONObject) parserT.parse(payload);

                                Object rawTemp = jsonT.get("temp");
                                Object rawExt = jsonT.get("temp_ext");
                                Object rawHumid = jsonT.get("humid_ext");

                                System.out.println("[DEBUG] temp: " + rawTemp);
                                System.out.println("[DEBUG] temp_ext: " + rawExt);
                                System.out.println("[DEBUG] humid_ext: " + rawHumid);

                                 if (rawTemp!= null && rawExt != null && rawHumid != null) {
                                    //converto i valori interi rcevuti in float
                                    float Temp = Float.parseFloat(rawTemp.toString())/100.0f;
                                    float tempExt = Float.parseFloat(rawExt.toString())/100.0f;
                                    float humidExt = Float.parseFloat(rawHumid.toString())/100.0f;

                                    System.out.println("[DEBUG] Inserisco nel DB: pred=" + Temp + ", ext=" + tempExt + ", hum=" + humidExt);
                                    DatabaseManager.insertTempSensorData(Temp, tempExt, humidExt);
                                } else {
                                    System.err.println("[ERROR] Uno dei campi è nullo nel JSON per tempSensor");
                                }

                            }catch (Exception e) {
                                    System.err.println("[ERROR] Parsing numeri da JSON fallito: " + e.getMessage());
                                    }
                            break;
                        default:
                            System.err.println("Unknown sensor type: " + name);
                    }

                } catch (Exception e) {
                    System.err.println("Failed to parse notification: " + e.getMessage());
                }
            }


            @Override
            public void onError() {
                System.err.println("Observation failed for sensor: " + name);
            }
        });
    }

    @Override
    public void run() {
        startObserving();
    }

    public void stopObserving() {
        if (relation != null) {
            relation.proactiveCancel();
        }
    }
}
