package iot.unipi.it;

import org.eclipse.californium.core.CoapResource;
import org.eclipse.californium.core.coap.CoAP;
import org.eclipse.californium.core.server.resources.CoapExchange;
import org.json.simple.JSONObject;
import org.json.simple.parser.JSONParser;

import java.util.List;

public class RegistrationActuatorResource extends CoapResource {

    public RegistrationActuatorResource(String name) {
        super(name);
    }

    // POST: registra attuatore e risponde con CREATED
    @Override
    public void handlePOST(CoapExchange exchange) {
        try {
            String payload = exchange.getRequestText();
            JSONObject json = (JSONObject) new JSONParser().parse(payload);

            String name = (String) json.get("name");
            String type = (String) json.get("type");
            String status = (String) json.get("status");
            String ip = exchange.getSourceAddress().getHostAddress();

            if (name == null || type == null || status == null) {
                exchange.respond(CoAP.ResponseCode.BAD_REQUEST, "Missing fields");
                return;
            }
            //controllo prima se tutti i sensori sono registrati
            boolean sensorsOk = DatabaseManager.allSensorsRegistered();
            int numSensori = DatabaseManager.countDevicesByType("sensor");
            System.out.println("Sensori registrati: " + numSensori + "/3");

            if (!sensorsOk) {
                System.err.println("Registrazione attuatore rifiutata: sensori non ancora tutti registrati.");
                exchange.respond(CoAP.ResponseCode.SERVICE_UNAVAILABLE, "Waiting for sensors");
                return;
            }


            //RegistrationManager.getInstance().registerActuator(name, ip);
            //System.out.printf("[Actuator] %s registered from %s\n", name, ip);

            //Inserimento nel database
            DatabaseManager.insertDevice(name, "actuator", ip);

            exchange.respond(CoAP.ResponseCode.CREATED);  //solo conferma

        } catch (Exception e) {
            System.err.println("Registration failed: " + e.getMessage());
            exchange.respond(CoAP.ResponseCode.BAD_REQUEST, "Invalid JSON");
        }
    }

    // GET: fornisce IP dei sensori su richiesta
    @Override
    public void handleGET(CoapExchange exchange) {
        //nelle richieste ci sarà type, ma il type di un dispositivo è solo sensor o actuator
        try {
            String query = exchange.getRequestOptions().getUriQuery().get(0);  // es. type=light
            String type = query.split("=")[1];
            JSONObject json = new JSONObject();

            //sensori 
            if (type.equals("light") || type.equals("consumption") || type.equals("temperature")) {
                //ritorno solo i sensori
                List<DeviceRegistration> sensors = DatabaseManager.getDevicesByType("sensor");
                for (DeviceRegistration s : sensors) {
                    String name = s.getName().toLowerCase();
                    if (type.equals("light") && name.contains("light")) {
                        json.put("ip", s.getIp()); break;
                    } else if (type.equals("consumption") && name.contains("power")) {
                        json.put("ip", s.getIp()); break;
                    } else if (type.equals("temperature") && name.contains("temp")) {
                        json.put("ip", s.getIp()); break;
                    }
                }
               //attuatori 
            } else if(type.equals("climate") || type.equals("power")) {

                // Controlla se sono stati registrati tutti gli attuatori
                if (!DatabaseManager.allActuatorsRegistered()) {
                    System.err.println("Attuatori non ancora tutti registrati.");
                    exchange.respond(CoAP.ResponseCode.SERVICE_UNAVAILABLE, "Waiting for all actuators to register");
                    return;
                }
                // Cerca l'attuatore corrispondente al tipo richiesto
                List<DeviceRegistration> actuators = DatabaseManager.getDevicesByType("actuator");
                for (DeviceRegistration a : actuators) {
                    String name = a.getName().toLowerCase();
                    if (type.equals("climate") && name.contains("climate")) {
                        json.put("ip", a.getIp()); break;
                    } else if (type.equals("power") && name.contains("power")) {
                        json.put("ip", a.getIp()); break;
                    }
                }
            } else {
                exchange.respond(CoAP.ResponseCode.BAD_REQUEST, "Invalid type");
                return;
            }

            String jsonResponse = json.toJSONString();
            exchange.respond(CoAP.ResponseCode.CONTENT, jsonResponse);

        } catch (Exception e) {
            System.err.println("GET request error: " + e.getMessage());
            exchange.respond(CoAP.ResponseCode.BAD_REQUEST, "Invalid GET");
        }
    }
}
