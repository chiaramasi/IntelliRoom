package iot.unipi.it;

import org.eclipse.californium.core.CoapResource;
import org.eclipse.californium.core.coap.CoAP;
import org.eclipse.californium.core.server.resources.CoapExchange;
import org.json.simple.JSONObject;
import org.json.simple.parser.JSONParser;
 
public class RegistrationSensorResource extends CoapResource {
 
    public RegistrationSensorResource(String name) {
        super(name);
    }
 
    @Override
    public void handlePOST(CoapExchange exchange) {
        try {
            String payload = exchange.getRequestText();
            JSONObject json = (JSONObject) new JSONParser().parse(payload);
 
            String name = (String) json.get("name");
            String type = (String) json.get("type");
            String status = (String) json.get("status");
            String ip = exchange.getSourceAddress().getHostAddress();

            // Validazione semplice
            if (name == null || type == null || status == null) {
                System.err.println("JSON sensore incompleto (manca name, type o status)");
                exchange.respond(CoAP.ResponseCode.BAD_REQUEST, "Missing fields");
                return;
            }
            
            //registro il sensore
            RegistrationManager.getInstance().registerSensor(name, ip);



 
            System.out.printf("[Sensor] %s (%s) registered from %s with status: %s\n",
                              name, type, ip, status);
            
            // ✅ Inserimento nel database
            DatabaseManager.insertDevice(name, "sensor", ip);
            DatabaseManager.insertDevice(name, "sensor", ip);

            // Avvia observer per ogni tipo di sensore
            switch (name.toLowerCase()) {
                case "lightsensor":
                    new Thread(new Observer(ip, "lightSensor")).start();
                    System.out.println("[Observer] Avviato per lightSensor");
                    break;

                case "tempsensor":
                    new Thread(new Observer(ip, "tempSensor")).start();
                    System.out.println("[Observer] Avviato per tempSensor");
                    break;

                case "powersensor":
                    new Thread(new Observer(ip, "powerSensor")).start();
                    System.out.println("[Observer] Avviato per powerSensor");
                    break;

                default:
                System.out.println("[Observer] Nessun observer avviato per: " + name);
            }

 
            //Se vuoi usare observer in futuro, aggiungi qui il nome della risorsa
            // ad esempio: Thread t = new Thread(new CoapObserver(ip, "monitoring")); t.start();
 
            exchange.respond(CoAP.ResponseCode.CREATED);
        } catch (Exception e) {
            System.err.println("Sensor registration failed: " + e.getMessage());
            exchange.respond(CoAP.ResponseCode.BAD_REQUEST);
        }
    }
}